#pragma once
#include "core/log/LogSink.h"

namespace nebula
{
	// Visual Studio の出力ウィンドウへ書く出力先（Logger が最初から登録している）
	class DebuggerSink final : public LogSink
	{
	public:
		void Write(const LogRecord& record) override;
	};
}
