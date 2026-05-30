#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "NPCDebugTraceSubsystem.generated.h"

class AActor;
class FSubsystemCollectionBase;

UCLASS()
class CITYSAMPLE_API UNPCDebugTraceSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	void RecordNPCEvent(const AActor* Actor, const TCHAR* Category, const FString& Message);

	FString GetTraceFilePath() const { return TraceFilePath; }

private:
	void AppendTraceLine(const FString& Line) const;
	bool ShouldEnableTracing() const;
	FString BuildTraceFilePath() const;
	FString BuildActorLabel(const AActor* Actor) const;

private:
	FString TraceFilePath;
	bool bTraceEnabled = false;
};
