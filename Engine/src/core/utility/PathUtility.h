#pragma once
#include <string>
#include <string_view>

// パスの操作（UTF-8 の文字列のまま扱う）
//
// エンジンの中では、パスの区切りを '/' にそろえる（Windows は '/' でも開ける）。
// 同じファイルを指すパスが同じ文字列になるので、アセットのキャッシュのキーにそのまま使える。
// 取り出す関数は、そろえていないパスが来てもよいように '\' も区切りとして扱う。
namespace nebula
{
	// '\' を '/' に置き換える。"./" や ".." はまとめず、大文字と小文字もそのまま
	std::string NormalizePath(std::string_view path);
	// "a/b/c.png" → "c.png"
	std::string GetFileName(std::string_view path);
	// "a/b/c.png" → "c"
	std::string GetStem(std::string_view path);
	// "a/b/c.PNG" → ".png"（比べやすいよう小文字にする）。".gitignore" は全体が拡張子になる
	std::string GetExtension(std::string_view path);
	// "a/b/c.png" → "a/b/"（最後の '/' を残す。区切りがなければ空）
	std::string GetDirectory(std::string_view path);
}
