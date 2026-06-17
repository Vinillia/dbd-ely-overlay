#include <app/common/input.hpp>
#include <app/common/buttons.hpp>

#include <Windowsx.h>
#include <algorithm>
#include <cassert>
#include <unordered_map>

using namespace overlay::app;

input::input(HWND window)
    : _window(window)
{
    assert(_window != nullptr);
}

bool input::is_global_key_pressed(unsigned int keycode)
{
    if (keycode >= 256)
        return false;

    return global_pressed_keys_[keycode];
}

bool input::handle_message(HWND hwnd, uint32 msg, uint64 wParam, uint64 lParam)
{
    if (hwnd != _window)
        return false;

    const std::unique_lock lock(_mutex);

    bool mouse_message = false;
    bool keyboard_message = false;

    switch (msg)
    {
    case WM_MOUSEMOVE:
        mouse_message = true;
        update_mouse_position_from_lparam(lParam);
        break;

    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
        mouse_message = true;
        update_mouse_position_from_lparam(lParam);
        set_key_down(VK_LBUTTON);
        break;

    case WM_LBUTTONUP:
        mouse_message = true;
        update_mouse_position_from_lparam(lParam);
        set_key_up(VK_LBUTTON);
        break;

    case WM_RBUTTONDOWN:
    case WM_RBUTTONDBLCLK:
        mouse_message = true;
        update_mouse_position_from_lparam(lParam);
        set_key_down(VK_RBUTTON);
        break;

    case WM_RBUTTONUP:
        mouse_message = true;
        update_mouse_position_from_lparam(lParam);
        set_key_up(VK_RBUTTON);
        break;

    case WM_MBUTTONDOWN:
    case WM_MBUTTONDBLCLK:
        mouse_message = true;
        update_mouse_position_from_lparam(lParam);
        set_key_down(VK_MBUTTON);
        break;

    case WM_MBUTTONUP:
        mouse_message = true;
        update_mouse_position_from_lparam(lParam);
        set_key_up(VK_MBUTTON);
        break;

    case WM_XBUTTONDOWN:
    case WM_XBUTTONDBLCLK:
        mouse_message = true;
        update_mouse_position_from_lparam(lParam);

        if (HIWORD(wParam) == XBUTTON1)
            set_key_down(VK_XBUTTON1);
        else if (HIWORD(wParam) == XBUTTON2)
            set_key_down(VK_XBUTTON2);

        break;

    case WM_XBUTTONUP:
        mouse_message = true;
        update_mouse_position_from_lparam(lParam);

        if (HIWORD(wParam) == XBUTTON1)
            set_key_up(VK_XBUTTON1);
        else if (HIWORD(wParam) == XBUTTON2)
            set_key_up(VK_XBUTTON2);

        break;

    case WM_MOUSEWHEEL:
        mouse_message = true;
        update_mouse_position_from_screen();
        _mouse_wheel_delta += GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA;
        break;

    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        keyboard_message = true;

        if (wParam > 0 && wParam < _keys.size())
            set_key_down(static_cast<unsigned int>(wParam));

        break;

    case WM_KEYUP:
    case WM_SYSKEYUP:
        keyboard_message = true;

        if (wParam > 0 && wParam < _keys.size())
            set_key_up(static_cast<unsigned int>(wParam));

        break;

    case WM_CHAR:
        keyboard_message = true;
        _text_input += static_cast<wchar_t>(wParam);
        break;

    default:
        return false;
    }

    return false;
}

void input::next_frame()
{
    const std::unique_lock lock(_mutex);

    _last_keys = _keys;

    for (auto& key : _keys)
    {
        key &= ~0x08;
    }

	for (int i = 0; i < 256; i++)
    {
		global_previous_keys_[i] = global_current_keys_[i];

		global_current_keys_[i] = (GetAsyncKeyState(i) & 0x8000) != 0;

		global_pressed_keys_[i] = global_current_keys_[i] && !global_previous_keys_[i];
		global_released_keys_[i] = !global_current_keys_[i] && global_previous_keys_[i];
    }

    _mouse_delta_x = 0;
    _mouse_delta_y = 0;
    _mouse_wheel_delta = 0;

    _text_input.clear();
}

