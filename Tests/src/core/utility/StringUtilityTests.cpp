#include "TestFramework.h"
#include "core/utility/StringUtility.h"

using namespace nebula;

NEBULA_TEST(StringUtility, Utf8WideRoundTrip)
{
	const std::string s = "アセット/テクスチャ.png";
	NEBULA_CHECK(ToWide(s) == L"アセット/テクスチャ.png");
	NEBULA_CHECK_EQ(ToUtf8(ToWide(s)), s);
	NEBULA_CHECK(ToWide("").empty());
	NEBULA_CHECK(ToUtf8(L"").empty());
}

NEBULA_TEST(StringUtility, ToLowerOnlyAscii)
{
	NEBULA_CHECK_EQ(ToLower("AbC.PNG"), "abc.png");
	NEBULA_CHECK_EQ(ToLower("テクスチャ.PNG"), "テクスチャ.png");
}

NEBULA_TEST(StringUtility, EndsWith)
{
	NEBULA_CHECK(EndsWith("image.png", ".png"));
	NEBULA_CHECK(EndsWith("image.png", ""));
	NEBULA_CHECK(!EndsWith("image.png", ".jpg"));
	NEBULA_CHECK(!EndsWith("png", "image.png")); // suffix のほうが長い
}

NEBULA_TEST(StringUtility, ContainsNoCase)
{
	NEBULA_CHECK(ContainsNoCase("PlayerController", "controller"));
	NEBULA_CHECK(ContainsNoCase("abc", ""));
	NEBULA_CHECK(!ContainsNoCase("abc", "abd"));
}

NEBULA_TEST(StringUtility, Split)
{
	const std::vector<std::string> parts = Split("a,b,,c", ',');
	NEBULA_REQUIRE(parts.size() == 4);
	NEBULA_CHECK_EQ(parts[0], "a");
	NEBULA_CHECK_EQ(parts[1], "b");
	NEBULA_CHECK_EQ(parts[2], "");
	NEBULA_CHECK_EQ(parts[3], "c");

	const std::vector<std::string> empty = Split("", ',');
	NEBULA_REQUIRE(empty.size() == 1);
	NEBULA_CHECK_EQ(empty[0], "");

	NEBULA_CHECK_EQ(Split("a,", ',').size(), 2u);
}
