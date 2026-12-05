#include "core/Version.h"
#include <cstdio>

// いまはエンジンとリンクできることを確かめるだけ。
// ウィンドウとメインループは Platform / Runtime を移植するときに入れる
int main()
{
	const std::string_view version = nebula::GetVersionString();
	std::printf("%.*s\n", static_cast<int>(version.size()), version.data());
	return 0;
}
