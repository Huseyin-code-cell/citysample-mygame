#include "MyGame/AI/Debug/NPCDebugTraceSubsystem.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Engine/World.h"

namespace
{
FString WorldTypeToString(const UWorld* World)
{
	if (!World)
	{
		return TEXT("Unknown");
	}

	switch (World->WorldType)
	{
	case EWorldType::PIE:
		return TEXT("PIE");
	case EWorldType::Game:
		return TEXT("Game");
	case EWorldType::GamePreview:
		return TEXT("GamePreview");
	default:
		return TEXT("Editor");
	}
}
}

bool UNPCDebugTraceSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	(void)Outer;
	return false;
}

void UNPCDebugTraceSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	bTraceEnabled = false;
	TraceFilePath.Reset();
}

void UNPCDebugTraceSubsystem::Deinitialize()
{
	Super::Deinitialize();
}

void UNPCDebugTraceSubsystem::RecordNPCEvent(const AActor* Actor, const TCHAR* Category, const FString& Message)
{
	(void)Actor;
	(void)Category;
	(void)Message;
}

void UNPCDebugTraceSubsystem::AppendTraceLine(const FString& Line) const
{
	(void)Line;
}

bool UNPCDebugTraceSubsystem::ShouldEnableTracing() const
{
	return false;
}

FString UNPCDebugTraceSubsystem::BuildTraceFilePath() const
{
	return FPaths::ConvertRelativePathToFull(
		FPaths::Combine(
			FPaths::ProjectSavedDir(),
			TEXT("AI"),
			TEXT("NPCDebugTrace"),
			FString::Printf(TEXT("npc_trace_%s.log"), *WorldTypeToString(GetWorld()))));
}

FString UNPCDebugTraceSubsystem::BuildActorLabel(const AActor* Actor) const
{
	if (!Actor)
	{
		return TEXT("None");
	}

	return FString::Printf(TEXT("%s | %s"), *Actor->GetName(), *Actor->GetPathName());
}
