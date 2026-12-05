#include "TestFramework.h"
#include "core/utility/PathUtility.h"

using namespace nebula;

NEBULA_TEST(PathUtility, NormalizePath)
{
	NEBULA_CHECK_EQ(NormalizePath("a\\b/c.png"), "a/b/c.png");
	NEBULA_CHECK_EQ(NormalizePath("a/./B/../c"), "a/./B/../c"); // まとめない・大文字もそのまま
}

NEBULA_TEST(PathUtility, GetFileName)
{
	NEBULA_CHECK_EQ(GetFileName("a/b/c.png"), "c.png");
	NEBULA_CHECK_EQ(GetFileName("a\\b\\c.png"), "c.png");
	NEBULA_CHECK_EQ(GetFileName("c.png"), "c.png");
	NEBULA_CHECK_EQ(GetFileName("a/b/"), "");
}

NEBULA_TEST(PathUtility, GetStem)
{
	NEBULA_CHECK_EQ(GetStem("a/b/c.png"), "c");
	NEBULA_CHECK_EQ(GetStem("a/b/c.tar.gz"), "c.tar");
	NEBULA_CHECK_EQ(GetStem("a.b/c"), "c"); // フォルダ名の '.' は拡張子ではない
}

NEBULA_TEST(PathUtility, GetExtension)
{
	NEBULA_CHECK_EQ(GetExtension("a/b/c.PNG"), ".png");
	NEBULA_CHECK_EQ(GetExtension("a/b/c.tar.gz"), ".gz");
	NEBULA_CHECK_EQ(GetExtension("a.b/c"), "");
	NEBULA_CHECK_EQ(GetExtension(".gitignore"), ".gitignore");
}

NEBULA_TEST(PathUtility, GetDirectory)
{
	NEBULA_CHECK_EQ(GetDirectory("a/b/c.png"), "a/b/");
	NEBULA_CHECK_EQ(GetDirectory("a\\b\\c.png"), "a/b/");
	NEBULA_CHECK_EQ(GetDirectory("c.png"), "");
}
