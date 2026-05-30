#pragma once

#include "CoreMinimal.h"
#include "MassEntityTypes.h"
#include "MassMovementTypes.h"
#include "MyGame/AI/Brain/NPCBrainTypes.h"
#include "NPCMassBehaviorTypes.generated.h"

class AActor;

UENUM(BlueprintType)
enum class ENPCMassBehaviorState : uint8
{
	None         UMETA(DisplayName = "None"),
	Idle         UMETA(DisplayName = "Idle"),
	Alert        UMETA(DisplayName = "Alert"),
	Flee         UMETA(DisplayName = "Flee"),
	Surrender    UMETA(DisplayName = "Surrender"),
	Investigate  UMETA(DisplayName = "Investigate"),
	Dead         UMETA(DisplayName = "Dead")
};

UENUM(BlueprintType)
enum class ENPCMassBehaviorIntent : uint8
{
	None         UMETA(DisplayName = "None"),
	Route        UMETA(DisplayName = "Route"),
	Hold         UMETA(DisplayName = "Hold"),
	Flee         UMETA(DisplayName = "Flee"),
	Investigate  UMETA(DisplayName = "Investigate"),
	Surrender    UMETA(DisplayName = "Surrender")
};

UENUM(BlueprintType)
enum class ENPCMassDecisionReason : uint8
{
	None           UMETA(DisplayName = "None"),
	Spawn          UMETA(DisplayName = "Spawn"),
	ManualReset    UMETA(DisplayName = "Manual Reset"),
	WeaponDrawn    UMETA(DisplayName = "Weapon Drawn"),
	Gunshot        UMETA(DisplayName = "Gunshot"),
	DamageTaken    UMETA(DisplayName = "Damage Taken"),
	CrimeWitnessed UMETA(DisplayName = "Crime Witnessed"),
	PoliceCommand  UMETA(DisplayName = "Police Command"),
	StateTree      UMETA(DisplayName = "StateTree")
};

UENUM(BlueprintType)
enum class ENPCMassThreatResponseMode : uint8
{
	Ignore          UMETA(DisplayName = "Ignore"),
	AlertThenFlee   UMETA(DisplayName = "Alert Then Flee"),
	DirectFlee      UMETA(DisplayName = "Direct Flee")
};

USTRUCT(BlueprintType)
struct CITYSAMPLE_API FNPCMassStateFragment : public FMassFragment
{
	GENERATED_BODY()

	UPROPERTY()
	ENPCMassBehaviorState CurrentState = ENPCMassBehaviorState::Idle;

	UPROPERTY()
	ENPCMassBehaviorState PreviousState = ENPCMassBehaviorState::None;

	UPROPERTY()
	ENPCMassDecisionReason LastReason = ENPCMassDecisionReason::Spawn;

	UPROPERTY()
	float StateEnteredTime = 0.0f;

	UPROPERTY()
	float LastTransitionTime = 0.0f;

	UPROPERTY()
	bool bTransitionLocked = false;

	UPROPERTY()
	float TransitionLockEndTime = 0.0f;
};

USTRUCT(BlueprintType)
struct CITYSAMPLE_API FNPCMassIntentFragment : public FMassFragment
{
	GENERATED_BODY()

	UPROPERTY()
	ENPCMassBehaviorIntent CurrentIntent = ENPCMassBehaviorIntent::None;

	UPROPERTY()
	ENPCMassBehaviorIntent PreviousIntent = ENPCMassBehaviorIntent::None;

	UPROPERTY()
	FVector MoveTarget = FVector::ZeroVector;

	UPROPERTY()
	bool bHasMoveTarget = false;

	UPROPERTY()
	float LastIntentChangeTime = 0.0f;

	UPROPERTY()
	float IntentCooldownEndTime = 0.0f;

	UPROPERTY()
	FVector PostFleeAvoidLocation = FVector::ZeroVector;

	UPROPERTY()
	float PostFleeAvoidUntilTime = 0.0f;

	UPROPERTY()
	bool bHasPostFleeAvoidLocation = false;
};

