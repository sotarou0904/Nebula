#pragma once
#include <string_view>

namespace nebula
{
	// エンジンのバージョン
	inline constexpr int kVersionMajor = 0;
	inline constexpr int kVersionMinor = 1;
	inline constexpr int kVersionPatch = 0;

	// "Nebula 0.1.0 (Debug)" のような表示用の文字列
	std::string_view GetVersionString();
}
