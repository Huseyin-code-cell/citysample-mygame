#pragma once

#include "CoreMinimal.h"

namespace PoliceRuntimeValidationLogging
{
bool IsEnabled();
void AppendLogLine(const TCHAR* RelativePath, const FString& Line);
void AppendLogLineUnchecked(const TCHAR* RelativePath, const FString& Line);
}