USTRUCT(BlueprintType)
struct CITYSAMPLE_API FNPCMassThreatFragment : public FMassFragment
{
	GENERATED_BODY()

	UPROPERTY()
	ENPCThreatStimulusType ActiveStimulus = ENPCThreatStimulusType::None;

	UPROPERTY()
	TWeakObjectPtr<AActor> SourceActor;

	UPROPERTY()
	FVector LastKnownThreatLocation = FVector::ZeroVector;

	UPROPERTY()
	float StimulusStrength = 0.0f;

	UPROPERTY()
	float CurrentFear = 0.0f;

	UPROPERTY()
	float PendingFear = 0.0f;

	UPROPERTY()
	float LastStimulusTime = -1.0f;

	UPROPERTY()
	float LastFearUpdateTime = 0.0f;

	UPROPERTY()
	bool bThreatActive = false;

	UPROPERTY()
	uint32 AlertHandledDecisionSerial = 0;
};

USTRUCT(BlueprintType)
struct CITYSAMPLE_API FNPCMassDecisionFragment : public FMassFragment
{
	GENERATED_BODY()

	UPROPERTY()
	float NextDecisionAllowedTime = 0.0f;

	UPROPERTY()
	float LastDecisionTime = 0.0f;

	UPROPERTY()
	uint32 SerialNumber = 0;
};

USTRUCT(BlueprintType)
struct CITYSAMPLE_API FNPCMassBehaviorParameters : public FMassConstSharedFragment
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Behavior")
	ENPCMassBehaviorState DefaultState = ENPCMassBehaviorState::Idle;

	UPROPERTY(EditAnywhere, Category = "Behavior", meta = (ClampMin = "0.0"))
	float InitialFear = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Behavior", meta = (ClampMin = "0.0"))
	float MinimumFear = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Behavior", meta = (ClampMin = "0.0"))
	float MaximumFear = 100.0f;

	UPROPERTY(EditAnywhere, Category = "Behavior", meta = (ClampMin = "0.0"))
	float FearRecoveryPerSecond = 15.0f;

	UPROPERTY(EditAnywhere, Category = "Behavior", meta = (ClampMin = "0.0"))
	float ThreatMemorySeconds = 8.0f;

	UPROPERTY(EditAnywhere, Category = "Behavior", meta = (ClampMin = "0.0"))
	float DecisionCooldownSeconds = 0.2f;

	UPROPERTY(EditAnywhere, Category = "Behavior", meta = (ClampMin = "0.0"))
	float StateLockMinSeconds = 0.25f;

	UPROPERTY(EditAnywhere, Category = "Behavior", meta = (ClampMin = "0.0"))
	float WeaponDrawnFearImpulse = 25.0f;

	UPROPERTY(EditAnywhere, Category = "Behavior", meta = (ClampMin = "0.0"))
	float GunshotFearImpulse = 60.0f;

	UPROPERTY(EditAnywhere, Category = "Behavior", meta = (ClampMin = "0.0"))
	float DamageTakenFearImpulse = 100.0f;

	UPROPERTY(EditAnywhere, Category = "Behavior", meta = (ClampMin = "0.0"))
	float WeaponDrawnThreatMemorySeconds = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Behavior", meta = (ClampMin = "0.0"))
	float GunshotThreatMemorySeconds = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Behavior", meta = (ClampMin = "0.0"))
	float DamageTakenThreatMemorySeconds = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Behavior")
	ENPCMassThreatResponseMode WeaponDrawnResponse = ENPCMassThreatResponseMode::AlertThenFlee;

	UPROPERTY(EditAnywhere, Category = "Behavior")
	ENPCMassThreatResponseMode GunshotResponse = ENPCMassThreatResponseMode::DirectFlee;

	UPROPERTY(EditAnywhere, Category = "Behavior")
	ENPCMassThreatResponseMode DamageTakenResponse = ENPCMassThreatResponseMode::DirectFlee;

	UPROPERTY(EditAnywhere, Category = "Movement", meta = (ClampMin = "50.0", Units = "cm"))
	float AmbientMoveDistance = 500.0f;

	UPROPERTY(EditAnywhere, Category = "Movement")
	FMassMovementStyleRef AmbientMovementStyle;

	UPROPERTY(EditAnywhere, Category = "Movement", meta = (ClampMin = "100.0", Units = "cm"))
	float FleeDistance = 1200.0f;

	UPROPERTY(EditAnywhere, Category = "Movement")
	FMassMovementStyleRef FleeMovementStyle;

	UPROPERTY(EditAnywhere, Category = "Movement", meta = (ClampMin = "0.0", Units = "s"))
	float PostFleeAvoidanceSeconds = 20.0f;
};

