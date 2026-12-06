#include "NebulaPch.h"
#include "core/debug/Assert.h"
#include "core/log/Logger.h"

#include <cstdlib>

namespace nebula::detail
{
	void ReportAssertFailure(const char* expr, const char* file, int line, const std::string& message)
	{
		std::string text = message.empty()
			? std::format("Assertion failed: {}", expr)
			: std::format("Assertion failed: {} : {}", expr, message);
		// Error は書き終わるまで待つので、このあと止まったり終了したりしてもログは残る
		Logger::Write(LogLevel::Error, LogCategories::Core, file, static_cast<uint32_t>(line), std::move(text));
	}

	void FailVerify(const char* expr, const char* file, int line, const std::string& message)
	{
		ReportAssertFailure(expr, file, line, message);
		DebugBreakAndAbort();
	}

	void DebugBreakAndAbort()
	{
		// デバッガがないときに __debugbreak すると、その場で落ちてしまう
		if (IsDebuggerPresent())
		{
			__debugbreak();
		}
		std::abort();
	}
}
