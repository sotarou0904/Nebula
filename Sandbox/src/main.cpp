#include "core/Version.h"
#include "core/log/Logger.h"

// ウィンドウとメインループは Platform / Runtime を移植するときに入れる
int main()
{
	nebula::Logger::Initialize();
	nebula::Logger::Info("Started {}", nebula::GetVersionString());
	return 0;
}
