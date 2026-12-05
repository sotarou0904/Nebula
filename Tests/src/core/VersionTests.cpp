#include "TestFramework.h"
#include "core/Version.h"

using namespace nebula;

NEBULA_TEST(Version, StringStartsWithNameAndNumber)
{
	const std::string expected = std::format("Nebula {}.{}.{} (", kVersionMajor, kVersionMinor, kVersionPatch);
	NEBULA_CHECK(GetVersionString().starts_with(expected));
}
