#include <app/common/key_bind.h>
#include <app/common/buttons.hpp>
#include <app/app.hpp>

#include <ranges>

using namespace overlay;

bind_manager overlay::bind_manager_;

void bind_manager::render_binds()
{
	if (ImGui::BeginTable("##interactive_bindings", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_SizingStretchProp))
	{
		ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_NoHide, 25.0f);
		ImGui::TableSetupColumn("Key", ImGuiTableColumnFlags_NoHide, 10.0f);
		ImGui::TableHeadersRow();

		static int selectID = -1;

		int id = 0;
		std::ranges::for_each(_key_bindings, [&](key_bind* keybinding)
			{
				ImGui::TableNextRow();
				ImGui::TableSetColumnIndex(0);
				ImGui::Text("%s", keybinding->get_action_name().data());

				ImGui::TableSetColumnIndex(1);

				ImGui::PushID(id++);

				bool selected = selectID == id;
				std::string selectable = std::format("{}", keybinding->get_key_name().c_str());
				if (ImGui::Selectable(selectable.c_str(), &selected, ImGuiSelectableFlags_SpanAllColumns))
				{
					selectID = id;
				}

				if (selectID == id && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
					_runtime_bind = keybinding;

				ImGui::PopID();
			});

		ImGui::EndTable();
	}

	if (_runtime_bind)
	{
		if (!ImGui::IsPopupOpen("##key_binding_button_select"))
			ImGui::OpenPopup("##key_binding_button_select");
	}

	if (ImGui::BeginPopupModal("##key_binding_button_select", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize))
	{
		ImGui::Text("Press button to bind to...");

		if (!_runtime_bind)
			ImGui::CloseCurrentPopup();

		ImGui::EndPopup();
	}
}

void bind_manager::add_bind(key_bind* binding)
{
	_key_bindings.push_back(binding);
	set_key_code_from_hash(binding);
}

void bind_manager::remove_bind(key_bind* binding)
{
	_key_bindings.remove(binding);
}

void bind_manager::update()
{
	std::ranges::for_each(_key_bindings, [this](key_bind* keyBinding)
		{
			keyBinding->update();
		});

	if (_runtime_bind)
	{
		int32 pc = app::system->get_input_system()->last_key_pressed();

		if (pc)
		{
			if (pc != buttons::keyboard::k_escape)
			{
				_runtime_bind->set_key(pc);
			}
			else
			{
				_runtime_bind->set_key(buttons::keyboard::k_unkown);
			}

			_runtime_bind = nullptr;
		}
	}
}

void bind_manager::set_key_code_from_hash(key_bind* bind)
{
	size_t hash = std::hash<std::string>{}(bind->get_action_name().data());

	auto it = _binds_keycodes.find(hash);
	if (it != _binds_keycodes.end())
	{
		bind->set_key(it->second.get_key_code());
	}
}

key_bind::key_bind()
{
	bind_manager_.add_bind(this);
}

key_bind::key_bind(const std::string& name, int32_t key, type_action action)
{
	_name = name;
	set_key(key, true);
	set_action(action);

	bind_manager_.add_bind(this);
}

key_bind::key_bind(const std::string& name, int32_t key)
{
	_name = name;
	set_key(key, true);

	bind_manager_.add_bind(this);
}

key_bind::key_bind(const std::string& name)
{
	_name = name;
	set_key(buttons::keyboard::k_unkown, true);
	set_action(nullptr);

	bind_manager_.add_bind(this);
}

bool overlay::key_bind::is_key_pressed() const
{
	if (_key == buttons::keyboard::k_unkown)
		return false;

	return app::system->get_input_system()->is_global_key_pressed(_key);
}

bool overlay::key_bind::is_key_down() const
{
	if (_key == buttons::keyboard::k_unkown)
		return false;

	return app::system->get_input_system()->is_key_down(_key);
}

std::string key_bind::get_key_name() const
{
	return app::system->get_input_system()->key_name(get_key());
}

void key_bind::set_key(int32 key, bool silent)
{
	_key = key;
}

void key_bind::bind_to_config(app::config::scoped_category& category, const char* key)
{
	_config_var = std::make_unique<app::config::variable_custom>(
		[this]()
		{
			return get_key_name();
		},
		[this](const std::string& value)
		{
			set_key(app::system->get_input_system()->key_code(value));
		}
	);

	category.add_variable(key, _config_var.get());
}

void key_bind::bind_to_config(app::config& cfg, const char* category, const char* key)
{
	_config_category = category;
	_config_key = key;

	_config_var = std::make_unique<app::config::variable_custom>(
		[this]()
		{
			return get_key_name();
		},
		[this](const std::string& value)
		{
			set_key(app::system->get_input_system()->key_code(value));
		}
	);

	cfg.add_variable(_config_category.c_str(), _config_key.c_str(), _config_var.get());
}

const int32 key_bind::get_key() const
{
	return _key;
}

void key_bind::update()
{
	if (_key == buttons::keyboard::k_unkown)
		return;

	if (!is_key_pressed())
		return;

	if (_action)
		_action();
}