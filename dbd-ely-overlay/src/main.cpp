#include <app/app.hpp>
#include <app/common/log/log_console.h>

namespace logger
{
	class to_nothing : public loging_object
	{;
	protected:
		virtual void log_impl(level level, format_location fl, std::format_args args) {};
	};
}


logger::loging_object& get_logging_object()
{
#if defined(_DEBUG)
    static logger::to_console log;
#else
    static logger::to_nothing log;
#endif
    return log;
}

overlay::app::system_app* overlay::app::system = nullptr;

int main()
{
    overlay::app::system_app app;
    overlay::app::system = &app;

    int code = app.run();

#if defined(_DEBUG)
    std::system("pause");
#endif

    return code;
}
