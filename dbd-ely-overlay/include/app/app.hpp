#ifndef APP_H
#define APP_H

#include <app/common/log/log.h>
#include <app/common/window.hpp>

#include <app/render/dx11.hpp>
#include <app/render/dx11_texture_manager.hpp>
#include <app/render/imgui.hpp>


#include <app/common/input.hpp>
#include <app/common/buttons.hpp>
#include <app/common/frame_time_limiter.hpp>

#include <app/common/status/status.hpp>
#include <app/common/status/status_manager.hpp>

#include <math/math.hpp>

#include <imgui.h>
#include <backends/imgui_impl_win32.h>

#include <atomic>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>

namespace overlay::app
{
	class variable_imvec4 : public config::variable_vec4
	{
	public:
		using config::variable_vec4::variable_vec4;

		variable_imvec4(const ImVec4& v)
		{
			value = { v.x, v.y, v.z, v.w };
		}

		operator ImVec4() const noexcept
		{
			return ImVec4(value[0], value[1], value[2], value[3]);
		}

		variable_imvec4& operator=(const ImVec4& v)
		{
			value = { v.x, v.y, v.z, v.w };
			return *this;
		}
	};

	static constexpr inline const char* config_file_name = "config.cfg";

	struct settings
	{
		variable_imvec4 status_color_bar_ = ImVec4(255, 255, 0, 255);
		config::variable_bool draw_remaining_time = true;
	};

	class system_app : public overlay::platform::window_handler
	{
	public:
		system_app() = default;

		~system_app() override
		{
			shutdown();

			if (window_)
			{
				window_->request_close();
				window_.reset();
			}
		}

		system_app(const system_app&) = delete;
		system_app& operator=(const system_app&) = delete;


		int run()
		{
			logger::debug("starting application...");
			
			app::config_.load_from_file(config_file_name);

			app::config_.add_variable("general", "status_color_bar", &settings_.status_color_bar_);
			app::config_.add_variable("general", "draw_remaining_time", &settings_.draw_remaining_time);

			window_ = std::make_unique<platform::window>(this);

			if (!window_->create())
			{
				logger::error("failed to create window...");
				return 1;
			}
			
			renderer_ = std::make_unique<renderer::dx11::renderer>(*window_);

			if (!renderer_ || !renderer_->get_device() || !renderer_->get_context())
			{
				logger::error("failed to create dx11 renderer...");
				return 1;
			}

			if (!renderer::backend::imgui::init(
				renderer_->get_device(),
				renderer_->get_context(),
				window_->get_window_handle()))
			{
				logger::error("failed to initialize imgui renderer...");

				renderer_.reset();
				window_.reset();

				return 1;
			}

			renderer::dx11::texture_manager_ = std::make_unique<renderer::dx11::texture_manager>(renderer_->get_device());

			if (!renderer::dx11::texture_manager_)
			{
				logger::error("failed to create texture manager...");
				return 1;
			}

			input_ = std::make_unique<input>(window_->get_window_handle());

			if (!input_)
			{
				logger::error("failed to create input system...");
				return 1;
			}

			status_manager_ = std::make_unique<overlay::status_manager>();

			auto create_status = [this](std::string_view name, std::string_view icon, float duration, status_group group)
				{
					auto status = std::make_unique<overlay::status>(std::string(name), icon, duration, group);

					if (status)
					{
						status_manager_->add_status(name, status.get());
					}

					return std::move(status);
				};


			endurance_ = create_status("endurance", "icons/killer/endurance.png", 10.0f, status_group::killer);
			desive_strike_ = create_status("decisive-strike", "icons/killer/ds.png", 60.0f, status_group::killer);
			wglf_ = create_status("wglf", "icons/killer/wglf.png", 10.0f, status_group::killer);

			skeletons_ = create_status("lich-skeletons", "icons/survivor/skeletons.png", 30.0f, status_group::survivor);
			bamboozle_ = create_status("bamboozle", "icons/survivor/bamboozle.png", 16.0f, status_group::survivor);

			reset_everything = std::make_unique<key_bind>("reset", buttons::keyboard::k_unkown, status_group::shared, [this]()
				{
					status_manager_->reset();
				});

			imgui_initialized_ = true;
			ready_ = true;

			logger::success("ready to work");
			
			source_window_size_.x = static_cast<float>(GetSystemMetrics(SM_CXSCREEN));
			source_window_size_.y = static_cast<float>(GetSystemMetrics(SM_CYSCREEN));

			fps_limiter_.set_fps(90.0);

			int cmd = window_->run();

			app::config_.save_to_file(config_file_name);

			ready_ = false;

			return cmd;
		}

		const math::vector2d& get_source_window_size() const
		{
			return source_window_size_;
		}

		const settings& get_status_bar_color() const
		{
			return settings_;
		}
		
		input* get_input_system()
		{
			return input_.get();
		}

