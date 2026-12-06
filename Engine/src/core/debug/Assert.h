#pragma once
#include <format>
#include <string>
#include <utility>

// アサート：「ここでは必ずこうなっているはず」という前提を確かめる。
//
//   NEBULA_ASSERT(index < size, "index {} is out of range ({})", index, size);
//
// メッセージは省略できる。書くときは std::format と同じ {} の書式を使う。
//
//   NEBULA_ASSERT … Debug 構成だけで調べ、失敗したらその行でデバッガを止める。
//                   Release / Game では条件の式ごと消えるので、重い確認を書いてもよい。
//   NEBULA_VERIFY … すべての構成で調べ、失敗したらプログラムを終了する。
//                   このまま続けると壊れたデータで動いてしまう、致命的な状態に使う。
//
// ファイルが見つからないなど、起こりうる失敗には使わない（ログを出して処理を続ける）。

namespace nebula::detail
{
	// 失敗をログ（Error）に出す。場所は ASSERT を書いたファイルと行になる
	void ReportAssertFailure(const char* expr, const char* file, int line, const std::string& message);

	// 失敗をログに出し、DebugBreakAndAbort する
	[[noreturn]] void FailVerify(const char* expr, const char* file, int line, const std::string& message);

	// デバッガがつながっていれば止めてから、プログラムを終了する（VERIFY と Logger::Fatal が使う）
	[[noreturn]] void DebugBreakAndAbort();

	// メッセージを省略したとき
	inline std::string AssertMessage() { return {}; }

	// format_string なので、{} と引数の数が合わなければコンパイルエラーになる
	template <class... Args>
	std::string AssertMessage(std::format_string<Args...> fmt, Args&&... args)
	{
		return std::format(fmt, std::forward<Args>(args)...);
	}
}

#if NEBULA_DEBUG
// __debugbreak をマクロの中に書くのは、止まる場所を ASSERT を書いた行にするため
#define NEBULA_ASSERT(cond, ...)                                                                              \
	do                                                                                                        \
	{                                                                                                         \
		if (!(cond))                                                                                          \
		{                                                                                                     \
			::nebula::detail::ReportAssertFailure(#cond, __FILE__, __LINE__, ::nebula::detail::AssertMessage(__VA_ARGS__)); \
			__debugbreak();                                                                                   \
		}                                                                                                     \
	} while (false)
#else
// sizeof の中の式は実行されない。式が正しいかのコンパイルの確認だけを残し、
// 条件にしか使っていない変数が「未使用」と警告されるのも防ぐ
#define NEBULA_ASSERT(cond, ...) do { (void)sizeof(cond); } while (false)
#endif

#define NEBULA_VERIFY(cond, ...)                                                                              \
	do                                                                                                        \
	{                                                                                                         \
		if (!(cond))                                                                                          \
		{                                                                                                     \
			::nebula::detail::FailVerify(#cond, __FILE__, __LINE__, ::nebula::detail::AssertMessage(__VA_ARGS__)); \
		}                                                                                                     \
	} while (false)
