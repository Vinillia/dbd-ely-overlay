
#include <app/common/status/status.hpp>
#include <app/app.hpp>

ImColor overlay::status::get_status_bar_color() const
{
	return ImColor(app::system->get_status_bar_color().status_color_bar_);
}

bool overlay::status::should_draw_remaining_time() const
{
	return app::system->get_status_bar_color().draw_remaining_time;
}
