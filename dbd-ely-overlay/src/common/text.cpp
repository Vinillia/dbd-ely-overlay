#include <app/common/text.hpp>

#include <Windows.h>
#include <algorithm>

using namespace overlay;

string text::utf16_to_utf8(const wstring& string)
{
	if (string.empty())
		return {};

	int size_needed = WideCharToMultiByte(CP_UTF8, 0, string.data(), static_cast<int>(string.size()), nullptr, 0, nullptr, nullptr);
	std::string result(size_needed, 0);

	WideCharToMultiByte(CP_UTF8, 0, string.data(), static_cast<int>(string.size()), &result[0], size_needed, nullptr, nullptr);
	return result;
}

wstring text::utf8_to_utf16(const string& string)
{
	if (string.empty())
		return {};

	int size_needed = MultiByteToWideChar(CP_UTF8, 0, string.data(), static_cast<int>(string.size()), nullptr, 0);
	std::wstring result(size_needed, 0);

	MultiByteToWideChar(CP_UTF8, 0, string.data(), static_cast<int>(string.size()), &result[0], size_needed);
	return result;
}

string text::to_lower(const std::string& str)
{
	std::string result;
	result.resize(str.size());
	std::transform(str.begin(), str.end(), result.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	return result;
}