bool input::is_key_pressed(
    unsigned int keycode,
    bool ctrl,
    bool shift,
    bool alt,
    bool force_modifiers
) const
{
    if (keycode == 0)
        return false;

    const bool key_pressed = is_key_pressed(keycode);

    const bool ctrl_down =
        is_key_down(VK_CONTROL) ||
        is_key_down(VK_LCONTROL) ||
        is_key_down(VK_RCONTROL);

    const bool shift_down =
        is_key_down(VK_SHIFT) ||
        is_key_down(VK_LSHIFT) ||
        is_key_down(VK_RSHIFT);

    const bool alt_down =
        is_key_down(VK_MENU) ||
        is_key_down(VK_LMENU) ||
        is_key_down(VK_RMENU);

    if (force_modifiers)
    {
        return key_pressed &&
            ctrl == ctrl_down &&
            shift == shift_down &&
            alt == alt_down;
    }

    return key_pressed &&
        (!ctrl || ctrl_down) &&
        (!shift || shift_down) &&
        (!alt || alt_down);
}

bool input::is_key_down(unsigned int keycode) const
{
    assert(keycode < _keys.size());

    if (keycode >= _keys.size())
        return false;

    return (_keys[keycode] & 0x80) != 0;
}

bool input::is_key_pressed(unsigned int keycode) const
{
    assert(keycode < _keys.size());

    if (keycode == 0 || keycode >= _keys.size())
        return false;

    return (_keys[keycode] & 0x88) == 0x88 && !is_key_repeated(keycode);
}

bool input::is_key_released(unsigned int keycode) const
{
    assert(keycode < _keys.size());

    if (keycode == 0 || keycode >= _keys.size())
        return false;

    return (_keys[keycode] & 0x88) == 0x08;
}

bool input::is_key_repeated(unsigned int keycode) const
{
    assert(keycode < _keys.size());

    if (keycode >= _keys.size())
        return false;

    return (_last_keys[keycode] & 0x80) != 0 &&
        (_keys[keycode] & 0x80) != 0;
}

bool input::is_mouse_button_down(unsigned int button) const
{
    return is_key_down(mouse_button_to_vk(button));
}

bool input::is_mouse_button_pressed(unsigned int button) const
{
    return is_key_pressed(mouse_button_to_vk(button));
}

bool input::is_mouse_button_released(unsigned int button) const
{
    return is_key_released(mouse_button_to_vk(button));
}

void input::max_mouse_position(int& x, int& y) const
{
    RECT rect{};
    GetClientRect(_window, &rect);

    x = rect.right - rect.left;
    y = rect.bottom - rect.top;
}

unsigned int input::mouse_button_to_vk(unsigned int button)
{
    switch (button)
    {
    case button_left:
        return VK_LBUTTON;

    case button_right:
        return VK_RBUTTON;

    case button_middle:
        return VK_MBUTTON;

    case button_xbutton1:
        return VK_XBUTTON1;

    case button_xbutton2:
        return VK_XBUTTON2;

    default:
        return 0;
    }
}

void input::set_key_down(unsigned int keycode)
{
    if (keycode == 0 || keycode >= _keys.size())
        return;

    if ((_keys[keycode] & 0x80) == 0)
        _keys[keycode] = 0x88;
    else
        _keys[keycode] = 0x80;
}

void input::set_key_up(unsigned int keycode)
{
    if (keycode == 0 || keycode >= _keys.size())
        return;

    _keys[keycode] = 0x08;
}

void input::update_mouse_position_from_lparam(LPARAM lParam)
{
    const int x = GET_X_LPARAM(lParam);
    const int y = GET_Y_LPARAM(lParam);

    if (_has_mouse_position)
    {
        _mouse_delta_x += x - _mouse_position_x;
        _mouse_delta_y += y - _mouse_position_y;
    }

    _mouse_position_x = x;
    _mouse_position_y = y;
    _has_mouse_position = true;
}

void input::update_mouse_position_from_screen()
{
    POINT point{};
    GetCursorPos(&point);
    ScreenToClient(_window, &point);

    if (_has_mouse_position)
    {
        _mouse_delta_x += point.x - _mouse_position_x;
        _mouse_delta_y += point.y - _mouse_position_y;
    }

    _mouse_position_x = point.x;
    _mouse_position_y = point.y;
    _has_mouse_position = true;
}

