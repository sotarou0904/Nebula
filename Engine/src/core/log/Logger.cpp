#include "NebulaPch.h"
#include "core/log/Logger.h"
#include "core/log/DebuggerSink.h"
#include "core/log/FileSink.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <deque>
#include <mutex>
#include <thread>

namespace nebula
{
	const char* ToString(LogLevel level)
	{
		switch (level)
		{
		case LogLevel::Trace: return "Trace";
		case LogLevel::Debug: return "Debug";
		case LogLevel::Info: return "Info";
		case LogLevel::Warning: return "Warn";
		case LogLevel::Error: return "Error";
		case LogLevel::Fatal: return "Fatal";
		}
		return "?";
	}

	// 流れ: Write（どのスレッドからでも）→ 履歴とキューに足す → ログ専用スレッドがキューをまとめて取り出す → 各 Sink へ書く
	//
	// ロックを 3 つに分けている
	//   queueMutex   … キューの出し入れ。Write が毎回取るので、短くしか持たない
	//   sinkMutex    … 出力先の一覧と書き込み。遅い書き込みの間も、ほかのスレッドがキューへ足せるように分ける
	//   historyMutex … エディタが履歴を読んでいる間も、キューへの追加を止めないように分ける
	namespace
	{
		constexpr size_t kMaxHistory = 2000;

		struct LogState
		{
			std::mutex queueMutex;
			std::condition_variable queueCv;   // キューに足されたことを、ログ専用スレッドへ知らせる
			std::condition_variable drainedCv; // 書き終えたことを、Flush で待っている側へ知らせる
			std::deque<LogRecord> queue;
			uint64_t pushed = 0;               // キューに足した数
			uint64_t written = 0;              // 書き終えた数（pushed と比べて Flush の待ち合わせをする）
			bool stop = false;
			std::thread worker;

			std::mutex sinkMutex;
			std::vector<std::shared_ptr<LogSink>> sinks;

			std::mutex historyMutex;
			std::deque<LogRecord> history;
			std::atomic<uint64_t> historyVersion = 0;

			std::atomic<LogLevel> minLevel = LogLevel::Debug;
			std::string filePath;
			const std::chrono::steady_clock::time_point startTime = std::chrono::steady_clock::now();
			// 最初にログを出したスレッドで作られるので、そのスレッドをメインスレッドとみなす
			const DWORD mainThreadId = GetCurrentThreadId();
		};

		LogState* CreateState()
		{
			LogState* state = new LogState();
			// 出力ウィンドウへの出力先は最初から入れておく（Initialize より前のログも見えるように）
			state->sinks.push_back(std::make_shared<DebuggerSink>());
			return state;
		}

		// 最初に使われたときに作り、解放しない。
		// ほかの static 変数の初期化や、プログラムの終了処理の中からログを出しても、壊れた状態に触らないため
		LogState& State()
		{
			static LogState* state = CreateState();
			return *state;
		}

		void WorkerLoop(LogState& s)
		{
			std::vector<LogRecord> batch;
			while (true)
			{
				{
					std::unique_lock lock(s.queueMutex);
					// 起きてよい条件を必ず書く（知らせがなくても起きることがあるため）
					s.queueCv.wait(lock, [&] { return s.stop || !s.queue.empty(); });
					if (s.queue.empty() && s.stop) { return; }
					// 1 件ずつ取り出すとロックの回数が増えるので、溜まっている分をまとめて移す
					batch.assign(std::make_move_iterator(s.queue.begin()), std::make_move_iterator(s.queue.end()));
					s.queue.clear();
				}
				{
					std::lock_guard lock(s.sinkMutex);
					for (const LogRecord& record : batch)
					{
						for (auto& sink : s.sinks) { sink->Write(record); }
					}
					for (auto& sink : s.sinks) { sink->Flush(); }
				}
				{
					std::lock_guard lock(s.queueMutex);
					s.written += batch.size();
				}
				s.drainedCv.notify_all();
				batch.clear();
			}
		}

		// queueMutex を持った状態で呼ぶ（2 つのスレッドが同時に作らないように）
		void EnsureWorker(LogState& s)
		{
			if (!s.worker.joinable() && !s.stop)
			{
				s.worker = std::thread(WorkerLoop, std::ref(s));
				SetThreadDescription(s.worker.native_handle(), L"Nebula Log");
			}
		}
	}

