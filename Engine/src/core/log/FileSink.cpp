#include "NebulaPch.h"
#include "core/log/FileSink.h"
#include "core/utility/PathUtility.h"
#include "core/utility/StringUtility.h"

#include <algorithm>
#include <filesystem>

namespace nebula
{
	namespace
	{
		std::string Timestamp(const SYSTEMTIME& t)
		{
			return std::format("{:04}{:02}{:02}_{:02}{:02}{:02}", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
		}

		// 前回のファイルを history/ へ移し、古いものから消して keep 個にする
		//   例: logs/Nebula.log → logs/history/Nebula_20261206_153012.log
		// 付ける日時は今ではなく、前回のファイルを最後に書いた時刻（= 前回の終了時刻）にする。
		// 同じ秒に終わったものは同じ名前になり、上書きされる
		void MoveToHistory(const std::filesystem::path& path, uint32_t keep)
		{
			namespace fs = std::filesystem;
			std::error_code ec;
			const fs::path history = path.parent_path() / L"history";
			fs::create_directories(history, ec);

			SYSTEMTIME lastWrite = {};
			WIN32_FILE_ATTRIBUTE_DATA attributes = {};
			if (GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &attributes))
			{
				// FILETIME は UTC なので、PC の時刻にしてから年月日に分ける
				FILETIME local;
				FileTimeToLocalFileTime(&attributes.ftLastWriteTime, &local);
				FileTimeToSystemTime(&local, &lastWrite);
			}
			const std::wstring name = path.stem().wstring() + L"_" + ToWide(Timestamp(lastWrite)) + path.extension().wstring();
			fs::rename(path, history / name, ec);

			std::vector<fs::path> files;
			for (const auto& entry : fs::directory_iterator(history, ec))
			{
				if (entry.is_regular_file() && entry.path().extension() == path.extension()) { files.push_back(entry.path()); }
			}
			// 名前に日時が入っているので、名前順がそのまま古い順になる
			std::sort(files.begin(), files.end());
			for (size_t i = 0; i + keep < files.size(); ++i)
			{
				fs::remove(files[i], ec);
			}
		}
	}

	bool FileSink::Open(const LogSettings& settings)
	{
		namespace fs = std::filesystem;
		std::error_code ec;
		const fs::path directory = ToWide(settings.directory);
		fs::create_directories(directory, ec);
		const fs::path path = directory / ToWide(settings.fileName);
		mPath = ToUtf8(path.wstring());

		if (fs::exists(path, ec)) { MoveToHistory(path, settings.keepHistory); }

		mFile.open(path, std::ios::trunc);
		if (!mFile) { return false; }

		SYSTEMTIME now;
		GetLocalTime(&now);
		mFile << std::format("Nebula log  {:04}-{:02}-{:02} {:02}:{:02}:{:02}  pid {}\n",
			now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond, GetCurrentProcessId());
		mFile << "time         elapsed   level category thread | message  (source)\n";
		return true;
	}

	// 1 件を 1 行で書く。列の幅をそろえて、テキストエディタで縦に読みやすくする
	void FileSink::Write(const LogRecord& record)
	{
		if (!mFile) { return; }
		const std::string thread = record.mainThread ? std::string("main") : std::to_string(record.threadId);
		mFile << std::format("{:02}:{:02}:{:02}.{:03} {:9.3f} {:<5} {:<8} {:>6} | {}  ({}:{})\n",
			record.hour, record.minute, record.second, record.millisecond, record.time,
			ToString(record.level), record.category, thread,
			record.message, GetFileName(record.file), record.line);
	}

	// ofstream はメモリに溜めてからまとめて書くので、落ちたときに最後のログが消えないよう、ここで書き出す
	void FileSink::Flush()
	{
		if (mFile) { mFile.flush(); }
	}
}
