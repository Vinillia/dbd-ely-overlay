#pragma once

#include <imgui.h>
#include <string>
#include <functional>

#include <app/common/platform.hpp>
#include <app/common/config.hpp>

#include <app/common/input.hpp>
#include <app/common/buttons.hpp>

namespace overlay
{
	class key_bind;
	enum class status_group;

	class bind_manager
	{
	public:
		void render_binds();

		void add_bind(key_bind* binding);
		void remove_bind(key_bind* binding);

		void update();

	private:
		void set_key_code_from_hash(key_bind* bind);

	private:
		std::list<key_bind*> _key_bindings;
		std::unordered_map<size_t, key_bind> _binds_keycodes;
		key_bind* _runtime_bind = nullptr;
	};

	class key_bind
	{
		using type_action = std::function<void()>;

		friend class bind_manager;

	public:
		// key_bind();
		key_bind(const std::string& name, int32_t key, status_group group, type_action action);

		std::string_view get_action_name() const { return _name; }

		bool is_key_pressed() const;
		bool is_key_down() const;

		int32_t get_key_code() const { return _key; }

		std::string get_key_name() const;

		void set_action(type_action action) { _action = action; }
		void set_key(int32 key, bool silent = false);

		void bind_to_config(app::config& cfg, const char* category, const char* key);
		void bind_to_config(app::config::scoped_category& category, const char* key);

		const int32 get_key() const;

	protected:
		void update();

	private:
		std::string _name;
		type_action _action;

		int32 _key = buttons::keyboard::k_unkown;

		std::unique_ptr<app::config::variable_custom> _config_var;
		std::string _config_category;
		std::string _config_key;
	};

	extern bind_manager bind_manager_killer;
	extern bind_manager bind_manager_survivor;
}