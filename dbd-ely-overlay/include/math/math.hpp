#ifndef MATH_H
#define MATH_H

#if defined(far)
#undef far
#endif

#if defined(near)
#undef near
#endif

#include <math/math_structs.hpp>
#include <format>

template <>
struct std::formatter<math::vector2d> : std::formatter<std::string_view>
{
	auto format(const math::vector2d& vec, std::format_context& ctx) const
	{
		return std::format_to(ctx.out(), "({}, {})", vec.x, vec.y);
	}
};

template <>
struct std::formatter<math::vector> : std::formatter<std::string_view>
{
	auto format(const math::vector& vec, std::format_context& ctx) const
	{
		return std::format_to(ctx.out(), "({}, {}, {})", vec.x, vec.y, vec.z);
	}
};

#endif // !MATH_H
