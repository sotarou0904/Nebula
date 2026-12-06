#pragma once
#include "core/debug/Assert.h"
#include "core/log/LogSink.h"

#include <concepts>
#include <format>
#include <functional>
#include <memory>
#include <source_location>
#include <string_view>
#include <type_traits>

namespace nebula
{
	// 書式の文字列と、呼び出した場所をまとめて受け取る型。
	// 可変長の引数の後ろには既定引数を置けないので、source_location::current() を
	// 先頭の引数（書式の文字列）を受け取るコンストラクタの既定引数にして、呼び出した側の場所を記録する
	template <class... Args>
	struct LogFormat
	{
		template <class S> requires std::convertible_to<const S&, std::string_view>
		consteval LogFormat(const S& str, std::source_location loc = std::source_location::current())
			: fmt(str), location(loc) {}

		std::format_string<Args...> fmt;
		std::source_location location;
	};

	// Args を書式の文字列から推論させず、後ろの実際の値だけから決めるための別名
	template <class... Args>
	using LogFormatOf = LogFormat<std::type_identity_t<Args>...>;

	// どのスレッドから呼んでもよいロガー
	//
	//   Logger::Info(LogCategories::Render, "Loaded {}", path);
	//   Logger::Warning("value is {}", value);   // カテゴリを省略すると General
	//
	// 呼んだ側はキューに入れるだけで、出力先へ書くのはログ専用スレッドが行う
	// （ファイルへの書き込みは遅く、ゲームのスレッドで毎回待つとカクつくため）。
	// ただし Error 以上は、このあと落ちても残るように、書き終わるまで待つ
	class Logger
	{
	public:
		// 設定を反映してログファイルを開き、プログラムの終了時に Shutdown が呼ばれるようにする。
		// それより前に出たログも、ファイルの先頭にまとめて書かれる。起動の最初に 1 回だけ呼ぶ
		static void Initialize(const LogSettings& settings = {});
		// 残っているログを書き切ってから、ログ専用スレッドを止める。以後のログはその場で直接書く
		static void Shutdown();
		// 呼んだ時点までに出したログが、書き終わるまで待つ
		static void Flush();

		static void SetLevel(LogLevel level);
		static LogLevel GetLevel();
		static bool IsEnabled(LogLevel level);

		static void AddSink(std::shared_ptr<LogSink> sink);
		static void RemoveSink(const std::shared_ptr<LogSink>& sink);
		// 書いているログファイルのパス（UTF-8。開いていなければ空）
		static const std::string& GetFilePath();

		// 書式を済ませた 1 件を記録する。普段は下の Info などを使う
		// （Assert のように、呼び出した場所を自分で渡したいときに直接呼ぶ）
		static void Write(LogLevel level, LogCategory category, const char* file, uint32_t line, std::string message);

		// Trace / Debug / Info / Warning / Error を、カテゴリありとなしの 2 つずつ作る。
		// IsEnabled を先に調べるのは、出さないログのために std::format をしないため
#define NEBULA_LOG_LEVEL_FUNC(Name, Level)                                                                  \
		template <class... Args>                                                                            \
		static void Name(LogCategory category, LogFormatOf<Args...> fmt, Args&&... args)                    \
		{                                                                                                   \
			if constexpr (Level >= kLogCompileLevel)                                                        \
			{                                                                                               \
				if (IsEnabled(Level))                                                                       \
				{                                                                                           \
					Write(Level, category, fmt.location.file_name(), fmt.location.line(),                   \
						std::format(fmt.fmt, std::forward<Args>(args)...));                                 \
				}                                                                                           \
			}                                                                                               \
		}                                                                                                   \
		template <class... Args>                                                                            \
		static void Name(LogFormatOf<Args...> fmt, Args&&... args)                                          \
		{                                                                                                   \
			Name<Args...>(LogCategories::General, fmt, std::forward<Args>(args)...);                        \
		}
		NEBULA_LOG_LEVEL_FUNC(Trace, LogLevel::Trace)
		NEBULA_LOG_LEVEL_FUNC(Debug, LogLevel::Debug)
		NEBULA_LOG_LEVEL_FUNC(Info, LogLevel::Info)
		NEBULA_LOG_LEVEL_FUNC(Warning, LogLevel::Warning)
		NEBULA_LOG_LEVEL_FUNC(Error, LogLevel::Error)
#undef NEBULA_LOG_LEVEL_FUNC

		// 続けられないときのログ。書き終えてから、デバッガがあれば止めて、プログラムを終了する
		template <class... Args>
		[[noreturn]] static void Fatal(LogCategory category, LogFormatOf<Args...> fmt, Args&&... args)
		{
			Write(LogLevel::Fatal, category, fmt.location.file_name(), fmt.location.line(),
				std::format(fmt.fmt, std::forward<Args>(args)...));
			detail::DebugBreakAndAbort();
		}

		// エディタのコンソール用の履歴（直近 2000 件）。func を呼んでいる間は、履歴への追加を止める
		static void ForEach(const std::function<void(const LogRecord&)>& func);
		static void Clear();
		// 履歴が変わるたびに増える番号（前回と同じなら、表示を作り直さなくてよい）
		static uint64_t GetVersion();
	};
}
