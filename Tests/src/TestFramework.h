#pragma once
#include <cmath>
#include <format>
#include <string>
#include <vector>

// 小さな自前のテストの仕組み（外部のライブラリを増やさないため、必要な分だけ用意する）
//
//   NEBULA_TEST(Suite, Name)
//   {
//       NEBULA_CHECK_EQ(GetExtension("a/b.PNG"), ".png");
//   }
//
//   NEBULA_CHECK   … 失敗しても、そのテストを続ける
//   NEBULA_REQUIRE … 失敗したら、そのテストをやめる（後の確認が意味を持たないときに使う）
namespace nebula::test
{
	struct TestCase
	{
		const char* suite;
		const char* name;
		void (*func)();
	};

	// 登録されたすべてのテスト。関数の中の static にして、main より前の登録でも作られている順番にする
	inline std::vector<TestCase>& Registry()
	{
		static std::vector<TestCase> tests;
		return tests;
	}

	// NEBULA_TEST が static 変数として作り、コンストラクタで登録する
	struct Registrar
	{
		Registrar(const char* suite, const char* name, void (*func)()) { Registry().push_back({ suite, name, func }); }
	};

	// 実行中のテスト 1 つ分の結果
	struct Context
	{
		int checks = 0;
		std::vector<std::string> failures;
	};

	inline Context*& Current()
	{
		static Context* context = nullptr;
		return context;
	}

	inline bool Report(bool ok, const char* expr, const char* file, int line, const std::string& detail = {})
	{
		Context* context = Current();
		++context->checks;
		if (!ok)
		{
			std::string message = std::format("{}({}): {}", file, line, expr);
			if (!detail.empty()) { message += "  [" + detail + "]"; }
			context->failures.push_back(std::move(message));
		}
		return ok;
	}

	// NEBULA_REQUIRE が失敗したときに投げ、テスト関数を抜ける
	struct RequireFailed {};

	inline bool Near(float a, float b, float eps) { return std::fabs(a - b) <= eps; }

	// 関数にしているのは、引数の式を 1 回だけ評価するため（副作用のある式を渡してもよい）
	template <class A, class B>
	bool CheckEq(const A& a, const B& b, const char* expr, const char* file, int line)
	{
		const bool ok = a == b;
		return Report(ok, expr, file, line, ok ? std::string() : std::format("{} vs {}", a, b));
	}

	inline bool CheckNear(float a, float b, float eps, const char* expr, const char* file, int line)
	{
		const bool ok = Near(a, b, eps);
		return Report(ok, expr, file, line, ok ? std::string() : std::format("{} vs {}", a, b));
	}
}

// Suite と Name をつないで、テストごとに別の関数名・変数名を作る
#define NEBULA_TEST_CONCAT_(a, b) a##b
#define NEBULA_TEST_CONCAT(a, b) NEBULA_TEST_CONCAT_(a, b)

#define NEBULA_TEST(Suite, Name)                                                                   \
	static void NEBULA_TEST_CONCAT(Test_##Suite##_, Name)();                                       \
	static const ::nebula::test::Registrar NEBULA_TEST_CONCAT(sRegistrar_##Suite##_, Name)(        \
		#Suite, #Name, &NEBULA_TEST_CONCAT(Test_##Suite##_, Name));                                \
	static void NEBULA_TEST_CONCAT(Test_##Suite##_, Name)()

#define NEBULA_CHECK(expr) ::nebula::test::Report(static_cast<bool>(expr), #expr, __FILE__, __LINE__)
#define NEBULA_CHECK_EQ(a, b) ::nebula::test::CheckEq((a), (b), #a " == " #b, __FILE__, __LINE__)
#define NEBULA_CHECK_NEAR(a, b, eps) ::nebula::test::CheckNear((a), (b), (eps), #a " ~= " #b, __FILE__, __LINE__)
#define NEBULA_REQUIRE(expr) do { if (!NEBULA_CHECK(expr)) { throw ::nebula::test::RequireFailed{}; } } while (false)
