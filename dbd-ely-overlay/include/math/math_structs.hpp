#ifndef _MATH_H
#define _MATH_H

struct ImVec2;

#include <string>
#include <numbers>
#include <cmath>
#include <format>

namespace math
{
	static constexpr inline float fpi = std::numbers::pi_v<float>;
	static constexpr inline double dpi = std::numbers::pi_v<double>;

	static constexpr inline float deg_to_radf = fpi / 180.0f;
	static constexpr inline float rad_to_degf = 180.0f / fpi;

	static constexpr inline float zero_epsilon = std::numeric_limits<float>::epsilon();

	class angle;
	class vector2d;

	class vector
	{
	public:
		vector();
		vector(float X, float Y, float Z);

		vector(const vector&) = default;
		vector(vector&&) = default;

		vector& operator=(const vector&) = default;

		vector operator+(const vector& other) const;
		vector& operator+=(const vector& other);

		vector operator-(const vector& other) const;
		vector& operator-=(const vector& other);

		vector operator*(float scalar) const;
		vector& operator*=(float scalar);

		vector operator*(const vector& other) const;
		vector& operator*=(const vector& other);

		vector operator/(float scalar) const;
		vector& operator/=(float scalar);

		bool operator==(const vector& other) const;
		bool operator!=(const vector& other) const;
		vector operator-() const;

		float dot(const math::vector& other) const;

		float length() const;
		float length_squared() const;
		float distance_to(const math::vector& other) const;
		float distance_to_squared(const math::vector& other) const;

		vector normalized() const;

		void rotate(float x, float y, float z);
		void rotate(const vector& other);

		math::vector rotated(float x, float y, float z) const;
		math::vector rotated(const vector& other) const;

		angle to_angle() const;
		vector2d as_vector2d() const;

		vector& negate();

		operator ImVec2() const;

		std::string to_string() const;
		bool is_zero() const;

		math::vector cross(const math::vector& other) const;

	public:
		float x, y, z;
	};

	vector operator*(float scalar, const vector& vec);

	float distance(const vector& a, const vector& b);
	float distance_squared(const vector& a, const vector& b);
	float dot(const vector& a, const vector& b);
	vector cross(const vector& a, const vector& b);
	vector normalize(const vector& vec);

	vector orthogonal(const vector& vec);

	class vector2d
	{
	public:
		float x, y;

		vector2d();
		vector2d(float X, float Y);

		vector2d(const vector2d& other) = default;
		vector2d(vector2d&& other) = default;
		vector2d& operator=(const vector2d& other);

		vector2d operator+(const vector2d& other) const;
		vector2d& operator+=(const vector2d& other);

		vector2d operator-(const vector2d& other) const;
		vector2d& operator-=(const vector2d& other);

		vector2d operator*(float scalar) const;
		vector2d& operator*=(float scalar);

		vector2d operator/(float scalar) const;
		vector2d& operator/=(float scalar);

		bool operator==(const vector2d& other) const;
		bool operator!=(const vector2d& other) const;

		float length() const;
		vector2d normalized() const;

		vector2d& negate();

		operator ImVec2() const;
	};

	static const inline vector zero_vector(0.0f, 0.0f, 0.0f);
	static const inline vector up_vector(0.0f, 0.0f, 1.0f);
	static const inline vector right_vector(0.0f, 1.0f, 0.0f);
	static const inline vector forward_vector(1.0f, 0.0f, 0.0f);

	vector2d operator*(float scalar, const vector2d& vec);

	class vector4d : public vector
	{
	public:
		float w;

		vector4d();
		vector4d(float X, float Y, float Z, float W);
		vector4d(const vector& v, float W);
		vector4d(const vector4d& other) = default;
		vector4d& operator=(const vector4d& other) = default;

		vector4d operator+(const vector4d& other) const;
		vector4d operator-(const vector4d& other) const;
		vector4d operator*(float scalar) const;
		vector4d operator/(float scalar) const;

		bool operator==(const vector4d& other) const;
		bool operator!=(const vector4d& other) const;

		//vector4d operator*(const matrix& mat) const;
	};

	class angle
	{
	public:
		angle();
		angle(float pitch, float yaw, float roll);

		angle operator+(const angle& other) const;
		angle operator-(const angle& other) const;
		angle operator*(float scalar) const;
		angle operator/(float scalar) const;

		angle& operator+=(const angle& other);
		angle& operator-=(const angle& other);
		angle& operator*=(float scalar);
		angle& operator/=(float scalar);

		void normalize();
		angle normalized() const;

		vector to_vector() const;
		angle rotated(const angle& other) const;
		angle rotated(float pitch, float yaw, float roll) const;

		angle& negate();

		std::string to_string() const;
	private:
		static float normalize_axis(float axis);

	public:
		float pitch;
		float yaw;
		float roll;
	};

	static const inline angle zero_angle(0.0f, 0.0f, 0.0f);

	template<typename T>
	class alignas(16) type_matrix
	{
	public:
		using type = T;

		alignas(16) T m[4][4]{};

		type_matrix() = default;

		static type_matrix<T> identity();

		type_matrix<T> operator*(const type_matrix<T>& other) const;
		type_matrix<T> operator*(T scalar) const;
		type_matrix<T> operator+(const type_matrix<T>& other) const;
		type_matrix<T> operator-(const type_matrix<T>& other) const;
		type_matrix<T> transpose() const;

		vector4d operator*(const vector4d& vec) const;

		T* operator[](int row);
		const T* operator[](int row) const;
	};

	using matrix = type_matrix<float>;

	inline float remap_value(float val, float A, float B, float C, float D)
	{
		if (A == B)
			return ((val - B) >= 0 ? (D) : (C));
		return C + (D - C) * (val - A) / (B - A);
	}

	class quaternion
	{
	public:
		float x;
		float y;
		float z;
		float w;

	public:
		quaternion();
		quaternion(float x, float y, float z, float w);

	public:
		static quaternion identity();
		static quaternion from_axis_angle(const vector& axis, float radians);

	public:
		float length() const;
		float length_squared() const;

		quaternion normalized() const;
		void normalize();

		quaternion conjugate() const;
		quaternion inverse() const;

		vector rotate_vector(const vector& v) const;

	public:
		quaternion operator*(const quaternion& other) const;

		bool nearly_equal(const quaternion& other, float epsilon = 1e-8f) const;
	};

	class transform
	{
	public:
		transform();
		transform(const quaternion& rotation, const vector& translation, const vector& scale);

	public:
		static transform identity();

	public:
		const quaternion& get_rotation() const;
		const vector& get_translation() const;
		const vector& get_scale() const;

		void set_rotation(const quaternion& rotation);
		void set_translation(const vector& translation);
		void set_scale(const vector& scale);

	public:
		vector transform_position(const vector& p) const;
		vector transform_vector(const vector& v) const;
		vector transform_vector_no_scale(const vector& v) const;

		vector inverse_transform_position(const vector& p) const;
		vector inverse_transform_vector(const vector& v) const;
		vector inverse_transform_vector_no_scale(const vector& v) const;

		transform inverse() const;

	public:
		transform operator*(const transform& other) const;

		bool nearly_equal(const transform& other, float epsilon = 1e-8f) const;

	private:
		static vector component_mul(const vector& a, const vector& b);
		static vector component_div(const vector& a, const vector& b);

	private:
		quaternion rotation_;
		vector translation_;
		vector scale_;
	};
}

#endif // !_MATH_H
