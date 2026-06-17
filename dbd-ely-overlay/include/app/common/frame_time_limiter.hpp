#ifndef _FRAME_TIME_LIMITER_H
#define _FRAME_TIME_LIMITER_H

#include <chrono>
#include <thread>

namespace overlay::app
{
	class frame_limiter
	{
	public:
		frame_limiter()
		{
			set_fps(60.0);
		}

		explicit frame_limiter(double fps)
		{
			set_fps(fps);
			next_frame_ = clock::now();
		}

		void set_fps(double fps)
		{
			frame_time_ = std::chrono::duration_cast<clock::duration>(
				std::chrono::duration<double>(1.0 / fps)
			);
		}

		void wait()
		{
			next_frame_ += frame_time_;

			const auto now = clock::now();

			if (now < next_frame_)
			{
				std::this_thread::sleep_until(next_frame_);
			}
			else
			{
				next_frame_ = now;
			}
		}

	private:
		using clock = std::chrono::steady_clock;

		clock::time_point next_frame_;
		clock::duration frame_time_;
	};

	class execution_limiter
	{
	public:
		using clock = std::chrono::steady_clock;

		explicit execution_limiter(clock::duration interval)
			: interval_(interval),
			last_execution_(clock::now() - interval)
		{
		}

		bool can_execute()
		{
			const auto now = clock::now();

			if (now - last_execution_ >= interval_)
			{
				last_execution_ = now;
				return true;
			}

			return false;
		}

		void reset()
		{
			last_execution_ = clock::now() - interval_;
		}

		void set_interval(clock::duration interval)
		{
			interval_ = interval;
		}

	private:
		clock::duration interval_;
		clock::time_point last_execution_;
	};
}
#endif // !_FRAME_TIME_LIMITER_H
