#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MyGame/PoliceV2/PolicePursuitV2Types.h"
#include "PoliceVehicleAgentComponent.generated.h"

class ACitySampleVehicleBase;
class ACombatNPCCharacter;
class UAudioComponent;
class UAnimMontage;
class UNPCOutfitSetDataAsset;
class UPrimitiveComponent;
class UPointLightComponent;
class USoundBase;

struct FPoliceOfficerPrimitiveCollisionState
{
	TWeakObjectPtr<UPrimitiveComponent> Component;
	ECollisionEnabled::Type CollisionEnabled = ECollisionEnabled::NoCollision;
	bool bGenerateOverlapEvents = false;
};

UCLASS(ClassGroup=(Police), meta=(BlueprintSpawnableComponent))
class CITYSAMPLE_API UPoliceVehicleAgentComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPoliceVehicleAgentComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Police V2")
	void ConfigurePoliceUnit(EPolicePursuitV2UnitRole NewRole, int32 NewWantedLevel, bool bSpawnedByDirector);

	void PrimePursuitRadioChatter(float CurrentTimeSeconds, FName Reason);

	UFUNCTION(BlueprintCallable, Category = "Police V2")
	void SetEmergencyMode(bool bEnabled);

	UFUNCTION(BlueprintCallable, Category = "Police V2")
	void SetPoliceVehicleState(EPolicePursuitV2VehicleState NewState);

	UFUNCTION(BlueprintPure, Category = "Police V2")
	bool IsPoliceVehicle() const { return bIsPoliceVehicle; }

	UFUNCTION(BlueprintPure, Category = "Police V2")
	bool WasSpawnedByPoliceDirector() const { return bWasSpawnedByDirector; }

	UFUNCTION(BlueprintPure, Category = "Police V2")
	EPolicePursuitV2UnitRole GetUnitRole() const { return UnitRole; }

	UFUNCTION(BlueprintPure, Category = "Police V2")
	EPolicePursuitV2VehicleState GetPoliceVehicleState() const { return VehicleState; }

	UFUNCTION(BlueprintPure, Category = "Police V2")
	bool IsEmergencyModeEnabled() const { return bEmergencyModeEnabled; }

	bool EnsureSeatedPoliceOfficer();
	bool RequestPoliceDismount(AActor* CombatTarget, FName Reason);
	void HandleOwnerVehicleExploded(const FVector& ExplosionOrigin, const FVector& ExplosionImpulse);

	UFUNCTION(BlueprintPure, Category = "Police V2|Dismount")
	bool HasDismountedPoliceOfficer() const { return bPoliceDismountCompleted; }

	bool HasAssignedPoliceOfficer() const;
	bool IsAssignedPoliceOfficerDead() const;
	void StopAssignedOfficerDismountVoice(FName Reason);

	void SetSpawnLaneGraphInfo(const FPolicePursuitV2SpawnLaneGraphInfo& LaneGraphInfo);
	void ClearSpawnLaneGraphInfo();

	UFUNCTION(BlueprintPure, Category = "Police V2|Spawn")
	bool HasSpawnLaneGraphInfo() const { return SpawnLaneGraphInfo.IsValid(); }

	UFUNCTION(BlueprintPure, Category = "Police V2|Spawn")
	FPolicePursuitV2SpawnLaneGraphInfo GetSpawnLaneGraphInfo() const { return SpawnLaneGraphInfo; }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police V2")
	bool bIsPoliceVehicle = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police V2")
	bool bAllowPlayerTheftCrime = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police V2|Audio")
	TSoftObjectPtr<USoundBase> SirenSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police V2|Audio|Pursuit Radio")
	bool bEnablePursuitRadioChatter = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police V2|Audio|Pursuit Radio")
	TArray<TSoftObjectPtr<USoundBase>> PursuitRadioChatterSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police V2|Audio|Pursuit Radio", meta = (ClampMin = "0.0", ForceUnits = "s"))
	float PursuitRadioChatterMinDelaySeconds = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police V2|Audio|Pursuit Radio", meta = (ClampMin = "0.0", ForceUnits = "s"))
	float PursuitRadioChatterMaxDelaySeconds = 22.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police V2|Audio|Pursuit Radio", meta = (ClampMin = "0.0", ForceUnits = "s"))
	float PursuitRadioChatterGlobalMinGapSeconds = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police V2|Audio|Pursuit Radio", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float PursuitRadioChatterMaxAudibleDistance = 12000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police V2|Audio|Pursuit Radio", meta = (ClampMin = "0.0"))
	float PursuitRadioChatterVolumeMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police V2|Audio|Pursuit Radio", meta = (ClampMin = "0.01"))
	float PursuitRadioChatterPitchMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police V2|Audio|Dismount Voice")
	bool bEnableDismountCommandVoiceLines = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police V2|Audio|Dismount Voice")
	TArray<TSoftObjectPtr<USoundBase>> DismountCommandVoiceLineSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police V2|Audio|Dismount Voice", meta = (ClampMin = "0.0", ForceUnits = "s"))
	float DismountCommandInitialMinDelaySeconds = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police V2|Audio|Dismount Voice", meta = (ClampMin = "0.0", ForceUnits = "s"))
	float DismountCommandInitialMaxDelaySeconds = 1.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police V2|Audio|Dismount Voice", meta = (ClampMin = "0.0", ForceUnits = "s"))
	float DismountCommandRepeatMinDelaySeconds = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police V2|Audio|Dismount Voice", meta = (ClampMin = "0.0", ForceUnits = "s"))
	float DismountCommandRepeatMaxDelaySeconds = 9.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police V2|Audio|Dismount Voice", meta = (ClampMin = "0.0", ForceUnits = "s"))
	float DismountCommandGlobalMinGapSeconds = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police V2|Audio|Dismount Voice", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float DismountCommandMaxAudibleDistance = 5500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police V2|Audio|Dismount Voice", meta = (ClampMin = "0.0"))
	float DismountCommandVolumeMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police V2|Audio|Dismount Voice", meta = (ClampMin = "0.01"))
	float DismountCommandPitchMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police V2|Dismount")
	TSoftObjectPtr<UNPCOutfitSetDataAsset> PoliceDismountOutfitSetOverride;

