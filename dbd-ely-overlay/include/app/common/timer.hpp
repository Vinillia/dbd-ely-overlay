#ifndef _DLL_TIMER_H
#define _DLL_TIMER_H

namespace timer
{
	class countdown
	{
	public:
		countdown() = default;

		void start(float duration);
		void invalidate();

		float get_elapsed_time() const;
		float get_remaining_time() const;
		float get_duration() const;
		float get_timestamp() const;

		bool has_started() const;
		bool has_elapsed() const;

	private:
		float _timestamp = -1.0f;
		float _duration = 0.0f;
	};

	class interval
	{
	public:
		interval() = default;

		void start();
		void invalidate();

		float get_elapsed_time() const;
		bool has_started() const;

	private:
		float _timestamp = -1.0f;
	};
}

#endif // !_DLL_TIMER_H
