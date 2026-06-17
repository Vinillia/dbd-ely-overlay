#include <app/common/log/log_file.h>

logger::to_file::to_file(std::filesystem::path file_path)
{
	open_file(file_path);
}

logger::to_file::~to_file()
{
	_file.close();
}

bool logger::to_file::open_file(std::filesystem::path file_path)
{
	_file.open(file_path, std::ios::app);
	return _file.good() && _file.is_open();
}

void logger::to_file::log_impl(
	level level,
	format_location fl,
	std::format_args args
)
{
	if (!_file || !_file.is_open())
		return;

	std::string message;

	try
	{
		message = std::vformat(fl.format, args);
	}
	catch (const std::format_error& e)
	{
		message = std::format("format error: {}", e.what());
	}

	_file << message << '\n';
}