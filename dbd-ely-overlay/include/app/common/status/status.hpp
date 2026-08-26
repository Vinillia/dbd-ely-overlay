#pragma once

#include <app/common/image.hpp>
#include <app/common/timer.hpp>
#include <app/common/log/log.h>

#include <app/common/key_bind.h>
#include <app/common/config.hpp>

#include <imgui.h>

#include <memory>
#include <filesystem>
#include <numbers>

namespace overlay
{
    enum class status_group
    {
        shared,
        killer,
        survivor
    };

	class status
	{
	public:
		status(std::string name, const std::filesystem::path& file, float duration, status_group group) : duration_(duration), name_(name), group_(group)
		{
            key_ = std::make_unique<key_bind>(name, buttons::keyboard::k_unkown, group_, [this]()
                {
                    start();
                });

            key_->bind_to_config(app::config_, "binds", name.c_str());

			image_ = std::make_unique<renderer::image>(file.string());

            if (image_ && image_->empty())
            {
                logger::error("failed to load icon: {}", file.string());
            }
		}

		void start()
		{
			timer.start(duration_);
		}

		void reset()
		{
			timer.invalidate();
		}

		void render(const ImVec2& min, const ImVec2& max, float size_multiplier, bool force)
		{
			if (!image_ || !image_->get_texture())
				return;

            bool is_ongoing = timer.has_started() && !timer.has_elapsed();

			if (!is_ongoing && !force)
			{
                return;
			}

            auto draw = ImGui::GetForegroundDrawList();

			draw->AddImage(
				image_->get_texture()->get_shader_view(),
				min,
				max
			);

            if (should_draw_remaining_time())
                draw_text(draw, min, max, timer.get_remaining_time(), 26.0f * size_multiplier);

            if (is_ongoing)
                draw_timer_circle(draw, min, max, timer.get_duration(), timer.get_elapsed_time(), IM_COL32(255, 255, 255, 100), get_status_bar_color(), 4.25f, -4.0f);
		}

		const renderer::image* get_image() const
		{
			return image_.get();
		}
		
        status_group get_group() const
		{
			return group_;
		}

        ImColor get_status_bar_color() const;
        bool should_draw_remaining_time() const;

	private:
        static void draw_text(
            ImDrawList* drawlist,
            const ImVec2& icon_min,
            const ImVec2& icon_max,
            float remaining_time,
            float font_size = 15.0f
        )
        {
            remaining_time = std::max(remaining_time, 0.0f);

            std::string text = std::format("{:.1f}", remaining_time);

            ImFont* font = ImGui::GetFont();

            ImVec2 text_size = font->CalcTextSizeA(
                font_size,
                FLT_MAX,
                0.0f,
                text.c_str()
            );

            const float icon_width = icon_max.x - icon_min.x;

            const float badge_offset_y = 5.0f;
            const float rounding = 7.0f;

            ImVec2 padding{ 8.0f, 3.5f };

            float bg_width = text_size.x + padding.x * 2.0f;
            float bg_height = text_size.y + padding.y * 2.0f;

            bg_width = std::max(bg_width, 38.0f);

            ImVec2 bg_min{
                icon_min.x + (icon_width - bg_width) * 0.5f,
                icon_max.y + badge_offset_y
            };

            ImVec2 bg_max{
                bg_min.x + bg_width,
                bg_min.y + bg_height
            };

            ImVec2 text_pos{
                bg_min.x + (bg_width - text_size.x) * 0.5f,
                bg_min.y + (bg_height - text_size.y) * 0.5f
            };

            drawlist->AddText(
                font,
                font_size,
                text_pos,
                IM_COL32(238, 242, 247, 255),
                text.c_str()
            );
        }
        static void draw_timer_circle(
            ImDrawList* draw_list,
            const ImVec2& min,
            const ImVec2& max,
            float duration_ms,
            float elapsed_ms,
            ImU32 background_color = IM_COL32(255, 255, 255, 45),
            ImU32 progress_color = IM_COL32(255, 255, 255, 230),
            float thickness = 3.0f,
            float padding = 5.0f
        )
        {
            if (!draw_list)
                return;

            if (duration_ms <= 0.0f)
                return;

            float progress = elapsed_ms / duration_ms;
            progress = std::clamp(progress, 0.0f, 1.0f);

            float circle_progress = 1.0f - progress;
            circle_progress = std::clamp(circle_progress, 0.0f, 1.0f);

            const ImVec2 center(
                (min.x + max.x) * 0.5f,
                (min.y + max.y) * 0.5f
            );

            const float width = max.x - min.x;
            const float height = max.y - min.y;

            const float radius = (std::max)(width, height) * 0.5f + padding;

            draw_list->AddCircle(
                center,
                radius,
                background_color,
                64,
                thickness
            );

            if (circle_progress <= 0.0f)
                return;

            if (circle_progress >= 1.0f)
            {
                draw_list->AddCircle(
                    center,
                    radius,
                    progress_color,
                    64,
                    thickness
                );

                return;
            }

            constexpr float pi = std::numbers::pi_v<float>;

            const float start_angle = -pi * 0.5f;
            const float end_angle = start_angle - pi * 2.0f * circle_progress;

            const int segments = static_cast<int>(64.0f * circle_progress);

            draw_list->PathClear();
            draw_list->PathArcTo(
                center,
                radius,
                start_angle,
                end_angle,
                std::max(8, segments)
            );
            draw_list->PathStroke(
                progress_color,
                false,
                thickness
            );
        }

	private:
        std::unique_ptr<key_bind> key_;

        std::string name_;
		std::unique_ptr<renderer::image> image_;
		timer::countdown timer;
		float duration_ = 0.0f;
        status_group group_;
    };
}