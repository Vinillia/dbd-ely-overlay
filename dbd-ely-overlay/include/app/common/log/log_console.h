#ifndef _LOG_CONSOLE_
#define _LOG_CONSOLE_

#include "log.h"
#include <fstream>
#include <filesystem>
#include <mutex>

namespace logger
{
	class to_console : public loging_object
	{
	public:
		to_console();
		
		virtual ~to_console();
	
	protected:
		virtual void log_impl(level level, format_location fl, std::format_args args) override;
		bool open_file(std::filesystem::path file_path);

		void create_console();
		void destroy_console();

	protected:
		FILE* _original_stdout = nullptr;
		FILE* _original_stderr = nullptr;
		FILE* _original_stdin = nullptr;

		bool _should_free_console = false;
		std::mutex _log_mutex;
	};
}

#endif // !_LOG_CONSOLE_
