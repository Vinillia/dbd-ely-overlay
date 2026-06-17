#ifndef _CONFIG_H
#define _CONFIG_H

#include <string>
#include <unordered_map>

#include <stdexcept>
#include <memory>
#include <mutex>
#include <functional>
#include <array>
#include <sstream>
#include <istream>

namespace overlay::app
{
	template <typename T>
	concept arithmetic = requires(T a, T b)
	{
		{ a + b } -> std::same_as<T>;
		{ a - b } -> std::same_as<T>;
		{ a / b } -> std::same_as<T>;
	};

	class config
	{
	private:
		class variable : public std::enable_shared_from_this<variable>
		{
		public:
			virtual ~variable() = default;

			virtual std::string to_string() const = 0;
			virtual void from_string(const std::string& value) = 0;

			std::shared_ptr<variable> make_shared()
			{
				return shared_from_this();
			}
		};

	public:
		template <typename T>
		class variable_value : public variable
		{
		public:
			using value_type = T;

		public:
			variable_value() = default;
			variable_value(const T& _value) : value(_value) {}

			virtual std::string to_string() const override
			{
				if constexpr (std::is_same_v<T, std::string>)
				{
					return value;
				}
				else
				{
					return std::to_string(value);
				}
			}

		public:
			T value;
		};

		template <arithmetic T>
		class variable_value_integral : public variable_value<T>
		{
		public:
			using variable_value<T>::variable_value;
			using variable_value<T>::value;

			variable_value_integral operator+(const variable_value_integral& other) const
			{
				return variable_value_integral(value + other.value);
			}

			variable_value_integral operator-(const variable_value_integral& other) const
			{
				return variable_value_integral(value - other.value);
			}

			variable_value_integral operator*(const variable_value_integral& other) const
			{
				return variable_value_integral(value * other.value);
			}

			variable_value_integral operator/(const variable_value_integral& other) const
			{
				if (other.value == 0)
				{
					throw std::runtime_error("division by zero");
				}

				return variable_value_integral(value / other.value);
			}

			variable_value_integral operator%(const variable_value_integral& other) const
			{
				if (other.value == 0)
				{
					throw std::runtime_error("division by zero");
				}

				return variable_value_integral(value % other.value);
			}

			variable_value_integral& operator+=(const variable_value_integral& other)
			{
				value += other.value;
				return *this;
			}

			variable_value_integral& operator-=(const variable_value_integral& other)
			{
				value -= other.value;
				return *this;
			}

			variable_value_integral& operator*=(const variable_value_integral& other)
			{
				value *= other.value;
				return *this;
			}

			variable_value_integral& operator/=(const variable_value_integral& other)
			{
				if (other.value == 0)
				{
					throw std::runtime_error("division by zero");
				}
				value /= other.value;
				return *this;
			}

			variable_value_integral& operator%=(const variable_value_integral& other)
			{
				if (other.value == 0)
				{
					throw std::runtime_error("division by zero");
				}
				value %= other.value;
				return *this;
			}

			variable_value_integral operator+() const
			{
				return *this;
			}

			variable_value_integral operator-() const
			{
				return variable_value_integral(-value);
			}

			virtual void from_string(const std::string& new_value)
			{}
		};

		class variable_int : public variable_value_integral<int>
		{
		public:
			using variable_value_integral<int>::variable_value_integral;

			operator int() const noexcept
			{
				return value;
			}

			variable_int& operator=(int new_value)
			{
				value = new_value;
				return *this;
			}

			virtual void from_string(const std::string& new_value) override
			{
				value = std::stoi(new_value);
			}
		};

		template<typename TEnum>
		class variable_enum : public variable_int
		{
		public:
			using variable_int::variable_int;

			operator TEnum() const noexcept
			{
				return static_cast<TEnum>(value);
			}

			variable_enum& operator=(TEnum new_value)
			{
				value = static_cast<int>(new_value);
				return *this;
			}
		};

		class variable_bool : public variable_int
		{
		public:
			using variable_int::variable_int;

			operator bool() const noexcept
			{
				return static_cast<bool>(value);
			}

			variable_bool& operator=(bool new_value)
			{
				value = static_cast<int>(new_value);
				return *this;
			}
		};

		class variable_float : public variable_value_integral<float>
		{
		public:
			using variable_value_integral<float>::variable_value_integral;

			operator float() const noexcept
			{
				return value;
			}

			variable_float& operator=(float new_value)
			{
				value = new_value;
				return *this;
			}

			virtual void from_string(const std::string& new_value) override
			{
				value = std::stof(new_value);
			}
		};

		template <arithmetic T, std::size_t N>
		class variable_vector : public variable
		{
		public:
			using scalar_type = T;
			using value_type = std::array<T, N>;

