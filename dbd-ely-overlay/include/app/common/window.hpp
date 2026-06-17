#ifndef WINDOW_H
#define WINDOW_H

#include <app/common/platform.hpp>
#include <app/resource.h>

#include <Windows.h>
#include <dwmapi.h>
#include <shellapi.h>

#include <atomic>
#include <cstdint>

#pragma comment(lib, "dwmapi.lib")

#define WINDOW_CLASSNAMAE L"dbd-ely-overlay"

#define WM_TRAY_ICON   (WM_APP + 1)

#define ID_TRAY_EXIT   1001
#define ID_TRAY_SHOW   1002
#define ID_TRAY_HIDE   1003

namespace overlay::platform
{
	class window_handler
	{
	public:
		virtual ~window_handler() = default;


		virtual void render() = 0;
		virtual void resize(int32 width, int32 height) = 0;
		virtual bool window_procedure(HWND window, uint32 msg, uint64 wparam, uint64 lparam) = 0;
	};

	class window
	{
	private:
		static inline std::atomic_bool g_should_exit = false;

		static BOOL WINAPI console_ctrl_handler(DWORD ctrl_type)
		{
			switch (ctrl_type)
			{
			case CTRL_C_EVENT:
			case CTRL_BREAK_EVENT:
			case CTRL_CLOSE_EVENT:
			case CTRL_LOGOFF_EVENT:
			case CTRL_SHUTDOWN_EVENT:
				g_should_exit = true;
				return TRUE;
			}

			return FALSE;
		}

	public:
		explicit window(window_handler* handler) :
			window_handler_(handler)
		{}

		~window()
		{
			destroy();
		}

		window(const window&) = delete;
		window& operator=(const window&) = delete;

		bool create()
		{
			SetConsoleCtrlHandler(console_ctrl_handler, TRUE);

			instance_ = GetModuleHandleW(nullptr);

			wc_ = {};
			wc_.cbSize = sizeof(WNDCLASSEXW);
			wc_.style = CS_CLASSDC;
			wc_.lpfnWndProc = &window::window_procedure;
			wc_.cbClsExtra = 0;
			wc_.cbWndExtra = 0;
			wc_.hInstance = instance_;
			wc_.hIcon = LoadIcon(instance_, MAKEINTRESOURCE(IDI_APP_ICON));
			wc_.hIconSm = LoadIcon(instance_, MAKEINTRESOURCE(IDI_APP_ICON));
			wc_.hCursor = LoadCursorW(nullptr, IDC_ARROW);
			wc_.hbrBackground = nullptr;
			wc_.lpszMenuName = nullptr;
			wc_.lpszClassName = WINDOW_CLASSNAMAE;

			if (!RegisterClassExW(&wc_))
			{
				const DWORD error = GetLastError();

				if (error != ERROR_CLASS_ALREADY_EXISTS)
					return false;
			}

			class_registered_ = true;

			DWORD ex_style =
				WS_EX_LAYERED |
				WS_EX_TOOLWINDOW |
				WS_EX_TOPMOST;

			ex_style |= WS_EX_TRANSPARENT;

			window_ = CreateWindowExW(
				ex_style,
				WINDOW_CLASSNAMAE,
				WINDOW_CLASSNAMAE,
				WS_POPUP,
				0,
				0,
				GetSystemMetrics(SM_CXSCREEN),
				GetSystemMetrics(SM_CYSCREEN),
				nullptr,
				nullptr,
				instance_,
				this
			);

			if (!window_)
				return false;

			set_properties();
			add_tray_icon();

			ShowWindow(window_, SW_SHOW);
			UpdateWindow(window_);

			return true;
		}

		int run()
		{
			while (!quit_)
			{
				MSG msg{};

				while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
				{
					if (msg.message == WM_QUIT)
					{
						quit_ = true;
						break;
					}

					TranslateMessage(&msg);
					DispatchMessageW(&msg);
				}

				if (resize_width_ != 0 && resize_height_ != 0)
				{
					if (window_handler_)
						window_handler_->resize(resize_width_, resize_height_);

					resize_width_ = 0;
					resize_height_ = 0;
				}

				if (!quit_ && window_handler_)
					window_handler_->render();
			}

			destroy();

			return 0;
		}

		void request_close()
		{
			quit_ = true;

			if (window_)
				PostMessageW(window_, WM_CLOSE, 0, 0);
		}

		HWND get_window_handle() const
		{
			return window_;
		}

		int32 get_width() const
		{
			RECT rect{};

			if (!window_ || !GetClientRect(window_, &rect))
				return 0;

			return static_cast<int32>(rect.right - rect.left);
		}

		int32 get_height() const
		{
			RECT rect{};

			if (!window_ || !GetClientRect(window_, &rect))
				return 0;

			return static_cast<int32>(rect.bottom - rect.top);
		}

		void set_click_through(bool enabled)
		{
			LONG_PTR ex_style = GetWindowLongPtr(window_, GWL_EXSTYLE);

			if (enabled)
			{
				ex_style |= WS_EX_TRANSPARENT;
			}
			else
			{
				ex_style &= ~WS_EX_TRANSPARENT;
			}

			SetWindowLongPtr(window_, GWL_EXSTYLE, ex_style);

			SetWindowPos(
				window_,
				nullptr,
				0, 0, 0, 0,
				SWP_NOMOVE |
				SWP_NOSIZE |
				SWP_NOZORDER |
				SWP_NOACTIVATE |
				SWP_FRAMECHANGED
			);
		}

