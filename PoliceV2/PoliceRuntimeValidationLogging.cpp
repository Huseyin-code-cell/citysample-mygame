#include "MyGame/PoliceV2/PoliceRuntimeValidationLogging.h"

#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
TAutoConsoleVariable<int32> CVarPoliceSystemRuntimeValidationLogs(
	TEXT("PoliceSystem.RuntimeValidationLogs"),
	0,
	TEXT("Enables Shipping-safe police/crime runtime validation file logs under Saved/AI. Intended for short repro passes only."),
	ECVF_Default);
}

namespace PoliceRuntimeValidationLogging
{
bool IsEnabled()
{
	return CVarPoliceSystemRuntimeValidationLogs.GetValueOnAnyThread() != 0;
}

void AppendLogLine(const TCHAR* RelativePath, const FString& Line)
{
	if (!IsEnabled())
	{
		return;
	}

	AppendLogLineUnchecked(RelativePath, Line);
}

void AppendLogLineUnchecked(const TCHAR* RelativePath, const FString& Line)
{
	const FString LogFilePath = FPaths::ProjectSavedDir() / TEXT("AI") / RelativePath;
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(LogFilePath), true);
	FFileHelper::SaveStringToFile(
		Line + LINE_TERMINATOR,
		*LogFilePath,
		FFileHelper::EEncodingOptions::AutoDetect,
		&IFileManager::Get(),
		FILEWRITE_Append);
}
}
