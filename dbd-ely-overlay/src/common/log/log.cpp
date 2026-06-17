#include <app/common/log/log.h>

using namespace logger;

extern loging_object& get_logging_object();

loging_object& logger::get_global_logging_object()
{
	return get_logging_object();
}
