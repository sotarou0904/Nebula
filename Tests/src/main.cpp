#include "TestFramework.h"
#include <Windows.h>
#include <cstdio>
#include <exception>
#include <string>

// テストの実行ファイル
//   Tests.exe          すべて実行する
//   Tests.exe String   名前（Suite.Name）に "String" を含むものだけ実行する
// 失敗した数を終了コードで返す（0 なら成功）
int main(int argc, char** argv)
{
	// 失敗の表示に含まれる日本語のパスが化けないように
	SetConsoleOutputCP(CP_UTF8);

	const std::string filter = argc > 1 ? argv[1] : "";
	int passed = 0;
	int failed = 0;
	int checks = 0;
	for (const auto& test : nebula::test::Registry())
	{
		const std::string fullName = std::string(test.suite) + "." + test.name;
		if (!filter.empty() && fullName.find(filter) == std::string::npos) { continue; }

		nebula::test::Context context;
		nebula::test::Current() = &context;
		try
		{
			test.func();
		}
		catch (const nebula::test::RequireFailed&)
		{
			// 失敗は Report で記録済み
		}
		catch (const std::exception& e)
		{
			context.failures.push_back(std::string("exception: ") + e.what());
		}
		nebula::test::Current() = nullptr;
		checks += context.checks;

		if (context.failures.empty())
		{
			++passed;
			std::printf("  ok    %s\n", fullName.c_str());
		}
		else
		{
			++failed;
			std::printf("  FAIL  %s\n", fullName.c_str());
			for (const auto& failure : context.failures) { std::printf("        %s\n", failure.c_str()); }
		}
	}
	std::printf("\n%d passed, %d failed (%d checks)\n", passed, failed, checks);
	return failed;
}
