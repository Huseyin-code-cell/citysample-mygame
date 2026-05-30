#pragma once

#include "CoreMinimal.h"
#include "MassEntityTraitBase.h"
#include "MassEntityTypes.h"
#include "MyGame/Npc/Mass/NPCMassBehaviorTypes.h"
#include "CrowdReactionTrait.generated.h"

UENUM(BlueprintType)
enum class ECrowdReactionState : uint8
{
	Idle UMETA(DisplayName = "Idle"),
	Alert UMETA(DisplayName = "Alert"),
	Flee UMETA(DisplayName = "Flee"),
	Surrender UMETA(DisplayName = "Surrender")
};

UENUM(BlueprintType)
enum class ECrowdReactionProfile : uint8
{
	Coward     UMETA(DisplayName = "Coward"),
	Compliant  UMETA(DisplayName = "Compliant"),
	Brave      UMETA(DisplayName = "Brave"),
	Hostile    UMETA(DisplayName = "Hostile")
};

UENUM(BlueprintType)
enum class ECrowdEventType : uint8
{
	WeaponDrawn UMETA(DisplayName = "Weapon Drawn"),
	GunShot     UMETA(DisplayName = "Gun Shot")
};

UENUM(BlueprintType)
enum class ECrowdResolvedReaction : uint8
{
	None        UMETA(DisplayName = "None"),
	Alert       UMETA(DisplayName = "Alert"),
	BackAway    UMETA(DisplayName = "Back Away"),
	Surrender   UMETA(DisplayName = "Surrender"),
	Flee        UMETA(DisplayName = "Flee"),
	CombatReady UMETA(DisplayName = "Combat Ready")
};

USTRUCT()
struct CITYSAMPLE_API FCrowdReactionFragment : public FMassFragment
{
	GENERATED_BODY()

	UPROPERTY()
	bool bShouldAlert = false;

	UPROPERTY()
	bool bShouldFlee = false;

	UPROPERTY()
	bool bShouldSurrender = false;

	UPROPERTY()
	FVector ThreatLocation = FVector::ZeroVector;

	UPROPERTY()
	FVector FleeTargetLocation = FVector::ZeroVector;

	UPROPERTY()
	bool bHasFleeTarget = false;

	UPROPERTY()
	bool bRuntimeFleeRequested = false;

	UPROPERTY()
	float RuntimeFleeEndTime = 0.0f;

	UPROPERTY()
	float RuntimeFleeLastRequestTime = -1000.0f;

	UPROPERTY()
	float RuntimeFleeLastProgressTime = -1000.0f;

	UPROPERTY()
	FVector RuntimeFleeThreatLocation = FVector::ZeroVector;

	UPROPERTY()
	FVector RuntimeFleeTargetLocation = FVector::ZeroVector;

	UPROPERTY()
	FVector RuntimeFleeLastProgressLocation = FVector::ZeroVector;

	UPROPERTY()
	bool bHasRuntimeFleeTarget = false;

	UPROPERTY()
	ECrowdReactionState ReactionState = ECrowdReactionState::Idle;

	UPROPERTY(EditAnywhere)
	ECrowdReactionProfile ReactionProfile = ECrowdReactionProfile::Compliant;

	UPROPERTY()
	ECrowdResolvedReaction DesiredReaction = ECrowdResolvedReaction::None;

	UPROPERTY()
	bool bProfileInitialized = false;
	
	UPROPERTY()
    bool bWantsRandomProfile = false;

	UPROPERTY()
	ECrowdReactionProfile ConfigDefaultProfile = ECrowdReactionProfile::Coward;



	UPROPERTY()
	float AlertEndTime = 0.0f;

	UPROPERTY(EditAnywhere)
	float AlertDuration = 2.0f;

	UPROPERTY()
	float FleeEndTime = 0.0f;

	UPROPERTY(EditAnywhere)
	float FleeDuration = 4.0f;

	UPROPERTY()
	float SurrenderEndTime = 0.0f;

	UPROPERTY(EditAnywhere)
	float SurrenderDuration = 3.0f;
};
UCLASS(meta = (DisplayName = "Crowd Reaction Trait"))
class CITYSAMPLE_API UCrowdReactionTrait : public UMassEntityTraitBase
{
	GENERATED_BODY()

public:
	UCrowdReactionTrait();

	UPROPERTY(EditAnywhere, Category = "Reaction")
	bool bUseRandomProfile = true;

	UPROPERTY(EditAnywhere, Category = "Reaction", meta = (EditCondition = "!bUseRandomProfile"))
	ECrowdReactionProfile DefaultReactionProfile = ECrowdReactionProfile::Compliant;

	UPROPERTY(EditAnywhere, Category = "Reaction", meta = (ClampMin = "0.0"))
	float DefaultAlertDuration = 2.0f;

	UPROPERTY(EditAnywhere, Category = "Reaction", meta = (ClampMin = "0.0"))
	float DefaultFleeDuration = 4.0f;

	UPROPERTY(EditAnywhere, Category = "Core Behavior")
	ENPCMassBehaviorState DefaultCoreState = ENPCMassBehaviorState::Idle;

	UPROPERTY(EditAnywhere, Category = "Core Behavior", meta = (ClampMin = "0.0"))
	float DefaultInitialFear = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Core Behavior", meta = (ClampMin = "0.0"))
	float MinimumFear = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Core Behavior", meta = (ClampMin = "0.0"))
	float MaximumFear = 100.0f;

	UPROPERTY(EditAnywhere, Category = "Core Behavior", meta = (ClampMin = "0.0"))
	float FearRecoveryPerSecond = 15.0f;

	UPROPERTY(EditAnywhere, Category = "Core Behavior", meta = (ClampMin = "0.0"))
	float ThreatMemorySeconds = 8.0f;

	UPROPERTY(EditAnywhere, Category = "Core Behavior", meta = (ClampMin = "0.0"))
	float DecisionCooldownSeconds = 0.2f;

	UPROPERTY(EditAnywhere, Category = "Core Behavior", meta = (ClampMin = "0.0"))
	float StateLockMinSeconds = 0.25f;

	UPROPERTY(EditAnywhere, Category = "Core Behavior", meta = (ClampMin = "0.0"))
	float WeaponDrawnFearImpulse = 25.0f;

	UPROPERTY(EditAnywhere, Category = "Core Behavior", meta = (ClampMin = "0.0"))
	float GunshotFearImpulse = 60.0f;

	UPROPERTY(EditAnywhere, Category = "Core Behavior", meta = (ClampMin = "0.0"))
	float DamageTakenFearImpulse = 100.0f;

	UPROPERTY(EditAnywhere, Category = "Core Behavior", meta = (ClampMin = "0.0"))
	float WeaponDrawnThreatMemorySeconds = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Core Behavior", meta = (ClampMin = "0.0"))
	float GunshotThreatMemorySeconds = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Core Behavior", meta = (ClampMin = "0.0"))
	float DamageTakenThreatMemorySeconds = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Core Behavior")
	ENPCMassThreatResponseMode WeaponDrawnResponse = ENPCMassThreatResponseMode::AlertThenFlee;

	UPROPERTY(EditAnywhere, Category = "Core Behavior")
	ENPCMassThreatResponseMode GunshotResponse = ENPCMassThreatResponseMode::DirectFlee;

	UPROPERTY(EditAnywhere, Category = "Core Behavior")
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

protected:
	virtual void BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const override;
};
