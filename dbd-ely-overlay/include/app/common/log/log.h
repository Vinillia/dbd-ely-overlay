#ifndef _LOG_H
#define _LOG_H

#include <app/common/platform.hpp>

#include <cassert>
#include <cinttypes>
#include <string>
#include <string_view>
#include <Windows.h>
#include <source_location>
#include <format>

namespace logger
{
	struct format_location
	{
		const char* format;
		std::source_location location;

#if defined(_DEBUG)
		format_location(const char* fmt, const std::source_location& source = std::source_location::current())
			: format(fmt), location(source) {
		}

		format_location(const std::source_location& source = std::source_location::current())
			: format(""), location(source) {
		}
#else
		format_location(const char* fmt, const std::source_location& source = {})
			: format(fmt), location(source) {
		}

		format_location(const std::source_location& source = {})
			: format(""), location(source) {
		}
#endif
	};

	enum class level
	{
		error = 1,
		warning = 2,
		info = 3,
		debug = 4,
		success = 5,
	};

	class loging_object
	{
	public:
		virtual ~loging_object() = default;

		template <typename... Args>
		void log(level level, format_location fl, Args&&... args)
		{
			log_impl(
				level,
				fl,
				std::make_format_args(args...)
			);
		}

		void vlog(level level, format_location fl, std::format_args args)
		{
			log_impl(level, fl, args);
		}

	protected:
		virtual void log_impl(level level, format_location fl, std::format_args args) = 0;
	};

	loging_object& get_global_logging_object();

	template <typename... Args>
	FORCEINLINE_RELEASE_ONLY void message(level level, format_location fl, Args&&... args)
	{
		get_global_logging_object().log(level, fl, std::forward<Args>(args)...);
	}

	template <typename... Args>
	FORCEINLINE_RELEASE_ONLY void info(format_location fl, Args&&... args)
	{
		message(level::info, fl, std::forward<Args>(args)...);
	}

	template <typename... Args>
	FORCEINLINE_RELEASE_ONLY void warning(format_location fl, Args&&... args)
	{
		message(level::warning, fl, std::forward<Args>(args)...);
	}

	template <typename... Args>
	FORCEINLINE_RELEASE_ONLY void debug(format_location fl, Args&&... args)
	{
		message(level::debug, fl, std::forward<Args>(args)...);
	}

	template <typename... Args>
	FORCEINLINE_RELEASE_ONLY void error(format_location fl, Args&&... args)
	{
		message(level::error, fl, std::forward<Args>(args)...);
	}

	template <typename... Args>
	FORCEINLINE_RELEASE_ONLY void success(format_location fl, Args&&... args)
	{
		message(level::success, fl, std::forward<Args>(args)...);
	}
}

#endif // !_LOG_H