int input::key_code(const std::string& name)
{
	auto to_upper = [](const std::string& s) -> std::string
		{
			std::string out(s.size(), '\0');
			std::transform(s.begin(), s.end(), out.begin(),
				[](unsigned char c) { return static_cast<char>(std::toupper(c)); });
			return out;
		};

	static const std::unordered_map<int, std::string> code_to_name =
	{
		{buttons::keyboard::k_unkown,      "UNKNOWN"},

		{buttons::mouse::k_lbutton,        "LEFT MOUSE"},
		{buttons::mouse::k_rbutton,        "RIGHT MOUSE"},
		{buttons::mouse::k_cancel,         "CANCEL"},
		{buttons::mouse::k_mbutton,        "MIDDLE MOUSE"},
		{buttons::mouse::k_xbutton1,       "X1 MOUSE"},
		{buttons::mouse::k_xbutton2,       "X2 MOUSE"},

		{buttons::keyboard::k_backspace,   "BACKSPACE"},
		{buttons::keyboard::k_tab,         "TAB"},
		{buttons::keyboard::k_clear,       "CLEAR"},
		{buttons::keyboard::k_enter,       "ENTER"},
		{buttons::keyboard::k_shift,       "SHIFT"},
		{buttons::keyboard::k_ctrl,        "CONTROL"},
		{buttons::keyboard::k_alt,         "ALT"},
		{buttons::keyboard::k_pause,       "PAUSE"},
		{buttons::keyboard::k_capslock,    "CAPS LOCK"},
		{buttons::keyboard::k_escape,      "ESCAPE"},
		{buttons::keyboard::k_space,       "SPACE"},
		{buttons::keyboard::k_pageup,      "PAGE UP"},
		{buttons::keyboard::k_pagedown,    "PAGE DOWN"},
		{buttons::keyboard::k_end,         "END"},
		{buttons::keyboard::k_home,        "HOME"},
		{buttons::keyboard::k_left,        "LEFT ARROW"},
		{buttons::keyboard::k_up,          "UP ARROW"},
		{buttons::keyboard::k_right,       "RIGHT ARROW"},
		{buttons::keyboard::k_down,        "DOWN ARROW"},
		{buttons::keyboard::k_select,      "SELECT"},
		{buttons::keyboard::k_print,       "PRINT"},
		{buttons::keyboard::k_execute,     "EXECUTE"},
		{buttons::keyboard::k_printscreen, "PRINT SCREEN"},
		{buttons::keyboard::k_insert,      "INSERT"},
		{buttons::keyboard::k_delete,      "DELETE"},
		{buttons::keyboard::k_help,        "HELP"},

		{buttons::keyboard::k_0,           "0"},
		{buttons::keyboard::k_1,           "1"},
		{buttons::keyboard::k_2,           "2"},
		{buttons::keyboard::k_3,           "3"},
		{buttons::keyboard::k_4,           "4"},
		{buttons::keyboard::k_5,           "5"},
		{buttons::keyboard::k_6,           "6"},
		{buttons::keyboard::k_7,           "7"},
		{buttons::keyboard::k_8,           "8"},
		{buttons::keyboard::k_9,           "9"},

		{buttons::keyboard::k_A,           "A"},
		{buttons::keyboard::k_B,           "B"},
		{buttons::keyboard::k_C,           "C"},
		{buttons::keyboard::k_D,           "D"},
		{buttons::keyboard::k_E,           "E"},
		{buttons::keyboard::k_F,           "F"},
		{buttons::keyboard::k_G,           "G"},
		{buttons::keyboard::k_H,           "H"},
		{buttons::keyboard::k_I,           "I"},
		{buttons::keyboard::k_J,           "J"},
		{buttons::keyboard::k_K,           "K"},
		{buttons::keyboard::k_L,           "L"},
		{buttons::keyboard::k_M,           "M"},
		{buttons::keyboard::k_N,           "N"},
		{buttons::keyboard::k_O,           "O"},
		{buttons::keyboard::k_P,           "P"},
		{buttons::keyboard::k_Q,           "Q"},
		{buttons::keyboard::k_R,           "R"},
		{buttons::keyboard::k_S,           "S"},
		{buttons::keyboard::k_T,           "T"},
		{buttons::keyboard::k_U,           "U"},
		{buttons::keyboard::k_V,           "V"},
		{buttons::keyboard::k_W,           "W"},
		{buttons::keyboard::k_X,           "X"},
		{buttons::keyboard::k_Y,           "Y"},
		{buttons::keyboard::k_Z,           "Z"},

		{buttons::keyboard::k_lwindows,    "LEFT WINDOWS"},
		{buttons::keyboard::k_rwindows,    "RIGHT WINDOWS"},
		{buttons::keyboard::k_apps,        "APPS"},
		{buttons::keyboard::k_sleep,       "SLEEP"},

		{buttons::keyboard::k_numpad0,     "NUMPAD 0"},
		{buttons::keyboard::k_numpad1,     "NUMPAD 1"},
		{buttons::keyboard::k_numpad2,     "NUMPAD 2"},
		{buttons::keyboard::k_numpad3,     "NUMPAD 3"},
		{buttons::keyboard::k_numpad4,     "NUMPAD 4"},
		{buttons::keyboard::k_numpad5,     "NUMPAD 5"},
		{buttons::keyboard::k_numpad6,     "NUMPAD 6"},
		{buttons::keyboard::k_numpad7,     "NUMPAD 7"},
		{buttons::keyboard::k_numpad8,     "NUMPAD 8"},
		{buttons::keyboard::k_numpad9,     "NUMPAD 9"},
		{buttons::keyboard::k_multiply,    "NUMPAD *"},
		{buttons::keyboard::k_add,         "NUMPAD +"},
		{buttons::keyboard::k_separator,   "NUMPAD SEPARATOR"},
		{buttons::keyboard::k_subtract,    "NUMPAD -"},
		{buttons::keyboard::k_decimal,     "NUMPAD DECIMAL"},
		{buttons::keyboard::k_divide,      "NUMPAD /"},

		{buttons::keyboard::k_f1,          "F1"},
		{buttons::keyboard::k_f2,          "F2"},
		{buttons::keyboard::k_f3,          "F3"},
		{buttons::keyboard::k_f4,          "F4"},
		{buttons::keyboard::k_f5,          "F5"},
		{buttons::keyboard::k_f6,          "F6"},
		{buttons::keyboard::k_f7,          "F7"},
		{buttons::keyboard::k_f8,          "F8"},
		{buttons::keyboard::k_f9,          "F9"},
		{buttons::keyboard::k_f10,         "F10"},
		{buttons::keyboard::k_f11,         "F11"},
		{buttons::keyboard::k_f12,         "F12"},
		{buttons::keyboard::k_f13,         "F13"},
		{buttons::keyboard::k_f14,         "F14"},
		{buttons::keyboard::k_f15,         "F15"},
		{buttons::keyboard::k_f16,         "F16"},
		{buttons::keyboard::k_f17,         "F17"},
		{buttons::keyboard::k_f18,         "F18"},
		{buttons::keyboard::k_f19,         "F19"},
		{buttons::keyboard::k_f20,         "F20"},
		{buttons::keyboard::k_f21,         "F21"},
		{buttons::keyboard::k_f22,         "F22"},
		{buttons::keyboard::k_f23,         "F23"},
		{buttons::keyboard::k_f24,         "F24"},

		{buttons::keyboard::k_numlock,     "NUM LOCK"},
		{buttons::keyboard::k_scroll,      "SCROLL LOCK"},

		{buttons::keyboard::k_lshift,      "LEFT SHIFT"},
		{buttons::keyboard::k_rshift,      "RIGHT SHIFT"},
		{buttons::keyboard::k_lcontrol,    "LEFT CONTROL"},
		{buttons::keyboard::k_rcontrol,    "RIGHT CONTROL"},
		{buttons::keyboard::k_lmenu,       "LEFT MENU"},
		{buttons::keyboard::k_rmenu,       "RIGHT MENU"},

		{buttons::keyboard::k_oem_1,       "OEM ;"},
		{buttons::keyboard::k_oem_plus,    "OEM +"},
		{buttons::keyboard::k_oem_comma,   "OEM ,"},
		{buttons::keyboard::k_oem_minus,   "OEM -"},
		{buttons::keyboard::k_oem_period,  "OEM ."},
		{buttons::keyboard::k_oem_2,       "OEM /"},
		{buttons::keyboard::k_oem_3,       "OEM ~"},
		{buttons::keyboard::k_oem_4,       "OEM ["},
		{buttons::keyboard::k_oem_5,       "OEM \\"},
		{buttons::keyboard::k_oem_6,       "OEM ]"},
		{buttons::keyboard::k_oem_7,       "OEM '"},
		{buttons::keyboard::k_oem_8,       "OEM 8"},
		{buttons::keyboard::k_oem102,      "OEM <"},

		{buttons::keyboard::k_process,     "PROCESS"},
		{buttons::keyboard::k_packet,      "PACKET"},
		{buttons::keyboard::k_attn,        "ATTN"},
		{buttons::keyboard::k_crsel,       "CRSEL"},
		{buttons::keyboard::k_exsel,       "EXSEL"},
		{buttons::keyboard::k_ereof,       "ERASE EOF"},
		{buttons::keyboard::k_play,        "PLAY"},
		{buttons::keyboard::k_zoom,        "ZOOM"},
		{buttons::keyboard::k_noname,      "NONAME"},
		{buttons::keyboard::k_pa1,         "PA1"},
		{buttons::keyboard::k_oem_clear,   "OEM CLEAR"}
	};

	static const std::unordered_map<std::string, int> name_to_code = []()
		{
			std::unordered_map<std::string, int> m;

			for (const auto& [code, name] : code_to_name)
				m.emplace(name, code);

			m.emplace("LBUTTON", buttons::mouse::k_lbutton);
			m.emplace("RBUTTON", buttons::mouse::k_rbutton);
			m.emplace("MBUTTON", buttons::mouse::k_mbutton);
			m.emplace("XBUTTON1", buttons::mouse::k_xbutton1);
			m.emplace("XBUTTON2", buttons::mouse::k_xbutton2);

			m.emplace("CTRL", buttons::keyboard::k_ctrl);
			m.emplace("CONTROL", buttons::keyboard::k_ctrl);

			m.emplace("CAPSLOCK", buttons::keyboard::k_capslock);
			m.emplace("CAPS LOCK", buttons::keyboard::k_capslock);

			m.emplace("PAGEUP", buttons::keyboard::k_pageup);
			m.emplace("PAGE UP", buttons::keyboard::k_pageup);

			m.emplace("PAGEDOWN", buttons::keyboard::k_pagedown);
			m.emplace("PAGE DOWN", buttons::keyboard::k_pagedown);

			m.emplace("LEFT", buttons::keyboard::k_left);
			m.emplace("UP", buttons::keyboard::k_up);
			m.emplace("RIGHT", buttons::keyboard::k_right);
			m.emplace("DOWN", buttons::keyboard::k_down);

			m.emplace("PRINTSCREEN", buttons::keyboard::k_printscreen);
			m.emplace("PRINT SCREEN", buttons::keyboard::k_printscreen);

			m.emplace("LWIN", buttons::keyboard::k_lwindows);
			m.emplace("RWIN", buttons::keyboard::k_rwindows);

			m.emplace("LSHIFT", buttons::keyboard::k_lshift);
			m.emplace("RSHIFT", buttons::keyboard::k_rshift);
			m.emplace("LCTRL", buttons::keyboard::k_lcontrol);
			m.emplace("RCTRL", buttons::keyboard::k_rcontrol);
			m.emplace("LMENU", buttons::keyboard::k_lmenu);
			m.emplace("RMENU", buttons::keyboard::k_rmenu);

			m.emplace("NUMLOCK", buttons::keyboard::k_numlock);
			m.emplace("NUM LOCK", buttons::keyboard::k_numlock);

			m.emplace("SCROLL", buttons::keyboard::k_scroll);
			m.emplace("SCROLL LOCK", buttons::keyboard::k_scroll);

			m.emplace("NUMPAD0", buttons::keyboard::k_numpad0);
			m.emplace("NUMPAD1", buttons::keyboard::k_numpad1);
			m.emplace("NUMPAD2", buttons::keyboard::k_numpad2);
			m.emplace("NUMPAD3", buttons::keyboard::k_numpad3);
			m.emplace("NUMPAD4", buttons::keyboard::k_numpad4);
			m.emplace("NUMPAD5", buttons::keyboard::k_numpad5);
			m.emplace("NUMPAD6", buttons::keyboard::k_numpad6);
			m.emplace("NUMPAD7", buttons::keyboard::k_numpad7);
			m.emplace("NUMPAD8", buttons::keyboard::k_numpad8);
			m.emplace("NUMPAD9", buttons::keyboard::k_numpad9);

			m.emplace("NUMPAD 0", buttons::keyboard::k_numpad0);
			m.emplace("NUMPAD 1", buttons::keyboard::k_numpad1);
			m.emplace("NUMPAD 2", buttons::keyboard::k_numpad2);
			m.emplace("NUMPAD 3", buttons::keyboard::k_numpad3);
			m.emplace("NUMPAD 4", buttons::keyboard::k_numpad4);
			m.emplace("NUMPAD 5", buttons::keyboard::k_numpad5);
			m.emplace("NUMPAD 6", buttons::keyboard::k_numpad6);
			m.emplace("NUMPAD 7", buttons::keyboard::k_numpad7);
			m.emplace("NUMPAD 8", buttons::keyboard::k_numpad8);
			m.emplace("NUMPAD 9", buttons::keyboard::k_numpad9);

			m.emplace("NUMPAD_MULTIPLY", buttons::keyboard::k_multiply);
			m.emplace("NUMPAD_ADD", buttons::keyboard::k_add);
			m.emplace("NUMPAD_SUBTRACT", buttons::keyboard::k_subtract);
			m.emplace("NUMPAD_DECIMAL", buttons::keyboard::k_decimal);
			m.emplace("NUMPAD_DIVIDE", buttons::keyboard::k_divide);

			m.emplace("NUMPAD *", buttons::keyboard::k_multiply);
			m.emplace("NUMPAD +", buttons::keyboard::k_add);
			m.emplace("NUMPAD -", buttons::keyboard::k_subtract);
			m.emplace("NUMPAD DECIMAL", buttons::keyboard::k_decimal);
			m.emplace("NUMPAD /", buttons::keyboard::k_divide);

			m.emplace("OEM_PLUS", buttons::keyboard::k_oem_plus);
			m.emplace("OEM_MINUS", buttons::keyboard::k_oem_minus);
			m.emplace("OEM_COMMA", buttons::keyboard::k_oem_comma);
			m.emplace("OEM_PERIOD", buttons::keyboard::k_oem_period);
			m.emplace("OEM_1", buttons::keyboard::k_oem_1);
			m.emplace("OEM_2", buttons::keyboard::k_oem_2);
			m.emplace("OEM_3", buttons::keyboard::k_oem_3);
			m.emplace("OEM_4", buttons::keyboard::k_oem_4);
			m.emplace("OEM_5", buttons::keyboard::k_oem_5);
			m.emplace("OEM_6", buttons::keyboard::k_oem_6);
			m.emplace("OEM_7", buttons::keyboard::k_oem_7);
			m.emplace("OEM_8", buttons::keyboard::k_oem_8);
			m.emplace("OEM_102", buttons::keyboard::k_oem102);
			m.emplace("OEM_CLEAR", buttons::keyboard::k_oem_clear);

			return m;
		}();

	const std::string upper = to_upper(name);

	if (auto it = name_to_code.find(upper); it != name_to_code.end())
		return it->second;

	return buttons::keyboard::k_unkown;
}

