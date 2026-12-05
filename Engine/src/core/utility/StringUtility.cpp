#include "NebulaPch.h"
#include "core/utility/StringUtility.h"

namespace nebula
{
	// MultiByteToWideChar / WideCharToMultiByte は、1 回目で変換後の長さを数え、2 回目で変換する
	std::wstring ToWide(std::string_view utf8)
	{
		if (utf8.empty()) { return {}; }
		const int size = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
		std::wstring result(static_cast<size_t>(size), L'\0');
		MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), result.data(), size);
		return result;
	}

	std::string ToUtf8(std::wstring_view wide)
	{
		if (wide.empty()) { return {}; }
		const int size = WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), nullptr, 0, nullptr, nullptr);
		std::string result(static_cast<size_t>(size), '\0');
		WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), result.data(), size, nullptr, nullptr);
		return result;
	}

	std::string ToLower(std::string_view str)
	{
		std::string result(str);
		// char のまま渡すと、UTF-8 の 0x80 以上のバイトが負の数になり、std::tolower が未定義の動作になる
		for (char& c : result) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
		return result;
	}

	bool EndsWith(std::string_view str, std::string_view suffix)
	{
		return str.size() >= suffix.size() && str.substr(str.size() - suffix.size()) == suffix;
	}

	bool ContainsNoCase(std::string_view text, std::string_view pattern)
	{
		return ToLower(text).find(ToLower(pattern)) != std::string::npos;
	}

	std::vector<std::string> Split(std::string_view str, char delimiter)
	{
		std::vector<std::string> result;
		size_t start = 0;
		while (true)
		{
			const size_t pos = str.find(delimiter, start);
			// pos が npos なら、substr は残りをすべて返す
			result.emplace_back(str.substr(start, pos - start));
			if (pos == std::string_view::npos) { break; }
			start = pos + 1;
		}
		return result;
	}
}
