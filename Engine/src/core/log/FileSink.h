#pragma once
#include "core/log/LogSink.h"

#include <fstream>
#include <string>

namespace nebula
{
	// ファイルへ書く出力先。起動ごとに新しいファイルにし、前回のファイルは history/ へ日時付きの名前で移す
	// （「さっき落ちたときのログ」をあとから見られるように）
	class FileSink final : public LogSink
	{
	public:
		// 前回のファイルを移してから、新しいファイルを開く。開けなければ false
		bool Open(const LogSettings& settings);
		// 開いた（開こうとした）ファイルのパス（UTF-8）
		const std::string& GetPath() const { return mPath; }

		void Write(const LogRecord& record) override;
		void Flush() override;

	private:
		std::ofstream mFile;
		std::string mPath;
	};
}
