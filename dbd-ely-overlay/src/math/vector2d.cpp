#include <math/math.hpp>
#include <imgui.h>

using namespace math;

vector2d::vector2d() : x(0.0f), y(0.0f) {}

vector2d::vector2d(float X, float Y) : x(X), y(Y) {}

vector2d& vector2d::operator=(const vector2d& other)
{
	x = other.x;
	y = other.y;
	return *this;
}

vector2d vector2d::operator+(const vector2d& other) const
{
	return vector2d(x + other.x, y + other.y);
}

vector2d& vector2d::operator+=(const vector2d& other)
{
	x += other.x;
	y += other.y;
	return *this;
}

vector2d vector2d::operator-(const vector2d& other) const
{
	return vector2d(x - other.x, y - other.y);
}

vector2d& vector2d::operator-=(const vector2d& other)
{
	x -= other.x;
	y -= other.y;
	return *this;
}

vector2d vector2d::operator*(float scalar) const
{
	return vector2d(x * scalar, y * scalar);
}

vector2d& vector2d::operator*=(float scalar)
{
	x *= scalar;
	y *= scalar;
	return *this;
}

vector2d vector2d::operator/(float scalar) const
{
	return vector2d(x / scalar, y / scalar);
}

vector2d& vector2d::operator/=(float scalar)
{
	x /= scalar;
	y /= scalar;
	return *this;
}

bool vector2d::operator==(const vector2d& other) const
{
	return x == other.x && y == other.y;
}

bool vector2d::operator!=(const vector2d& other) const
{
	return !(*this == other);
}

float vector2d::length() const
{
	return std::sqrt(x * x + y * y);
}

vector2d vector2d::normalized() const
{
	float len = length();
	if (len == 0.0f) return vector2d(0.0f, 0.0f);
	return *this / len;
}

vector2d& vector2d::negate()
{
	x = -x;
	y = -y;
	return *this;
}

vector2d::operator ImVec2() const
{
	return ImVec2(x, y);
}

vector2d math::operator*(float scalar, const vector2d& vec)
{
	return vec * scalar;
}