		public:
			variable_vector() = default;
			variable_vector(const value_type& new_value) : value(new_value) {}

			template <typename... Args>
				requires (sizeof...(Args) == N && (std::convertible_to<Args, T> && ...))
			variable_vector(Args... args)
				: value{ static_cast<T>(args)... }
			{}

			operator const value_type& () const noexcept
			{
				return value;
			}

			variable_vector& operator=(const value_type& new_value)
			{
				value = new_value;
				return *this;
			}

			T& operator[](std::size_t index) noexcept
			{
				return value[index];
			}

			const T& operator[](std::size_t index) const noexcept
			{
				return value[index];
			}

			virtual std::string to_string() const override
			{
				std::string result;

				for (std::size_t i = 0; i < N; ++i)
				{
					if (i > 0)
						result += ", ";

					result += std::to_string(value[i]);
				}

				return result;
			}

			virtual void from_string(const std::string& new_value) override
			{
				std::string normalized = new_value;

				for (char& ch : normalized)
				{
					if (ch == ',' || ch == ';')
						ch = ' ';
				}

				std::stringstream ss(normalized);

				for (std::size_t i = 0; i < N; ++i)
				{
					if constexpr (std::is_integral_v<T>)
					{
						long long temp{};
						if (!(ss >> temp))
							throw std::runtime_error("invalid vector format");

						value[i] = static_cast<T>(temp);
					}
					else
					{
						long double temp{};
						if (!(ss >> temp))
							throw std::runtime_error("invalid vector format");

						value[i] = static_cast<T>(temp);
					}
				}

				std::string extra;
				if (ss >> extra)
					throw std::runtime_error("too many vector components");
			}

		public:
			value_type value{};
		};

		using variable_vec2 = variable_vector<float, 2>;
		using variable_vec3 = variable_vector<float, 3>;
		using variable_vec4 = variable_vector<float, 4>;

		class variable_string : public variable_value<std::string>
		{
		public:
			using variable_value<std::string>::variable_value;

			operator std::string() const noexcept
			{
				return value;
			}

			variable_string& operator=(std::string new_value)
			{
				value = new_value;
				return *this;
			}

			virtual void from_string(const std::string& new_value) override
			{
				value = new_value;
			}
		};

		class variable_custom : public variable
		{
		public:
			using to_string_fn = std::function<std::string()>;
			using from_string_fn = std::function<void(const std::string&)>;

			variable_custom() = default;

			variable_custom(to_string_fn to, from_string_fn from)
				: _to_string(std::move(to)), _from_string(std::move(from))
			{}

			void set_handlers(to_string_fn to, from_string_fn from)
			{
				_to_string = std::move(to);
				_from_string = std::move(from);
			}

			virtual std::string to_string() const override
			{
				return _to_string ? _to_string() : std::string();
			}

			virtual void from_string(const std::string& value) override
			{
				if (_from_string)
					_from_string(value);
			}

		private:
			to_string_fn _to_string;
			from_string_fn _from_string;
		};

		template<typename T>
		using category = std::unordered_map<std::string, T>;

		using settings_loadtime = std::unordered_map<std::string, category<std::shared_ptr<variable>>>;
		using settings_runtime = std::unordered_map<std::string, category<variable*>>;

		class scoped_category
		{
		public:
			scoped_category(config* desired_config, const char* category) : _config(desired_config), _category(category), _lock(desired_config->_mutex) {}


			void add_variable(const char* key, variable* variable)
			{
				_config->add_variable(_category, key, variable);
			}

			const auto begin() const
			{
				return _config->_settings_loadtime[_category].begin();
			}

			const auto end() const
			{
				return _config->_settings_loadtime[_category].cend();
			}

		private:
			config* _config;
			const char* _category;
			std::unique_lock<std::recursive_mutex> _lock;
		};

	public:
		config();

		void load_from_stream(std::istream& stream);
		void load_from_file(const char* filename);
		void load_from_buffer(std::string_view buffer);

		void save_to_file(const char* filename);

		void add_variable(const char* category, const char* key, variable* variable);
		void remove_variable(const char* category, const char* key);

		const auto begin() const
		{
			return _settings_loadtime.cbegin();
		}

		const auto end() const
		{
			return _settings_loadtime.cend();
		}

	private:
		template <typename T>
		std::shared_ptr<variable> create_variable(const std::string& value);

	private:
		settings_loadtime _settings_loadtime;
		settings_runtime _settings_runtime;

		std::string _current_category_name;
		std::string _filename;
		std::recursive_mutex _mutex;
	};

	extern config config_;
}

#endif // !_CONFIG_