namespace NPCMassBehavior
{
	FORCEINLINE ENPCMassThreatResponseMode GetThreatResponseForStimulus(
		const FNPCMassBehaviorParameters& BehaviorParameters,
		const ENPCThreatStimulusType StimulusType)
	{
		switch (StimulusType)
		{
		case ENPCThreatStimulusType::WeaponDrawn:
			return BehaviorParameters.WeaponDrawnResponse;

		case ENPCThreatStimulusType::Gunshot:
			return BehaviorParameters.GunshotResponse;

		case ENPCThreatStimulusType::DamageTaken:
			return BehaviorParameters.DamageTakenResponse;

		case ENPCThreatStimulusType::DirectThreat:
			return ENPCMassThreatResponseMode::DirectFlee;

		default:
			return ENPCMassThreatResponseMode::Ignore;
		}
	}

	FORCEINLINE float GetThreatMemorySecondsForStimulus(
		const FNPCMassBehaviorParameters& BehaviorParameters,
		const ENPCThreatStimulusType StimulusType)
	{
		switch (StimulusType)
		{
		case ENPCThreatStimulusType::WeaponDrawn:
			return BehaviorParameters.WeaponDrawnThreatMemorySeconds > 0.0f
				? BehaviorParameters.WeaponDrawnThreatMemorySeconds
				: BehaviorParameters.ThreatMemorySeconds;

		case ENPCThreatStimulusType::Gunshot:
			return BehaviorParameters.GunshotThreatMemorySeconds > 0.0f
				? BehaviorParameters.GunshotThreatMemorySeconds
				: BehaviorParameters.ThreatMemorySeconds;

		case ENPCThreatStimulusType::DamageTaken:
			return BehaviorParameters.DamageTakenThreatMemorySeconds > 0.0f
				? BehaviorParameters.DamageTakenThreatMemorySeconds
				: BehaviorParameters.ThreatMemorySeconds;

		case ENPCThreatStimulusType::DirectThreat:
			return BehaviorParameters.DamageTakenThreatMemorySeconds > 0.0f
				? BehaviorParameters.DamageTakenThreatMemorySeconds
				: BehaviorParameters.ThreatMemorySeconds;

		default:
			return BehaviorParameters.ThreatMemorySeconds;
		}
	}

	FORCEINLINE bool WantsAlert(
		const FNPCMassBehaviorParameters& BehaviorParameters,
		const ENPCThreatStimulusType StimulusType)
	{
		return GetThreatResponseForStimulus(BehaviorParameters, StimulusType) == ENPCMassThreatResponseMode::AlertThenFlee;
	}

	FORCEINLINE bool WantsImmediateFlee(
		const FNPCMassBehaviorParameters& BehaviorParameters,
		const ENPCThreatStimulusType StimulusType)
	{
		return GetThreatResponseForStimulus(BehaviorParameters, StimulusType) == ENPCMassThreatResponseMode::DirectFlee;
	}

	FORCEINLINE bool WantsAnyFlee(
		const FNPCMassBehaviorParameters& BehaviorParameters,
		const ENPCThreatStimulusType StimulusType)
	{
		const ENPCMassThreatResponseMode ResponseMode = GetThreatResponseForStimulus(BehaviorParameters, StimulusType);
		return ResponseMode == ENPCMassThreatResponseMode::AlertThenFlee ||
			ResponseMode == ENPCMassThreatResponseMode::DirectFlee;
	}
}
