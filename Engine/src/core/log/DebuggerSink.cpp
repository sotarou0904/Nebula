#include "NebulaPch.h"
#include "core/log/DebuggerSink.h"
#include "core/utility/StringUtility.h"

namespace nebula
{
	void DebuggerSink::Write(const LogRecord& record)
	{
		std::string line;
		if (record.level >= LogLevel::Warning)
		{
			// コンパイラのエラーと同じ「ファイル(行): error: 」の形にすると、
			// 出力ウィンドウでダブルクリックしてその行へ飛べ、エラー一覧にも出る
			line = std::format("{}({}): {}: [{}] {}\n", record.file, record.line,
				record.level == LogLevel::Warning ? "warning" : "error", record.category, record.message);
		}
		else
		{
			line = std::format("[{:<5}] [{}] {}\n", ToString(record.level), record.category, record.message);
		}
		// A 版は文字列を Shift_JIS として読むので、日本語が化けないよう UTF-16 にして W 版で渡す
		OutputDebugStringW(ToWide(line).c_str());
	}
}