private:
	UFUNCTION()
	void HandlePlayerEnterVehicle();

	void SubmitStolenVehicleCrime();
	void EnsureEmergencyLightComponents();
	void UpdateSirenPlaybackAvailability();
	bool StartSirenPlayback();
	USoundBase* ResolveSirenSound() const;
	void UpdateEmergencyLights(float CurrentTimeSeconds);
	void UpdateBuiltInEmergencyComponents(bool bEnabled);
	void UpdateMountedSearchEffects();
	void UpdatePoliceDismount();
	void UpdatePursuitRadioChatter(float CurrentTimeSeconds);
	void ScheduleNextPursuitRadioChatter(float CurrentTimeSeconds, bool bUseImmediateWindow = false);
	USoundBase* ResolveRandomPoliceSound(const TArray<TSoftObjectPtr<USoundBase>>& SoundPool, const USoundBase* AvoidSound = nullptr) const;
	bool IsAudioRelevantAtLocation(const FVector& SourceLocation, float MaxDistance) const;
	ACombatNPCCharacter* SpawnSeatedPoliceOfficer(ACitySampleVehicleBase& Vehicle);
	void PlaySeatedLoopAnimation(ACombatNPCCharacter& Officer);
	void StopSeatedLoopAnimation(ACombatNPCCharacter& Officer, float BlendOutSeconds);
	void CompletePoliceDismount(ACombatNPCCharacter& Officer, AActor* CombatTarget, FName Reason);
	void CompletePoliceDismountWithoutAnimation(ACitySampleVehicleBase& Vehicle, FName Reason);
	FTransform ResolvePoliceDismountFallbackTransform(const ACitySampleVehicleBase& Vehicle, const ACombatNPCCharacter* Officer = nullptr) const;
	FTransform ResolvePlannedPoliceDismountTransform(const ACitySampleVehicleBase& Vehicle, const ACombatNPCCharacter* Officer = nullptr) const;
	void ClearPendingDismountExitTransform();
	int32 BuildPoliceDismountOutfitSeed(const ACitySampleVehicleBase& Vehicle, FName Reason) const;
	UNPCOutfitSetDataAsset* ResolvePoliceDismountOutfitSet() const;
	void ApplyOptionalDismountOutfit(ACombatNPCCharacter& Officer, int32 Seed) const;
	void SetPoliceOfficerSeatedCollision(ACombatNPCCharacter& Officer, bool bSeated);
	void EnsureOfficerDismountClearance(ACombatNPCCharacter& Officer, const ACitySampleVehicleBase* Vehicle) const;
	void AppendDismountLog(const FString& Line) const;
	UAudioComponent* FindExistingSirenAudioComponent() const;
	bool IsBuiltInEmergencyComponent(const UActorComponent* Component) const;
	bool IsMountedSearchEffectComponent(const UActorComponent* Component) const;
	void SetMountedSearchEffectComponentEnabled(UActorComponent* Component, bool bEnabled) const;
	ACitySampleVehicleBase* GetOwnerVehicle() const;

	UPROPERTY(Transient)
	EPolicePursuitV2VehicleState VehicleState = EPolicePursuitV2VehicleState::Idle;

	UPROPERTY(Transient)
	EPolicePursuitV2UnitRole UnitRole = EPolicePursuitV2UnitRole::Follower;

	UPROPERTY(Transient)
	int32 WantedLevel = 0;

	UPROPERTY(Transient)
	bool bWasSpawnedByDirector = false;

	UPROPERTY(Transient)
	bool bEmergencyModeEnabled = false;

	UPROPERTY(Transient)
	bool bStolenCrimeSubmitted = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Police V2|Spawn", meta = (AllowPrivateAccess = "true"))
	FPolicePursuitV2SpawnLaneGraphInfo SpawnLaneGraphInfo;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> SirenAudioComponent = nullptr;

	UPROPERTY(Transient)
	float NextSirenRecoveryTimeSeconds = 0.0f;

	UPROPERTY(Transient)
	bool bSirenPlaybackRequested = false;

	UPROPERTY(Transient)
	bool bSirenWasAudioRelevant = false;

	UPROPERTY(Transient)
	TWeakObjectPtr<UAudioComponent> PursuitRadioChatterAudioComponent;

	UPROPERTY(Transient)
	float NextPursuitRadioChatterTimeSeconds = -1.0f;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> RedEmergencyLight = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> BlueEmergencyLight = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<ACombatNPCCharacter> PoliceOfficerNPC = nullptr;

	TArray<FPoliceOfficerPrimitiveCollisionState> PoliceOfficerSeatedCollisionStates;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> ActiveSeatedLoopMontage = nullptr;

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> PendingDismountTarget;

	UPROPERTY(Transient)
	FName PendingDismountReason = NAME_None;

	UPROPERTY(Transient)
	float PoliceDismountStartTimeSeconds = -1000.0f;

	UPROPERTY(Transient)
	FTransform PendingDismountExitTransform = FTransform::Identity;

	UPROPERTY(Transient)
	bool bPoliceOfficerSeated = false;

	UPROPERTY(Transient)
	bool bPoliceDismountInProgress = false;

	UPROPERTY(Transient)
	bool bPoliceDismountCompleted = false;

	UPROPERTY(Transient)
	bool bHasPendingDismountExitTransform = false;
};
