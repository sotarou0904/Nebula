#include "TestFramework.h"
#include "core/log/FileSink.h"
#include "core/utility/StringUtility.h"

#include <algorithm>
#include <chrono>
#include <format>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

using namespace nebula;
namespace fs = std::filesystem;

namespace
{
	// テストごとに空の一時フォルダを用意し、終わったら消す
	struct TempDirectory
	{
		fs::path path = fs::temp_directory_path() / L"NebulaFileSinkTest";

		TempDirectory()
		{
			std::error_code ec;
			fs::remove_all(path, ec);
			fs::create_directories(path, ec);
		}
		~TempDirectory()
		{
			std::error_code ec;
			fs::remove_all(path, ec);
		}

		LogSettings Settings(uint32_t keepHistory = 10) const
		{
			LogSettings settings;
			settings.directory = ToUtf8(path.wstring());
			settings.fileName = "Test.log";
			settings.keepHistory = keepHistory;
			return settings;
		}
	};

	std::string ReadAll(const fs::path& path)
	{
		std::ifstream in(path, std::ios::binary);
		return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
	}

	size_t CountHistory(const fs::path& directory)
	{
		size_t count = 0;
		for (const auto& entry : fs::directory_iterator(directory / L"history")) { count += entry.is_regular_file() ? 1 : 0; }
		return count;
	}
}

NEBULA_TEST(FileSink, WritesHeaderAndRecords)
{
	TempDirectory temp;
	{
		FileSink sink;
		NEBULA_REQUIRE(sink.Open(temp.Settings()));
		NEBULA_CHECK(sink.GetPath().ends_with("Test.log"));

		LogRecord record;
		record.level = LogLevel::Warning;
		record.category = "Asset";
		record.file = "C:/project/src/Texture.cpp";
		record.line = 42;
		record.mainThread = true;
		record.message = "テクスチャが見つかりません";
		sink.Write(record);
		sink.Flush();
	}

	const std::string text = ReadAll(temp.path / L"Test.log");
	NEBULA_CHECK(text.starts_with("Nebula log  "));
	NEBULA_CHECK(text.find("Warn  Asset      main | テクスチャが見つかりません  (Texture.cpp:42)") != std::string::npos);
}

NEBULA_TEST(FileSink, MovesPreviousLogToHistoryAndKeepsLimit)
{
	TempDirectory temp;
	const fs::path logPath = temp.path / L"Test.log";
	const auto now = fs::file_time_type::clock::now();

	for (int run = 0; run < 4; ++run)
	{
		FileSink sink;
		NEBULA_REQUIRE(sink.Open(temp.Settings(2)));
		LogRecord record;
		record.message = std::format("run {}", run);
		sink.Write(record);
		sink.Flush();
		// 履歴の名前は最後に書いた時刻で決まるので、実行ごとに 1 時間ずつずらして名前が重ならないようにする
		std::error_code ec;
		fs::last_write_time(logPath, now - std::chrono::hours(10 - run), ec);
	}

	// 4 回開いたので前回分は 3 つできるが、残すのは新しい 2 つだけ
	NEBULA_CHECK_EQ(CountHistory(temp.path), 2u);

	std::vector<fs::path> files;
	for (const auto& entry : fs::directory_iterator(temp.path / L"history")) { files.push_back(entry.path()); }
	std::sort(files.begin(), files.end());
	NEBULA_REQUIRE(files.size() == 2);
	NEBULA_CHECK(ReadAll(files[0]).find("run 1") != std::string::npos);
	NEBULA_CHECK(ReadAll(files[1]).find("run 2") != std::string::npos);
	NEBULA_CHECK(files[0].filename().wstring().starts_with(L"Test_"));
	// いまのファイルは最後の実行のもの
	NEBULA_CHECK(ReadAll(logPath).find("run 3") != std::string::npos);
}