	private:
		static LRESULT CALLBACK window_procedure(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
		{
			window* wnd = nullptr;

			if (msg == WM_NCCREATE)
			{
				const auto create_struct = reinterpret_cast<CREATESTRUCTW*>(lparam);
				wnd = static_cast<window*>(create_struct->lpCreateParams);

				SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(wnd));

				if (wnd)
					wnd->window_ = hwnd;
			}
			else
			{
				wnd = reinterpret_cast<window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
			}

			if (!wnd)
				return DefWindowProcW(hwnd, msg, wparam, lparam);

			if (wnd->window_handler_)
			{
				if (wnd->window_handler_->window_procedure(
					hwnd,
					static_cast<uint32>(msg),
					static_cast<uint64>(wparam),
					static_cast<uint64>(lparam)))
				{
					return TRUE;
				}
			}



			switch (msg)
			{
			case WM_TRAY_ICON:
			{
				if (lparam == WM_RBUTTONUP)
				{
					wnd->show_tray_menu();
					return 0;
				}

				if (lparam == WM_LBUTTONDBLCLK)
				{
					ShowWindow(hwnd, SW_SHOW);
					return 0;
				}

				break;
			}

			case WM_COMMAND:
			{
				switch (LOWORD(wparam))
				{
				case ID_TRAY_SHOW:
					ShowWindow(hwnd, SW_SHOW);
					return 0;

				case ID_TRAY_HIDE:
					ShowWindow(hwnd, SW_HIDE);
					return 0;

				case ID_TRAY_EXIT:
					DestroyWindow(hwnd);
					return 0;
				}

				break;
			}

			case WM_SIZE:
			{
				if (wparam == SIZE_MINIMIZED)
					return 0;

				wnd->resize_width_ = static_cast<int32>(LOWORD(lparam));
				wnd->resize_height_ = static_cast<int32>(HIWORD(lparam));

				return 0;
			}

			case WM_SYSCOMMAND:
			{
				if ((wparam & 0xfff0) == SC_KEYMENU)
					return 0;

				break;
			}

			case WM_CLOSE:
			{
				wnd->quit_ = true;
				DestroyWindow(hwnd);
				return 0;
			}

			case WM_DESTROY:
			{
				wnd->window_ = nullptr;
				PostQuitMessage(0);
				return 0;
			}

			case WM_NCDESTROY:
			{
				SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
				break;
			}
			}

			return DefWindowProcW(hwnd, msg, wparam, lparam);
		}

		void set_properties()
		{
			if (!window_)
				return;

			SetLayeredWindowAttributes(window_, RGB(0, 0, 0), 255, LWA_ALPHA);

			MARGINS margins{};
			margins.cxLeftWidth = -1;
			margins.cxRightWidth = -1;
			margins.cyTopHeight = -1;
			margins.cyBottomHeight = -1;

			DwmExtendFrameIntoClientArea(window_, &margins);
		}

		void destroy()
		{
			if (window_)
			{
				DestroyWindow(window_);
				window_ = nullptr;
			}

			if (class_registered_)
			{
				UnregisterClassW(WINDOW_CLASSNAMAE, instance_);
				class_registered_ = false;
			}
		}

		bool add_tray_icon()
		{
			tray_icon_.cbSize = sizeof(tray_icon_);
			tray_icon_.hWnd = window_;
			tray_icon_.uID = 1;

			tray_icon_.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
			tray_icon_.uCallbackMessage = WM_TRAY_ICON;

			tray_icon_.hIcon = static_cast<HICON>(
				LoadImageW(
					GetModuleHandleA(nullptr),
					MAKEINTRESOURCEW(IDI_APP_ICON),
					IMAGE_ICON,
					32,
					32,
					LR_DEFAULTCOLOR
				)
				);

			wcscpy_s(tray_icon_.szTip, L"dbd status overlay");

			return Shell_NotifyIconW(NIM_ADD, &tray_icon_);
		}

		void show_tray_menu()
		{
			POINT cursor_pos{};
			GetCursorPos(&cursor_pos);

			HMENU menu = CreatePopupMenu();

			AppendMenuW(menu, MF_STRING, ID_TRAY_EXIT, L"Exit");

			SetForegroundWindow(window_);

			TrackPopupMenu(
				menu,
				TPM_RIGHTBUTTON | TPM_BOTTOMALIGN | TPM_LEFTALIGN,
				cursor_pos.x,
				cursor_pos.y,
				0,
				window_,
				nullptr
			);

			DestroyMenu(menu);
		}

	private:
		HWND window_ = nullptr;
		HINSTANCE instance_ = nullptr;
		WNDCLASSEXW wc_{};

		bool class_registered_ = false;

		int32 resize_width_ = 0;
		int32 resize_height_ = 0;

		std::atomic_bool quit_ = false;

		window_handler* window_handler_ = nullptr;
		NOTIFYICONDATAW tray_icon_ = {};

	};
}

#endif