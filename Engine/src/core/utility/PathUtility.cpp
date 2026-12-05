#include "NebulaPch.h"
#include "core/utility/PathUtility.h"
#include "core/utility/StringUtility.h"

#include <algorithm>

namespace nebula
{
	std::string NormalizePath(std::string_view path)
	{
		std::string result(path);
		std::replace(result.begin(), result.end(), '\\', '/');
		return result;
	}

	std::string GetFileName(std::string_view path)
	{
		const size_t pos = path.find_last_of("/\\");
		return std::string(pos == std::string_view::npos ? path : path.substr(pos + 1));
	}

	// 先にファイル名だけにしてから '.' を探す（"a.b/c" のフォルダ名の '.' を拡張子と取り違えないため）
	std::string GetStem(std::string_view path)
	{
		const std::string name = GetFileName(path);
		const size_t pos = name.find_last_of('.');
		return pos == std::string::npos ? name : name.substr(0, pos);
	}

	std::string GetExtension(std::string_view path)
	{
		const std::string name = GetFileName(path);
		const size_t pos = name.find_last_of('.');
		return pos == std::string::npos ? std::string() : ToLower(name.substr(pos));
	}

	std::string GetDirectory(std::string_view path)
	{
		const size_t pos = path.find_last_of("/\\");
		return pos == std::string_view::npos ? std::string() : NormalizePath(path.substr(0, pos + 1));
	}
}
