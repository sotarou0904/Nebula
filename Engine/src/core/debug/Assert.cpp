#include "NebulaPch.h"
#include "core/debug/Assert.h"

#include <cstdio>
#include <cstdlib>

namespace nebula::detail
{
	void ReportAssertFailure(const char* expr, const char* file, int line, const std::string& message)
	{
		// 「ファイル(行): 」で始めると、Visual Studio の出力ウィンドウでダブルクリックしてその行へ飛べる
		const std::string text = message.empty()
			? std::format("{}({}): Assertion failed: {}\n", file, line, expr)
			: std::format("{}({}): Assertion failed: {} : {}\n", file, line, expr, message);

		// TODO: Logger を移植したら、Logger を通して出力する
		// /utf-8 でビルドしているので __FILE__ は UTF-8。OutputDebugStringA は ANSI（日本語環境では Shift_JIS）として
		// 解釈するため、パスに日本語があると化ける。ワイド文字に直して渡す
		const int length = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
		std::wstring wide(length, L'\0');
		MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), wide.data(), length);
		OutputDebugStringW(wide.c_str());

		std::fputs(text.c_str(), stderr);
	}

	void FailVerify(const char* expr, const char* file, int line, const std::string& message)
	{
		ReportAssertFailure(expr, file, line, message);

		// デバッガがないときに __debugbreak すると、その場で落ちてしまう
		if (IsDebuggerPresent())
		{
			__debugbreak();
		}
		std::abort();
	}
}