	protected:
		void draw_menu()
		{
			const ImVec2 menu_pos{ 10.0f, 10.0f };
			const ImVec2 menu_size{ 0.0, 0.0f };

			ImGui::SetNextWindowPos(menu_pos, ImGuiCond_Always);
			ImGui::SetNextWindowSize(menu_size, ImGuiCond_Always);

			ImGuiWindowFlags flags =
				ImGuiWindowFlags_NoTitleBar |
				ImGuiWindowFlags_NoResize |
				ImGuiWindowFlags_NoMove |
				ImGuiWindowFlags_NoCollapse |
				ImGuiWindowFlags_AlwaysAutoResize;

			ImGui::Begin("##menu", nullptr, flags);

			float color[4] =
			{
				settings_.status_color_bar_[0],
				settings_.status_color_bar_[1],
				settings_.status_color_bar_[2],
				settings_.status_color_bar_[3]
			};

			ImGui::SeparatorText("Status Color");
			if (ImGui::ColorEdit4("##StatusColor", color, ImGuiColorEditFlags_AlphaBar))
			{
				settings_.status_color_bar_.value = {
				   color[0],
				   color[1],
				   color[2],
				   color[3]
				};
			}

			ImGui::Separator();

			ImGui::Checkbox("Show remaining time", reinterpret_cast<bool*>(&settings_.draw_remaining_time.value));

			ImGui::SeparatorText("Key Binds");
			
			if (ImGui::BeginTabBar("##MainTabBar"))
			{
				if (ImGui::BeginTabItem("Killer"))
				{
					status_manager_->set_group(status_group::killer);
					bind_manager_killer.render_binds();
					ImGui::EndTabItem();
				}

				if (ImGui::BeginTabItem("Survivor"))
				{
					status_manager_->set_group(status_group::survivor);
					bind_manager_survivor.render_binds();
					ImGui::EndTabItem();
				}

				ImGui::EndTabBar();
			}

			ImGui::End();
		}

		void shutdown()
		{
			ready_ = false;

			if (imgui_initialized_)
			{
				renderer::backend::imgui::shutdown();
				imgui_initialized_ = false;
			}

			renderer_.reset();
		}

		void render() override
		{
			if (!ready_)
				return;

			if (!renderer_)
				return;

			if (renderer_->is_device_lost())
			{
				if (!renderer_->handle_device_lost())
					return;
			}
			
			if (input_->is_global_key_pressed(buttons::keyboard::k_insert))
			{
				auto set_active_window = [](HWND window)
					{
						// SetForegroundWindow(window);
						// SetActiveWindow(window);
						// SetFocus(window);
					};

				if (!is_in_edit_mode)
				{
					previous_foreground_window_ = GetForegroundWindow();
					set_active_window(window_->get_window_handle());
				}
				else
				{
					if (previous_foreground_window_ && GetForegroundWindow() == window_->get_window_handle())
					{
						set_active_window(previous_foreground_window_);
					}

					previous_foreground_window_  = nullptr;
				}

				is_in_edit_mode = !is_in_edit_mode;
				window_->set_click_through(!is_in_edit_mode);
				status_manager_->set_edit_mode(is_in_edit_mode);
			}
			
			if (status_manager_->get_group() == status_group::killer)
			{
				bind_manager_killer.update();
			}
			else
			{
				bind_manager_survivor.update();
			}
			

			//if (input_->is_global_key_pressed(settings_.start_button))
			//{
				//status_manager_->start();
			//}

			renderer::backend::imgui::new_frame();

			if (is_in_edit_mode)
			{
				draw_menu();

				if (input_->is_key_down(buttons::keyboard::k_ctrl))
				{
					float delta = static_cast<float>(input_->mouse_wheel_delta()) * 0.1f;
					status_manager_->size_mul += delta;
					status_manager_->size_mul = std::clamp<float>(status_manager_->size_mul, 0.1f, 2.5f);
				}
			}

			status_manager_->render(true);

			renderer::backend::imgui::end_frame();

			if (!renderer_->begin_scene())
				return;

			renderer::backend::imgui::render();

			renderer_->end_scene();
			renderer_->present();
			input_->next_frame();

			fps_limiter_.wait();
		}

		void resize(int32 width, int32 height) override
		{
			if (!ready_)
				return;

			if (!renderer_)
				return;

			if (!imgui_initialized_)
				return;

			if (width <= 0 || height <= 0)
				return;

			renderer::backend::imgui::invalidate_objects();

			renderer_->reset();

			renderer::backend::imgui::create_objects();
		}

		bool window_procedure(HWND window, uint32 msg, uint64 wparam, uint64 lparam) override
		{
			if (!imgui_initialized_)
				return false;

			input_->handle_message(window, msg, wparam, lparam);

			return ImGui_ImplWin32_WndProcHandler(
				window,
				msg,
				wparam,
				lparam
			);
		}

	private:
		std::unique_ptr<key_bind> reset_everything;
		math::vector2d source_window_size_ = {};

		frame_limiter fps_limiter_;

		HWND previous_foreground_window_ = nullptr;

		std::unique_ptr<platform::window> window_;
		std::unique_ptr<renderer::dx11::renderer> renderer_;
	
		std::unique_ptr<overlay::status> endurance_;
		std::unique_ptr<overlay::status> desive_strike_;
		std::unique_ptr<overlay::status> wglf_;
		
		std::unique_ptr<overlay::status> skeletons_;
		std::unique_ptr<overlay::status> bamboozle_;

		std::unique_ptr<overlay::status_manager>  status_manager_;
		std::unique_ptr<overlay::app::input>  input_;

		std::atomic_bool ready_ = false;
		std::atomic_bool imgui_initialized_ = false;

		settings settings_;

		bool is_in_edit_mode = false;
	};

	extern system_app* system;
}
#endif // !APP_H