std::string input::key_name(unsigned int keycode)
{
	if (keycode >= 256)
		return {};

	if (keycode == VK_HOME &&
		LOBYTE(GetKeyboardLayout(0)) == LANG_GERMAN)
	{
		return "POS1";
	}

	static const std::unordered_map<int, std::string> code_to_name =
	{
		{buttons::keyboard::k_unkown,      "UNKNOWN"},

		{buttons::mouse::k_lbutton,        "LEFT MOUSE"},
		{buttons::mouse::k_rbutton,        "RIGHT MOUSE"},
		{buttons::mouse::k_cancel,         "CANCEL"},
		{buttons::mouse::k_mbutton,        "MIDDLE MOUSE"},
		{buttons::mouse::k_xbutton1,       "X1 MOUSE"},
		{buttons::mouse::k_xbutton2,       "X2 MOUSE"},

		{buttons::keyboard::k_backspace,   "BACKSPACE"},
		{buttons::keyboard::k_tab,         "TAB"},
		{buttons::keyboard::k_clear,       "CLEAR"},
		{buttons::keyboard::k_enter,       "ENTER"},
		{buttons::keyboard::k_shift,       "SHIFT"},
		{buttons::keyboard::k_ctrl,        "CONTROL"},
		{buttons::keyboard::k_alt,         "ALT"},
		{buttons::keyboard::k_pause,       "PAUSE"},
		{buttons::keyboard::k_capslock,    "CAPS LOCK"},
		{buttons::keyboard::k_escape,      "ESCAPE"},
		{buttons::keyboard::k_space,       "SPACE"},
		{buttons::keyboard::k_pageup,      "PAGE UP"},
		{buttons::keyboard::k_pagedown,    "PAGE DOWN"},
		{buttons::keyboard::k_end,         "END"},
		{buttons::keyboard::k_home,        "HOME"},
		{buttons::keyboard::k_left,        "LEFT ARROW"},
		{buttons::keyboard::k_up,          "UP ARROW"},
		{buttons::keyboard::k_right,       "RIGHT ARROW"},
		{buttons::keyboard::k_down,        "DOWN ARROW"},
		{buttons::keyboard::k_select,      "SELECT"},
		{buttons::keyboard::k_print,       "PRINT"},
		{buttons::keyboard::k_execute,     "EXECUTE"},
		{buttons::keyboard::k_printscreen, "PRINT SCREEN"},
		{buttons::keyboard::k_insert,      "INSERT"},
		{buttons::keyboard::k_delete,      "DELETE"},
		{buttons::keyboard::k_help,        "HELP"},

		{buttons::keyboard::k_0,           "0"},
		{buttons::keyboard::k_1,           "1"},
		{buttons::keyboard::k_2,           "2"},
		{buttons::keyboard::k_3,           "3"},
		{buttons::keyboard::k_4,           "4"},
		{buttons::keyboard::k_5,           "5"},
		{buttons::keyboard::k_6,           "6"},
		{buttons::keyboard::k_7,           "7"},
		{buttons::keyboard::k_8,           "8"},
		{buttons::keyboard::k_9,           "9"},

		{buttons::keyboard::k_A,           "A"},
		{buttons::keyboard::k_B,           "B"},
		{buttons::keyboard::k_C,           "C"},
		{buttons::keyboard::k_D,           "D"},
		{buttons::keyboard::k_E,           "E"},
		{buttons::keyboard::k_F,           "F"},
		{buttons::keyboard::k_G,           "G"},
		{buttons::keyboard::k_H,           "H"},
		{buttons::keyboard::k_I,           "I"},
		{buttons::keyboard::k_J,           "J"},
		{buttons::keyboard::k_K,           "K"},
		{buttons::keyboard::k_L,           "L"},
		{buttons::keyboard::k_M,           "M"},
		{buttons::keyboard::k_N,           "N"},
		{buttons::keyboard::k_O,           "O"},
		{buttons::keyboard::k_P,           "P"},
		{buttons::keyboard::k_Q,           "Q"},
		{buttons::keyboard::k_R,           "R"},
		{buttons::keyboard::k_S,           "S"},
		{buttons::keyboard::k_T,           "T"},
		{buttons::keyboard::k_U,           "U"},
		{buttons::keyboard::k_V,           "V"},
		{buttons::keyboard::k_W,           "W"},
		{buttons::keyboard::k_X,           "X"},
		{buttons::keyboard::k_Y,           "Y"},
		{buttons::keyboard::k_Z,           "Z"},

		{buttons::keyboard::k_lwindows,    "LEFT WINDOWS"},
		{buttons::keyboard::k_rwindows,    "RIGHT WINDOWS"},
		{buttons::keyboard::k_apps,        "APPS"},
		{buttons::keyboard::k_sleep,       "SLEEP"},

		{buttons::keyboard::k_numpad0,     "NUMPAD 0"},
		{buttons::keyboard::k_numpad1,     "NUMPAD 1"},
		{buttons::keyboard::k_numpad2,     "NUMPAD 2"},
		{buttons::keyboard::k_numpad3,     "NUMPAD 3"},
		{buttons::keyboard::k_numpad4,     "NUMPAD 4"},
		{buttons::keyboard::k_numpad5,     "NUMPAD 5"},
		{buttons::keyboard::k_numpad6,     "NUMPAD 6"},
		{buttons::keyboard::k_numpad7,     "NUMPAD 7"},
		{buttons::keyboard::k_numpad8,     "NUMPAD 8"},
		{buttons::keyboard::k_numpad9,     "NUMPAD 9"},
		{buttons::keyboard::k_multiply,    "NUMPAD *"},
		{buttons::keyboard::k_add,         "NUMPAD +"},
		{buttons::keyboard::k_separator,   "NUMPAD SEPARATOR"},
		{buttons::keyboard::k_subtract,    "NUMPAD -"},
		{buttons::keyboard::k_decimal,     "NUMPAD DECIMAL"},
		{buttons::keyboard::k_divide,      "NUMPAD /"},

		{buttons::keyboard::k_f1,          "F1"},
		{buttons::keyboard::k_f2,          "F2"},
		{buttons::keyboard::k_f3,          "F3"},
		{buttons::keyboard::k_f4,          "F4"},
		{buttons::keyboard::k_f5,          "F5"},
		{buttons::keyboard::k_f6,          "F6"},
		{buttons::keyboard::k_f7,          "F7"},
		{buttons::keyboard::k_f8,          "F8"},
		{buttons::keyboard::k_f9,          "F9"},
		{buttons::keyboard::k_f10,         "F10"},
		{buttons::keyboard::k_f11,         "F11"},
		{buttons::keyboard::k_f12,         "F12"},
		{buttons::keyboard::k_f13,         "F13"},
		{buttons::keyboard::k_f14,         "F14"},
		{buttons::keyboard::k_f15,         "F15"},
		{buttons::keyboard::k_f16,         "F16"},
		{buttons::keyboard::k_f17,         "F17"},
		{buttons::keyboard::k_f18,         "F18"},
		{buttons::keyboard::k_f19,         "F19"},
		{buttons::keyboard::k_f20,         "F20"},
		{buttons::keyboard::k_f21,         "F21"},
		{buttons::keyboard::k_f22,         "F22"},
		{buttons::keyboard::k_f23,         "F23"},
		{buttons::keyboard::k_f24,         "F24"},

		{buttons::keyboard::k_numlock,     "NUM LOCK"},
		{buttons::keyboard::k_scroll,      "SCROLL LOCK"},

		{buttons::keyboard::k_lshift,      "LEFT SHIFT"},
		{buttons::keyboard::k_rshift,      "RIGHT SHIFT"},
		{buttons::keyboard::k_lcontrol,    "LEFT CONTROL"},
		{buttons::keyboard::k_rcontrol,    "RIGHT CONTROL"},
		{buttons::keyboard::k_lmenu,       "LEFT MENU"},
		{buttons::keyboard::k_rmenu,       "RIGHT MENU"},

		{buttons::keyboard::k_oem_1,       "OEM ;"},
		{buttons::keyboard::k_oem_plus,    "OEM +"},
		{buttons::keyboard::k_oem_comma,   "OEM ,"},
		{buttons::keyboard::k_oem_minus,   "OEM -"},
		{buttons::keyboard::k_oem_period,  "OEM ."},
		{buttons::keyboard::k_oem_2,       "OEM /"},
		{buttons::keyboard::k_oem_3,       "OEM ~"},
		{buttons::keyboard::k_oem_4,       "OEM ["},
		{buttons::keyboard::k_oem_5,       "OEM \\"},
		{buttons::keyboard::k_oem_6,       "OEM ]"},
		{buttons::keyboard::k_oem_7,       "OEM '"},
		{buttons::keyboard::k_oem_8,       "OEM 8"},
		{buttons::keyboard::k_oem102,      "OEM <"},

		{buttons::keyboard::k_process,     "PROCESS"},
		{buttons::keyboard::k_packet,      "PACKET"},
		{buttons::keyboard::k_attn,        "ATTN"},
		{buttons::keyboard::k_crsel,       "CRSEL"},
		{buttons::keyboard::k_exsel,       "EXSEL"},
		{buttons::keyboard::k_ereof,       "ERASE EOF"},
		{buttons::keyboard::k_play,        "PLAY"},
		{buttons::keyboard::k_zoom,        "ZOOM"},
		{buttons::keyboard::k_noname,      "NONAME"},
		{buttons::keyboard::k_pa1,         "PA1"},
		{buttons::keyboard::k_oem_clear,   "OEM CLEAR"}
	};

	if (auto it = code_to_name.find(static_cast<int>(keycode)); it != code_to_name.end())
		return it->second;

	return {};
}

std::string input::key_name(const unsigned int key[4])
{
	assert(key[0] != VK_CONTROL && key[0] != VK_SHIFT && key[0] != VK_MENU);

	return (key[1] ? "Ctrl + " : std::string()) + (key[2] ? "Shift + " : std::string()) + (key[3] ? "Alt + " : std::string()) + key_name(key[0]);
}

unsigned int input::last_key_pressed() const
{
	for (unsigned int i = VK_XBUTTON2 + 1; i < std::size(_keys); i++)
		if (is_key_pressed(i))
			return i;
	return 0;
}
unsigned int input::last_key_released() const
{
	for (unsigned int i = VK_XBUTTON2 + 1; i < std::size(_keys); i++)
		if (is_key_released(i))
			return i;
	return 0;
}
