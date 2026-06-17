#include <math/math.hpp>

using namespace math;

angle::angle() : pitch(0.0f), yaw(0.0f), roll(0.0f)
{
}

math::angle::angle(float Pitch, float Yaw, float Roll) :
	pitch(Pitch), yaw(Yaw), roll(Roll)
{
}

angle angle::operator+(const angle& other) const
{
    return angle(pitch + other.pitch, yaw + other.yaw, roll + other.roll);
}

angle angle::operator-(const angle& other) const
{
    return angle(pitch - other.pitch, yaw - other.yaw, roll - other.roll);
}

angle angle::operator*(float scalar) const
{
    return angle(pitch * scalar, yaw * scalar, roll * scalar);
}

angle angle::operator/(float scalar) const
{
    return angle(pitch / scalar, yaw / scalar, roll / scalar);
}

angle& angle::operator+=(const angle& other)
{
    pitch += other.pitch;
    yaw += other.yaw;
    roll += other.roll;
    return *this;
}

angle& angle::operator-=(const angle& other)
{
    pitch -= other.pitch;
    yaw -= other.yaw;
    roll -= other.roll;
    return *this;
}

angle& angle::operator*=(float scalar)
{
    pitch *= scalar;
    yaw *= scalar;
    roll *= scalar;
    return *this;
}

angle& angle::operator/=(float scalar)
{
    pitch /= scalar;
    yaw /= scalar;
    roll /= scalar;
    return *this;
}

void angle::normalize()
{
    pitch = normalize_axis(pitch);
    yaw = normalize_axis(yaw);
    roll = normalize_axis(roll);
}

angle angle::normalized() const
{
    angle result(*this);
    result.normalize();
    return result;
}

vector math::angle::to_vector() const
{
    float PitchRadians = pitch * (std::numbers::pi_v<float> / 180.0f);
    float YawRadians = yaw * (std::numbers::pi_v<float> / 180.0f);

    float CosPitch = std::cos(PitchRadians);
    float SinPitch = std::sin(PitchRadians);
    float CosYaw = std::cos(YawRadians);
    float SinYaw = std::sin(YawRadians);

    return vector(CosYaw * CosPitch, SinYaw * CosPitch, SinPitch);
}

angle math::angle::rotated(const angle& other) const
{
    return (*this + other).normalized();
}

angle math::angle::rotated(float pitch, float yaw, float roll) const
{
    return rotated(math::angle(pitch, yaw, roll));
}

float angle::normalize_axis(float axis)
{
    axis = std::fmod(axis, 360.0f);
    if (axis < 0)
        axis += 360.0f;

    if (axis > 180.0f)
        axis -= 360.0f;

    return axis;
}