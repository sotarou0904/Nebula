#pragma once
#include <cstdint>
#include <string>

namespace nebula
{
	// ログの重要度（下ほど重い）。設定したレベルより軽いログは出さない
	//   Trace   … 細かすぎて普段は見ない（毎フレームの値など）
	//   Debug   … 開発中に見たい情報
	//   Info    … 普段の動き（起動した、読み込んだ など）
	//   Warning … おかしいが続けられる（ファイルがないので既定値を使う など）
	//   Error   … 失敗した（読み込めなかった など）
	//   Fatal   … 続けられない。出したあとにプログラムを終了する
	enum class LogLevel : uint8_t
	{
		Trace,
		Debug,
		Info,
		Warning,
		Error,
		Fatal,
	};

	// "Info" などの短い名前
	const char* ToString(LogLevel level);

	// これより軽いログは、コンパイル時にコードごと消す（数は LogLevel の並び。2 = Info）。
	// Game 構成では Debug 以下を消し、書式を作る時間もかからないようにする。
	// プロジェクトの設定で定義すれば上書きできる
#ifndef NEBULA_LOG_COMPILE_LEVEL
#if !NEBULA_EDITOR && !NEBULA_DEBUG
#define NEBULA_LOG_COMPILE_LEVEL 2
#else
#define NEBULA_LOG_COMPILE_LEVEL 0
#endif
#endif
	inline constexpr LogLevel kLogCompileLevel = static_cast<LogLevel>(NEBULA_LOG_COMPILE_LEVEL);

	// ログを出した機能の名前（エディタのコンソールでの絞り込みに使う）。
	// enum にしないのは、ゲームの側で LogCategory{ "Enemy" } のように、エンジンを書き換えずに足せるようにするため
	struct LogCategory
	{
		const char* name;
	};

	// エンジンが使うカテゴリ（機能を移植してログを出すようになったときに足す）
	namespace LogCategories
	{
		inline constexpr LogCategory General{ "General" }; // カテゴリを省略したとき
		inline constexpr LogCategory Core{ "Core" };
	}

	// 1 件のログ
	struct LogRecord
	{
		LogLevel level = LogLevel::Info;
		const char* category = "General";
		double time = 0.0;                                          // 起動してからの秒数
		uint16_t hour = 0, minute = 0, second = 0, millisecond = 0; // 出した時刻（PC の時計）
		uint32_t threadId = 0;
		bool mainThread = false;
		// 出したソースの場所。__FILE__ などの文字列リテラルを指すので、コピーしなくてよい
		const char* file = "";
		uint32_t line = 0;
		std::string message;
	};

	// Logger::Initialize に渡す設定
	struct LogSettings
	{
		LogLevel minLevel = LogLevel::Debug; // これより軽いログは出さない（実行中も Logger::SetLevel で変えられる）
		std::string directory = "logs";      // 作業フォルダからの相対パスでもよい（UTF-8）
		std::string fileName = "Nebula.log";
		uint32_t keepHistory = 10;           // directory/history/ に残す前回までのログの数
	};
}