	void Logger::Initialize(const LogSettings& settings)
	{
		LogState& s = State();
		s.minLevel = settings.minLevel;

		auto file = std::make_shared<FileSink>();
		if (file->Open(settings))
		{
			// それまでのログを書き切ってから、履歴をファイルの先頭にまとめて書く（同じログを二重に書かないため）
			Flush();
			std::lock_guard lock(s.historyMutex);
			for (const LogRecord& record : s.history) { file->Write(record); }
			s.filePath = file->GetPath();
			// 履歴のロックを持ったまま足すので、その間に出たログも抜けずにファイルへ届く
			AddSink(std::move(file));
		}
		else
		{
			Warning(LogCategories::Core, "Failed to open log file: {}", file->GetPath());
		}

		// exit や main の終わりでも、残ったログを書き切ってからスレッドを止める
		std::atexit([] { Logger::Shutdown(); });
	}

	void Logger::Shutdown()
	{
		LogState& s = State();
		{
			std::lock_guard lock(s.queueMutex);
			if (s.stop) { return; }
			s.stop = true;
		}
		s.queueCv.notify_all();
		if (s.worker.joinable()) { s.worker.join(); }

		std::lock_guard lock(s.sinkMutex);
		for (auto& sink : s.sinks) { sink->Flush(); }
	}

	void Logger::Flush()
	{
		LogState& s = State();
		std::unique_lock lock(s.queueMutex);
		if (!s.worker.joinable() || s.stop) { return; }
		// 呼んだ時点の数までを待つ。待っている間にほかのスレッドが足した分まで待つと、終わらなくなることがある
		const uint64_t target = s.pushed;
		// ログ専用スレッドが止まっていても固まらないように、上限を付ける
		s.drainedCv.wait_for(lock, std::chrono::seconds(2), [&] { return s.written >= target; });
	}

	void Logger::SetLevel(LogLevel level) { State().minLevel = level; }
	LogLevel Logger::GetLevel() { return State().minLevel; }

	bool Logger::IsEnabled(LogLevel level)
	{
		// レベルを変えた直後の数件が古いレベルで判定されても困らないので、いちばん軽い読み方でよい
		return level >= kLogCompileLevel && level >= State().minLevel.load(std::memory_order_relaxed);
	}

	void Logger::AddSink(std::shared_ptr<LogSink> sink)
	{
		LogState& s = State();
		std::lock_guard lock(s.sinkMutex);
		s.sinks.push_back(std::move(sink));
	}

	void Logger::RemoveSink(const std::shared_ptr<LogSink>& sink)
	{
		LogState& s = State();
		std::lock_guard lock(s.sinkMutex);
		s.sinks.erase(std::remove(s.sinks.begin(), s.sinks.end(), sink), s.sinks.end());
	}

	const std::string& Logger::GetFilePath() { return State().filePath; }

	void Logger::Write(LogLevel level, LogCategory category, const char* file, uint32_t line, std::string message)
	{
		LogState& s = State();

		// 時刻は出したスレッドで取る（ログ専用スレッドで取ると、書くのが遅れた分だけずれる）
		LogRecord record;
		record.level = level;
		record.category = category.name;
		record.time = std::chrono::duration<double>(std::chrono::steady_clock::now() - s.startTime).count();
		SYSTEMTIME now;
		GetLocalTime(&now);
		record.hour = now.wHour;
		record.minute = now.wMinute;
		record.second = now.wSecond;
		record.millisecond = now.wMilliseconds;
		record.threadId = GetCurrentThreadId();
		record.mainThread = record.threadId == s.mainThreadId;
		record.file = file;
		record.line = line;
		record.message = std::move(message);

		{
			std::lock_guard lock(s.historyMutex);
			if (s.history.size() >= kMaxHistory) { s.history.pop_front(); }
			s.history.push_back(record);
			++s.historyVersion;
		}

		bool stopped;
		{
			std::lock_guard lock(s.queueMutex);
			stopped = s.stop;
			if (!stopped)
			{
				EnsureWorker(s);
				s.queue.push_back(record);
				++s.pushed;
			}
		}
		if (stopped)
		{
			// Shutdown のあとに出たログは、この場で直接書く
			std::lock_guard lock(s.sinkMutex);
			for (auto& sink : s.sinks)
			{
				sink->Write(record);
				sink->Flush();
			}
			return;
		}
		s.queueCv.notify_one();

		if (level >= LogLevel::Error) { Flush(); }
	}

	void Logger::ForEach(const std::function<void(const LogRecord&)>& func)
	{
		LogState& s = State();
		std::lock_guard lock(s.historyMutex);
		for (const LogRecord& record : s.history) { func(record); }
	}

	void Logger::Clear()
	{
		LogState& s = State();
		std::lock_guard lock(s.historyMutex);
		s.history.clear();
		++s.historyVersion;
	}

	uint64_t Logger::GetVersion() { return State().historyVersion; }
}
