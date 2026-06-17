#include <app/common/log/log_console.h>
#include <console-color/color.hpp>

#include <iostream>
#include <format>

void disable_console_close_button()
{
	HWND console_window = GetConsoleWindow();

	if (!console_window)
		return;

	HMENU menu = GetSystemMenu(console_window, FALSE);

	if (!menu)
		return;

	DeleteMenu(menu, SC_CLOSE, MF_BYCOMMAND);
	DrawMenuBar(console_window);
}

static const char* level_to_string(logger::level level)
{
	static std::string _error = "error";
	static std::string _warning = "warning";
	static std::string _info = "info";
	static std::string _debug = "debug";
	static std::string _general = "general";
	static std::string _success = "success";

	switch (level)
	{
	case logger::level::error:
		return _error.c_str();
	case logger::level::warning:
		return _warning.c_str();
	case logger::level::info:
		return _info.c_str();
	case logger::level::debug:
		return _debug.c_str();
	case logger::level::success:
		return _success.c_str();
	default:
		break;
	}

	return _general.c_str();
}

static decltype(auto) get_level_color(logger::level level)
{
	switch (level)
	{
	case logger::level::error:
		return &dye::red<std::string>;
	case logger::level::warning:
		return &dye::light_yellow<std::string>;
	case logger::level::info:
		return &dye::white<std::string>;
	case logger::level::debug:
		return &dye::light_aqua<std::string>;
	case logger::level::success:
		return &dye::light_green<std::string>;
	}

	return &dye::white<std::string>;
}

using namespace logger;

to_console::to_console()
{
	create_console();
}

to_console::~to_console()
{
	destroy_console();
}

void to_console::log_impl(level level, format_location fl, std::format_args args)
{
	std::lock_guard<std::mutex> lock(_log_mutex);
	std::string message = std::vformat(fl.format, args);

	std::filesystem::path path(fl.location.file_name());

	const char* slevel = level_to_string(level);
	auto color_fn = get_level_color(level);
	
	std::cout << color_fn(std::format("{}:{} -> {}: {}", path.filename().string(), fl.location.line(), slevel, message)) << std::endl;
}

void to_console::create_console()
{
	std::lock_guard<std::mutex> lock(_log_mutex);

	if (GetConsoleWindow() == nullptr)
	{
		if (AllocConsole())
		{
			_should_free_console = true;
		}
	}

	_original_stdout = stdout;
	_original_stderr = stderr;
	_original_stdin = stdin;

	FILE* file;
	freopen_s(&file, "CONOUT$", "w", stdout);
	freopen_s(&file, "CONOUT$", "w", stderr);
	freopen_s(&file, "CONIN$", "r", stdin);

	std::cout.clear();
	std::cerr.clear();
	std::cin.clear();

	disable_console_close_button();
}

void to_console::destroy_console()
{
	std::lock_guard<std::mutex> lock(_log_mutex);

	if (_original_stdout) freopen_s(&_original_stdout, "CONOUT$", "w", stdout);
	if (_original_stderr) freopen_s(&_original_stderr, "CONOUT$", "w", stderr);
	if (_original_stdin)  freopen_s(&_original_stdin, "CONIN$", "r", stdin);

	fclose(stdout);
	fclose(stderr);
	fclose(stdin);

	_original_stdout = nullptr;
	_original_stderr = nullptr;
	_original_stdin = nullptr;

	std::cout.clear();
	std::cerr.clear();
	std::cin.clear();

	if (_should_free_console)
	{
		_should_free_console = false;
		FreeConsole();
	}
}