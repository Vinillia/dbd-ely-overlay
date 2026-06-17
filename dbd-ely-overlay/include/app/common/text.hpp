#ifndef _TEXT_H
#define _TEXT_H

#include <app/common/platform.hpp>

namespace overlay::text
{
	string utf16_to_utf8(const wstring& string);
	wstring utf8_to_utf16(const string& string);

	string to_lower(const string& str);
}

#endif // !_TEXT_H
