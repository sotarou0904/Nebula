#include "TestFramework.h"
#include "core/debug/Assert.h"
#include "core/log/Logger.h"

#include <cstring>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

using namespace nebula;

namespace
{
	inline constexpr LogCategory kTestCategory{ "Test" };

	// 受け取ったログのうち、テスト用のカテゴリのものだけを記録する
	class RecordingSink final : public LogSink
	{
	public:
		void Write(const LogRecord& record) override
		{
			if (std::strcmp(record.category, kTestCategory.name) != 0) { return; }
			std::lock_guard lock(mMutex);
			mRecords.push_back(record);
		}

		std::vector<LogRecord> Records()
		{
			std::lock_guard lock(mMutex);
			return mRecords;
		}

	private:
		std::mutex mMutex;
		std::vector<LogRecord> mRecords;
	};

	// テストの間だけ Sink を登録し、レベルを元に戻す
	struct ScopedSink
	{
		std::shared_ptr<RecordingSink> sink = std::make_shared<RecordingSink>();
		LogLevel previousLevel = Logger::GetLevel();

		ScopedSink() { Logger::AddSink(sink); }
		~ScopedSink()
		{
			Logger::RemoveSink(sink);
			Logger::SetLevel(previousLevel);
		}

		std::vector<LogRecord> Flush()
		{
			Logger::Flush();
			return sink->Records();
		}
	};
}

NEBULA_TEST(Logger, WritesFormattedMessageWithCategoryAndLocation)
{
	ScopedSink scoped;
	const uint32_t line = __LINE__ + 1;
	Logger::Info(kTestCategory, "value is {} and {}", 42, "text");

	const auto records = scoped.Flush();
	NEBULA_REQUIRE(records.size() == 1);
	NEBULA_CHECK_EQ(records[0].message, "value is 42 and text");
	NEBULA_CHECK(records[0].level == LogLevel::Info);
	NEBULA_CHECK_EQ(records[0].line, line);
	NEBULA_CHECK(std::strstr(records[0].file, "LoggerTests.cpp") != nullptr);
	NEBULA_CHECK(records[0].mainThread);
}

NEBULA_TEST(Logger, LevelFiltersLighterLogs)
{
	ScopedSink scoped;
	Logger::SetLevel(LogLevel::Warning);
	Logger::Info(kTestCategory, "hidden");
	Logger::Warning(kTestCategory, "shown");
	Logger::Error(kTestCategory, "shown");

	const auto records = scoped.Flush();
	NEBULA_REQUIRE(records.size() == 2);
	NEBULA_CHECK(records[0].level == LogLevel::Warning);
	NEBULA_CHECK(records[1].level == LogLevel::Error);
}

NEBULA_TEST(Logger, CompileLevelRemovesDebugInGame)
{
	ScopedSink scoped;
	Logger::SetLevel(LogLevel::Trace);
	Logger::Debug(kTestCategory, "debug");

	const auto records = scoped.Flush();
	// Game 構成では Debug がコードごと消える
	const size_t expected = kLogCompileLevel <= LogLevel::Debug ? 1u : 0u;
	NEBULA_CHECK_EQ(records.size(), expected);
}

NEBULA_TEST(Logger, ManyThreadsLoseNothing)
{
	ScopedSink scoped;
	constexpr int kThreads = 4;
	constexpr int kPerThread = 1000;

	std::vector<std::thread> threads;
	for (int t = 0; t < kThreads; ++t)
	{
		threads.emplace_back([t] {
			for (int i = 0; i < kPerThread; ++i) { Logger::Info(kTestCategory, "{}-{}", t, i); }
		});
	}
	for (auto& thread : threads) { thread.join(); }

	const auto records = scoped.Flush();
	NEBULA_CHECK_EQ(records.size(), static_cast<size_t>(kThreads * kPerThread));

	bool noneOnMain = true;
	for (const auto& record : records) { noneOnMain &= !record.mainThread; }
	NEBULA_CHECK(noneOnMain);
}

NEBULA_TEST(Logger, AssertFailureIsLoggedAtAssertLine)
{
	// NEBULA_ASSERT は失敗するとデバッガで止まるので、中で呼ばれる関数を直接呼ぶ
	struct CoreSink final : LogSink
	{
		std::vector<LogRecord> records;
		void Write(const LogRecord& record) override
		{
			if (std::strcmp(record.category, LogCategories::Core.name) == 0) { records.push_back(record); }
		}
	};
	auto sink = std::make_shared<CoreSink>();
	Logger::AddSink(sink);
	detail::ReportAssertFailure("a < b", "Some/File.cpp", 123, "message");
	Logger::Flush();
	Logger::RemoveSink(sink);

	NEBULA_REQUIRE(sink->records.size() == 1);
	NEBULA_CHECK(sink->records[0].level == LogLevel::Error);
	NEBULA_CHECK_EQ(std::string(sink->records[0].file), "Some/File.cpp");
	NEBULA_CHECK_EQ(sink->records[0].line, 123u);
	NEBULA_CHECK_EQ(sink->records[0].message, "Assertion failed: a < b : message");
}

NEBULA_TEST(Logger, HistoryKeepsRecordsAndVersion)
{
	const uint64_t before = Logger::GetVersion();
	Logger::Info(kTestCategory, "history check");
	NEBULA_CHECK(Logger::GetVersion() > before);

	bool found = false;
	Logger::ForEach([&](const LogRecord& record) { found |= record.message == "history check"; });
	NEBULA_CHECK(found);
}
