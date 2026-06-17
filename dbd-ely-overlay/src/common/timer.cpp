#include <app/common/timer.hpp>
#include <imgui.h>

static float get_time()
{
	return static_cast<float>(ImGui::GetTime());
}

void timer::countdown::start(float duration)
{
	_timestamp = get_time();
	_duration = duration;
}

void timer::countdown::invalidate()
{
	_timestamp = -1.0f;
	_duration = 0.0f;
}

float timer::countdown::get_elapsed_time() const
{
	return _duration - get_remaining_time();
}

float timer::countdown::get_remaining_time() const
{
	return (_timestamp + _duration) - get_time();
}

float timer::countdown::get_duration() const
{
	return _duration;
}

float timer::countdown::get_timestamp() const
{
	return _timestamp;
}

bool timer::countdown::has_started() const
{
	return _timestamp > 0.0;
}

bool timer::countdown::has_elapsed() const
{
	if (!has_started())
		return false;

	return _timestamp + _duration <= get_time();
}

void timer::interval::start()
{
	_timestamp = get_time();
}

void timer::interval::invalidate()
{
	_timestamp = -1.0f;
}

float timer::interval::get_elapsed_time() const
{
	return get_time() - _timestamp;
}

bool timer::interval::has_started() const
{
	return _timestamp > 0.0f;
}
