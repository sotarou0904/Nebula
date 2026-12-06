#pragma once
#include "core/log/LogTypes.h"

namespace nebula
{
	// ログの出力先の基底。出力先（VS の出力ウィンドウ、ファイル、エディタのコンソールなど）ごとに継承し、
	// Logger::AddSink で登録する。
	// Write と Flush はログ専用スレッドから順に呼ばれるので、出力先の中でロックを取らなくてよい
	class LogSink
	{
	public:
		virtual ~LogSink() = default;
		virtual void Write(const LogRecord& record) = 0;
		// まとめて書き終えたときに呼ばれる。バッファに溜める出力先は、ここで書き出す
		virtual void Flush() {}
	};
}
