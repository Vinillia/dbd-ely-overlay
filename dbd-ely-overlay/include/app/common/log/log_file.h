#ifndef _LOG_FILE_H
#define _LOG_FILE_H

#include "log.h"
#include <fstream>
#include <filesystem>

namespace logger
{
	class to_file : public loging_object
	{
	public:
		to_file(std::filesystem::path file_path);
		
		virtual ~to_file();
	
	protected:
		virtual void log_impl(level level, format_location fl, std::format_args args) override;
		bool open_file(std::filesystem::path file_path);

	protected:
		std::ofstream _file;
	};
}

#endif // !_LOG_H
