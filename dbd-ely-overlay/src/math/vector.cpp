#include <math/math.hpp>
#include <imgui.h>

using namespace math;

vector::vector() : x(0.0f), y(0.0f), z(0.0f)
{
}

vector::vector(float X, float Y, float Z) : x(X), y(Y), z(Z)
{
}

vector vector::operator+(const vector& other) const
{
	return vector(x + other.x, y + other.y, z + other.z);
}

vector& vector::operator+=(const vector& other)
{
	x += other.x;
	y += other.y;
	z += other.z;
	return *this;
}

vector vector::operator-(const vector& other) const
{
	return vector(x - other.x, y - other.y, z - other.z);
}

vector& vector::operator-=(const vector& other)
{
	x -= other.x;
	y -= other.y;
	z -= other.z;
	return *this;
}

vector vector::operator*(float scalar) const
{
	return vector(x * scalar, y * scalar, z * scalar);
}

vector& vector::operator*=(float scalar)
{
	x *= scalar;
	y *= scalar;
	z *= scalar;
	return *this;
}

vector math::vector::operator*(const vector& other) const
{
	return vector(x * other.x, y * other.y, z * other.z);
}

vector& math::vector::operator*=(const vector& other)
{
	x *= other.x;
	y *= other.y;
	z *= other.z;

	return *this;
}

vector vector::operator/(float scalar) const
{
	return vector(x / scalar, y / scalar, z / scalar);
}

vector& vector::operator/=(float scalar)
{
	x /= scalar;
	y /= scalar;
	z /= scalar;
	return *this;
}

bool vector::operator==(const vector& other) const
{
	return x == other.x && y == other.y && z == other.z;
}

bool vector::operator!=(const vector& other) const
{
	return !(*this == other);
}

vector math::vector::operator-() const
{
	return vector(-x, -y, -z);
}

float math::vector::dot(const math::vector& other) const
{
	return x * other.x + y * other.y + z * other.z;
}

float vector::length() const
{
	return std::sqrt(x * x + y * y + z * z);
}

float math::vector::length_squared() const
{
	return std::powf(length(), 2.0f);
}

float math::vector::distance_to(const math::vector& other) const
{
	return (other - *this).length();
}

float math::vector::distance_to_squared(const math::vector& other) const
{
	return (other - *this).length_squared();
}

vector vector::normalized() const
{
	float len = length();
	if (len == 0) return vector(0, 0, 0);
	return *this / len;
}

void math::vector::rotate(float xr, float yr, float zr)
{
	{
		float cosz = std::cos(zr);
		float sinz = std::sin(zr);
		
		float nx = x * cosz - y * sinz;
		float ny = y * cosz + x * sinz;

		x = nx;
		y = ny;
	}

	{
		float cosy = std::cos(yr);
		float siny = std::sin(yr);
		
		float nx = x * cosy - z * siny;
		float nz = z * cosy + x * siny;

		x = nx;
		z = nz;
	}

	{
		float cosx = std::cos(xr);
		float sinx = std::sin(xr);
		
		float ny = y * cosx - z * sinx;
		float nz = z * cosx + y * sinx;

		y = ny;
		z = nz;
	}
}

void math::vector::rotate(const vector& other)
{
	rotate(other.x, other.y, other.z);
}

math::vector math::vector::rotated(float x, float y, float z) const
{
	math::vector r(*this);
	r.rotate(x, y, z);
	return r;
}

math::vector math::vector::rotated(const vector& other) const
{
	return rotated(other.x, other.y, other.z);
}

angle math::vector::to_angle() const
{
	const float rad_to_deg = 180.0f / std::numbers::pi_v<float>;

	float pitch = std::atan2(z, std::sqrt(x * x + y * y)) * rad_to_deg;
	float yaw = std::atan2(y, x) * rad_to_deg;

	if (yaw < 0.0f) yaw += 360.0f;
	if (pitch < -90.0f) pitch = -90.0f;
	if (pitch > 90.0f)  pitch = 90.0f;

	return angle(pitch, yaw, 0.0f);
}

vector2d math::vector::as_vector2d() const
{
	return vector2d(x, y);
}

vector& math::vector::negate()
{
	*this *= -1.0f;
	return *this;
}

math::vector::operator ImVec2() const
{
	return ImVec2(x, y);
}

bool math::vector::is_zero() const
{
	return distance_to(zero_vector) <= zero_epsilon;
}

math::vector math::vector::cross(const math::vector& other) const
{
	return math::vector(
		y * other.z - z * other.y,
		z * other.x - x * other.z,
		x * other.y - y * other.x
	);
}

vector math::operator*(float scalar, const vector& vec)
{
	return vec * scalar;
}

float math::distance(const vector& a, const vector& b)
{
	return a.distance_to(b);
}

float math::distance_squared(const vector& a, const vector& b)
{
	return a.distance_to_squared(b);
}

float math::dot(const vector& a, const vector& b)
{
	return a.dot(b);
}

vector math::cross(const vector& a, const vector& b)
{
	return a.cross(b);
}

vector math::normalize(const vector& vec)
{
	return vec.normalized();
}

vector math::orthogonal(const vector& vec)
{
	if (fabs(vec.dot(forward_vector)) >= 0.99999f)
		return vec.cross(right_vector);

	return vec.cross(forward_vector);
}