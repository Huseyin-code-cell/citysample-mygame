#pragma once

#include "CitySample.h"
#include "Containers/Map.h"
#include "CoreMinimal.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace VehicleInteractionDebug
{
	enum class EVehicleInteractionLogLevel : uint8
	{
		Info,
		Warning,
		Error
	};

	inline bool IsVerboseLoggingEnabled()
	{
		return false;
	}

	inline const TCHAR* ToLogLevelString(const EVehicleInteractionLogLevel Level)
	{
		switch (Level)
		{
		case EVehicleInteractionLogLevel::Warning:
			return TEXT("WARN");
		case EVehicleInteractionLogLevel::Error:
			return TEXT("ERROR");
		default:
			return TEXT("INFO");
		}
	}

	inline FString GetObjectName(const UObject* Object)
	{
		return IsValid(Object) ? Object->GetName() : TEXT("None");
	}

	inline FString GetClassName(const UObject* Object)
	{
		return IsValid(Object) && Object->GetClass() ? Object->GetClass()->GetName() : TEXT("None");
	}

	inline FString GetVectorString(const FVector& Vector)
	{
		return Vector.ToCompactString();
	}

	inline FString GetRotatorString(const FRotator& Rotator)
	{
		return Rotator.ToCompactString();
	}

	inline FString GetTransformString(const FTransform& Transform)
	{
		return FString::Printf(
			TEXT("loc=%s rot=%s scale=%s"),
			*GetVectorString(Transform.GetLocation()),
			*GetRotatorString(Transform.GetRotation().Rotator()),
			*GetVectorString(Transform.GetScale3D()));
	}

	inline void WriteWithLevel(const UObject* WorldContext, const EVehicleInteractionLogLevel Level, const FString& Message)
	{
		(void)WorldContext;
		switch (Level)
		{
		case EVehicleInteractionLogLevel::Warning:
			UE_LOG(LogCitySample, Warning, TEXT("VehicleInteraction[%s] %s"), ToLogLevelString(Level), *Message);
			break;
		case EVehicleInteractionLogLevel::Error:
			UE_LOG(LogCitySample, Error, TEXT("VehicleInteraction[%s] %s"), ToLogLevelString(Level), *Message);
			break;
		default:
			UE_LOG(LogCitySample, Log, TEXT("VehicleInteraction[%s] %s"), ToLogLevelString(Level), *Message);
			break;
		}
	}

	inline void Write(const UObject* WorldContext, const FString& Message)
	{
		WriteWithLevel(WorldContext, EVehicleInteractionLogLevel::Info, Message);
	}

	inline void WriteWarning(const UObject* WorldContext, const FString& Message)
	{
		WriteWithLevel(WorldContext, EVehicleInteractionLogLevel::Warning, Message);
	}

	inline void WriteError(const UObject* WorldContext, const FString& Message)
	{
		WriteWithLevel(WorldContext, EVehicleInteractionLogLevel::Error, Message);
	}

	inline void WriteThrottled(const UObject* WorldContext, const FString& Key, const float IntervalSeconds, const FString& Message)
	{
		static TMap<FString, double> LastWriteTimes;

		const double CurrentTimeSeconds = FPlatformTime::Seconds();
		const double* const LastWriteTime = LastWriteTimes.Find(Key);
		if (LastWriteTime && CurrentTimeSeconds - *LastWriteTime < static_cast<double>(FMath::Max(0.0f, IntervalSeconds)))
		{
			return;
		}

		LastWriteTimes.Add(Key, CurrentTimeSeconds);
		Write(WorldContext, Message);
	}
}
