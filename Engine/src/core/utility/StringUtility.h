#pragma once
#include <string>
#include <string_view>
#include <vector>

// 文字列の操作
//
// エンジンの中の文字列は、すべて UTF-8 の std::string で持つ。
// Windows の W 版の API（CreateFileW など）には ToWide で UTF-16 に変換してから渡し、
// API から受け取った文字列は ToUtf8 で戻す。
namespace nebula
{
	// UTF-8 → UTF-16
	std::wstring ToWide(std::string_view utf8);
	// UTF-16 → UTF-8
	std::string ToUtf8(std::wstring_view wide);

	// 英字（ASCII）だけを小文字にする。日本語などはそのまま
	std::string ToLower(std::string_view str);
	bool EndsWith(std::string_view str, std::string_view suffix);
	// 大文字と小文字を区別せずに探す。呼ぶたびにコピーを 2 つ作るので、大量の文字列を毎フレーム探す用途には向かない
	bool ContainsNoCase(std::string_view text, std::string_view pattern);
	// "a,b,,c" → ["a", "b", "", "c"]。区切りが続くと空の要素が入り、空の文字列からは空の要素が 1 つできる
	std::vector<std::string> Split(std::string_view str, char delimiter);
}
