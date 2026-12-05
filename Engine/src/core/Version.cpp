#include "NebulaPch.h"
#include "core/Version.h"

namespace nebula
{
	std::string_view GetVersionString()
	{
#if NEBULA_DEBUG
		constexpr std::string_view kBuild = "Debug";
#elif NEBULA_EDITOR
		constexpr std::string_view kBuild = "Release";
#else
		constexpr std::string_view kBuild = "Game";
#endif
		static const std::string version = std::format("Nebula {}.{}.{} ({})", kVersionMajor, kVersionMinor, kVersionPatch, kBuild);
		return version;
	}
}
