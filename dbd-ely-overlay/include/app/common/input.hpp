#ifndef _INPUT_H
#define _INPUT_H

#include <Windows.h>

#include <array>
#include <mutex>
#include <string>

#include <app/common/platform.hpp>

namespace overlay::app
{
    class input
    {
    public:
        enum button
        {
            button_left,
            button_right,
            button_middle,
            button_xbutton1,
            button_xbutton2,
        };

    public:
        explicit input(HWND window);

        int key_code(const std::string& name);
        std::string key_name(unsigned int keycode);
        std::string key_name(const unsigned int key[4]);

        bool handle_message(HWND window, uint32 msg, uint64 wparam, uint64 lparam);
        void next_frame();
        
        bool is_global_key_pressed(unsigned int keycode);

        bool is_key_down(unsigned int keycode) const;
        bool is_key_pressed(unsigned int keycode) const;
        bool is_key_released(unsigned int keycode) const;
        bool is_key_repeated(unsigned int keycode) const;

        unsigned int last_key_pressed() const;
        unsigned int last_key_released() const;

        bool is_key_pressed(
            unsigned int keycode,
            bool ctrl,
            bool shift,
            bool alt,
            bool force_modifiers = false
        ) const;

        bool is_key_pressed(
            const unsigned int key[4],
            bool force_modifiers = false
        ) const
        {
            return is_key_pressed(
                key[0],
                key[1] != 0,
                key[2] != 0,
                key[3] != 0,
                force_modifiers
            );
        }

        bool is_mouse_button_down(unsigned int button) const;
        bool is_mouse_button_pressed(unsigned int button) const;
        bool is_mouse_button_released(unsigned int button) const;

        int mouse_position_x() const { return _mouse_position_x; }
        int mouse_position_y() const { return _mouse_position_y; }

        int mouse_delta_x() const { return _mouse_delta_x; }
        int mouse_delta_y() const { return _mouse_delta_y; }

        int mouse_wheel_delta() const { return _mouse_wheel_delta; }

        const std::wstring& text_input() const { return _text_input; }

        void max_mouse_position(int& x, int& y) const;

        auto lock()
        {
            return std::unique_lock<std::recursive_mutex>(_mutex);
        }

    private:
        static unsigned int mouse_button_to_vk(unsigned int button);

        void set_key_down(unsigned int keycode);
        void set_key_up(unsigned int keycode);

        void update_mouse_position_from_lparam(LPARAM lParam);
        void update_mouse_position_from_screen();

    private:
        HWND _window = nullptr;

        bool global_previous_keys_[256] = {};
        bool global_current_keys_[256] = {};
        bool global_pressed_keys_[256] = {};
        bool global_released_keys_[256] = {};

        mutable std::recursive_mutex _mutex;

        std::array<unsigned char, 256> _keys{};
        std::array<unsigned char, 256> _last_keys{};

        bool _global_keys[256] = {};

        int _mouse_position_x = 0;
        int _mouse_position_y = 0;

        int _mouse_delta_x = 0;
        int _mouse_delta_y = 0;

        int _mouse_wheel_delta = 0;

        bool _has_mouse_position = false;

        std::wstring _text_input;
    };
}

#endif // !INPUT_H
