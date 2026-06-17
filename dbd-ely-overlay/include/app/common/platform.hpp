#ifndef _PLATFORM_H
#define _PLATFORM_H

#include <cstdint>
#include <cstddef>
#include <cstring>
#include <concepts>
#include <type_traits>
#include <string>
#include <format>

#if defined(_MSC_VER)
#define FORCEINLINE __forceinline
#else
#define FORCEINLINE inline __attribute__((always_inline))
#endif

#if defined(_DEBUG)
#define FORCEINLINE_DEBUG_ONLY FORCEINLINE
#define FORCEINLINE_RELEASE_ONLY inline
#else
#define FORCEINLINE_DEBUG_ONLY inline
#define FORCEINLINE_RELEASE_ONLY FORCEINLINE
#endif

using int8 = std::int8_t;
using int16 = std::int16_t;
using int32 = std::int32_t;
using int64 = std::int64_t;

using uint8 = std::uint8_t;
using uint16 = std::uint16_t;
using uint32 = std::uint32_t;
using uint64 = std::uint64_t;

using float32 = float;
using float64 = double;

using usize = std::size_t;
using isize = std::ptrdiff_t;

using uintptr = std::uintptr_t;
using intptr = std::intptr_t;

using byte = std::uint8_t;

using pointer = void*;

using string = std::string;
using wstring = std::wstring;

/*
using string8 = std::string;
using string16 = std::u16string;   
using string32 = std::u32string;
*/

#endif // !_PLATFORM_H
