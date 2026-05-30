#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "MyGame/PoliceV2/PolicePursuitV2Types.h"
#include "PolicePursuitV2Settings.generated.h"

class ACitySampleVehicleBase;
class ACombatNPCCharacter;
class UAnimMontage;
class UAnimSequenceBase;
class UNPCOutfitSetDataAsset;
class UPoliceTrafficCrowdProfile;
class UPoliceVehicleBehaviorProfile;
class UPoliceVehiclePoolProfile;
class UPoliceWantedResponseProfile;
class USoundBase;

UCLASS(config=Game, defaultconfig, meta=(DisplayName="Police Pursuit V2"))
class CITYSAMPLE_API UPolicePursuitV2Settings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPolicePursuitV2Settings();

	static const UPolicePursuitV2Settings* Get();

	virtual FName GetCategoryName() const override;

#if WITH_EDITOR
	virtual FText GetSectionText() const override;
	virtual FText GetSectionDescription() const override;
#endif

	const UPoliceWantedResponseProfile* ResolveWantedResponseProfile() const;
	const UPoliceVehicleBehaviorProfile* ResolveVehicleBehaviorProfile() const;
	const UPoliceTrafficCrowdProfile* ResolveTrafficCrowdProfile() const;
	const UPoliceVehiclePoolProfile* ResolveVehiclePoolProfile() const;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "General")
	bool bEnablePolicePursuitV2 = true;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "General", meta = (ClampMin = "0", ClampMax = "12"))
	int32 MaxActivePoliceVehicles = 4;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "General", meta = (ClampMin = "0.02", Units = "s"))
	float DirectorTickIntervalSeconds = 0.12f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "General", meta = (ClampMin = "0.02", ClampMax = "1.0", Units = "s"))
	float MaxRuntimeDirectorTickIntervalSeconds = 0.25f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Response", meta = (ClampMin = "1", ClampMax = "5"))
	int32 HighWantedImmediateDispatchLevel = 4;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Response", meta = (ClampMin = "0.0", Units = "s"))
	float HighWantedInitialDispatchDelaySeconds = 0.15f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Response", meta = (ClampMin = "0.1", Units = "s"))
	float RepeatDispatchIntervalSeconds = 0.65f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Response|Mass Claim", meta = (ClampMin = "0.0", Units = "s"))
	float MassClaimRetryCooldownSeconds = 12.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	bool bAllowUnsafeGroundSpawnFallback = false;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "200.0", Units = "cm"))
	float SpawnTrafficLaneQueryRadiusCm = 2200.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0.0", Units = "cm"))
	float SpawnTrafficLaneVerticalToleranceCm = 900.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "200.0", Units = "cm"))
	float SpawnTrafficLaneMinLengthCm = 1200.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0.0", Units = "cm"))
	float SpawnTrafficLaneEndpointPaddingCm = 450.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0.0", Units = "cm"))
	float SpawnTrafficLaneMinSpaceAvailableCm = 800.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0.0", Units = "cm"))
	float SpawnTrafficLaneLongRangeFallbackRadiusCm = 52000.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Spawn|Validation")
	bool bEnableSpawnActivationValidation = true;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Spawn|Validation")
	bool bEnableSpawnValidationFileLog = false;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Spawn|Validation", meta = (ClampMin = "50.0", Units = "cm"))
	FVector PoliceVehicleValidationExtent = FVector(285.0f, 145.0f, 120.0f);

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Spawn|Validation", meta = (ClampMin = "100.0", Units = "cm"))
	FVector PoliceVehicleValidationMaxExtent = FVector(430.0f, 230.0f, 190.0f);

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Spawn|Validation", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float PoliceVehicleSupportGroundNormalThreshold = 0.68f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Spawn|Validation", meta = (ClampMin = "0.0", Units = "cm"))
	float PoliceVehicleValidationBodyClearanceCm = 24.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Spawn|Validation", meta = (ClampMin = "0.0", Units = "cm"))
	float PoliceVehicleValidationSweepStartHeightCm = 90.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Spawn|Validation", meta = (ClampMin = "10.0", Units = "cm"))
	float PoliceVehicleGroundProbeStartHeightCm = 140.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Spawn|Validation", meta = (ClampMin = "50.0", Units = "cm"))
	float PoliceVehicleGroundProbeDistanceCm = 360.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Spawn|Validation", meta = (ClampMin = "1", ClampMax = "5"))
	int32 PoliceVehicleRequiredGroundSupportPoints = 4;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Spawn|Validation", meta = (ClampMin = "1", ClampMax = "64"))
	int32 PoliceVehicleValidationRetryCount = 24;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Profiles")
	TSoftObjectPtr<UPoliceWantedResponseProfile> DefaultWantedResponseProfile;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Profiles")
	TSoftObjectPtr<UPoliceVehicleBehaviorProfile> DefaultVehicleBehaviorProfile;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Profiles")
	TSoftObjectPtr<UPoliceTrafficCrowdProfile> DefaultTrafficCrowdProfile;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Profiles")
	TSoftObjectPtr<UPoliceVehiclePoolProfile> DefaultVehiclePoolProfile;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Assets")
	TSoftClassPtr<ACitySampleVehicleBase> DefaultPoliceVehicleClass;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Assets")
	TSoftClassPtr<ACombatNPCCharacter> DefaultPoliceCombatClass;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Assets")
	TSoftObjectPtr<UAnimMontage> DefaultPoliceDriverExitMontage;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Assets")
	TSoftObjectPtr<UAnimSequenceBase> DefaultPoliceSeatedLoopAnimation;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Assets")
	TSoftObjectPtr<UNPCOutfitSetDataAsset> PoliceDismountOutfitSet;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Assets")
	TSoftObjectPtr<USoundBase> DefaultSirenSound;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Audio|Pursuit Radio")
	bool bEnablePursuitRadioChatter = true;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Audio|Pursuit Radio")
	TArray<TSoftObjectPtr<USoundBase>> PursuitRadioChatterSounds;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Audio|Pursuit Radio", meta = (ClampMin = "0.0", Units = "s"))
	float PursuitRadioChatterMinDelaySeconds = 10.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Audio|Pursuit Radio", meta = (ClampMin = "0.0", Units = "s"))
	float PursuitRadioChatterMaxDelaySeconds = 22.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Audio|Pursuit Radio", meta = (ClampMin = "0.0", Units = "s"))
	float PursuitRadioChatterGlobalMinGapSeconds = 4.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Audio|Pursuit Radio", meta = (ClampMin = "0.0", Units = "cm"))
	float PursuitRadioChatterMaxAudibleDistance = 12000.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Audio|Pursuit Radio", meta = (ClampMin = "0.0"))
	float PursuitRadioChatterVolumeMultiplier = 1.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Audio|Pursuit Radio", meta = (ClampMin = "0.01"))
	float PursuitRadioChatterPitchMultiplier = 1.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Audio|Dismount Voice")
	bool bEnableDismountCommandVoiceLines = true;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Audio|Dismount Voice")
	TArray<TSoftObjectPtr<USoundBase>> DismountCommandVoiceLineSounds;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Audio|Dismount Voice", meta = (ClampMin = "0.0", Units = "s"))
	float DismountCommandInitialMinDelaySeconds = 0.25f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Audio|Dismount Voice", meta = (ClampMin = "0.0", Units = "s"))
	float DismountCommandInitialMaxDelaySeconds = 1.25f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Audio|Dismount Voice", meta = (ClampMin = "0.0", Units = "s"))
	float DismountCommandRepeatMinDelaySeconds = 4.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Audio|Dismount Voice", meta = (ClampMin = "0.0", Units = "s"))
	float DismountCommandRepeatMaxDelaySeconds = 9.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Audio|Dismount Voice", meta = (ClampMin = "0.0", Units = "s"))
	float DismountCommandGlobalMinGapSeconds = 0.65f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Audio|Dismount Voice", meta = (ClampMin = "0.0", Units = "cm"))
	float DismountCommandMaxAudibleDistance = 5500.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Audio|Dismount Voice", meta = (ClampMin = "0.0"))
	float DismountCommandVolumeMultiplier = 1.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Audio|Dismount Voice", meta = (ClampMin = "0.01"))
	float DismountCommandPitchMultiplier = 1.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Dismount")
	bool bEnablePoliceDismounts = true;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Dismount", meta = (ClampMin = "250.0", Units = "cm"))
	float PoliceDismountTriggerDistanceCm = 1900.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Dismount", meta = (ClampMin = "0.0", Units = "cm/s"))
	float PoliceDismountMaxForwardSpeedCmPerSec = 280.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Dismount", meta = (ClampMin = "0.0", Units = "s"))
	float PoliceDismountMinPursuitAgeSeconds = 3.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Dismount", meta = (ClampMin = "0.05", Units = "s"))
	float PoliceDismountRetryIntervalSeconds = 1.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Dismount", meta = (ClampMin = "0.25", Units = "s"))
	float PoliceDismountAnimationTimeoutSeconds = 7.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Dismount")
	FName PoliceSeatedLoopSlotName = TEXT("DefaultSlot");

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Emergency")
	bool bEnableSirenAudio = true;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Emergency")
	bool bEnableRuntimeEmergencyLights = true;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Emergency")
	bool bEnableMountedSearchEffects = true;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Emergency")
	TArray<FName> MountedSearchEffectNameTokens;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Emergency")
	FLinearColor EmergencyLightRed = FLinearColor(1.0f, 0.04f, 0.02f);

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Emergency")
	FLinearColor EmergencyLightBlue = FLinearColor(0.05f, 0.24f, 1.0f);

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Emergency", meta = (ClampMin = "0.0"))
	float EmergencyLightIntensity = 6500.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Emergency", meta = (ClampMin = "0.1", Units = "Hz"))
	float EmergencyLightBlinkRate = 5.5f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Cleanup", meta = (ClampMin = "0.0", Units = "s"))
	float ClearIncidentDestroyDelaySeconds = 8.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Cleanup")
	bool bDestroySpawnedUnitsOnClear = true;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Traffic")
	bool bEnableTrafficCrowdInfluence = true;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Pursuit|Lane Awareness")
	bool bEnableLaneAwarePursuit = true;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Pursuit|Lane Awareness")
	bool bEnableLanePursuitFileLog = true;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Pursuit|Lane Awareness", meta = (ClampMin = "200.0", Units = "cm"))
	float PursuitLaneSearchRadiusCm = 3600.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Pursuit|Lane Awareness", meta = (ClampMin = "0.0", Units = "cm"))
	float PursuitLaneVerticalToleranceCm = 900.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Pursuit|Lane Awareness", meta = (ClampMin = "100.0", Units = "cm"))
	float PursuitLaneMaxProjectionDistanceCm = 2400.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Pursuit|Lane Awareness", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PursuitLaneFarBiasStrength = 0.92f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Pursuit|Lane Awareness", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PursuitLaneMediumBiasStrength = 0.58f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Pursuit|Lane Awareness", meta = (ClampMin = "100.0", Units = "cm"))
	float PursuitLaneFullBiasDistanceCm = 6200.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Pursuit|Lane Awareness", meta = (ClampMin = "100.0", Units = "cm"))
	float PursuitCloseRangeDirectChaseDistanceCm = 1500.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Pursuit|Lane Awareness", meta = (ClampMin = "100.0", Units = "cm"))
	float PursuitHighWantedDirectChaseDistanceCm = 2600.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Pursuit|Lane Awareness", meta = (ClampMin = "100.0", Units = "cm"))
	float PursuitPedestrianDirectChaseDistanceCm = 900.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Pursuit|Lane Awareness", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PursuitPedestrianMinLaneBiasStrength = 0.92f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Pursuit|Lane Awareness", meta = (ClampMin = "1", ClampMax = "5"))
	int32 PursuitHighWantedDirectChaseLevel = 4;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Pursuit|Lane Awareness", meta = (ClampMin = "0.0", Units = "cm"))
	float PursuitLaneTargetLookAheadCm = 900.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Pursuit|Lane Awareness", meta = (ClampMin = "0.0"))
	float PursuitLaneOccupancyPenalty = 260.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Pursuit|Lane Awareness", meta = (ClampMin = "0.0"))
	float PursuitLaneReservedPenalty = 900.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Pursuit|Lane Awareness", meta = (ClampMin = "0.0"))
	float PursuitLaneWrongDirectionPenalty = 850.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Pursuit|Lane Awareness", meta = (ClampMin = "0.0"))
	float PursuitLaneDynamicBlockerPenalty = 1500.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Pursuit|Lane Awareness", meta = (ClampMin = "20.0", Units = "cm"))
	float PursuitLanePathProbeRadiusCm = 140.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Pursuit|Lane Awareness", meta = (ClampMin = "100.0", Units = "cm"))
	float PursuitLanePathProbeMaxDistanceCm = 2600.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Pursuit|Lane Awareness", meta = (ClampMin = "0.02", Units = "s"))
	float PursuitLaneDebugLogIntervalSeconds = 0.25f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Pursuit|Lane Awareness|Retire", meta = (ClampMin = "0.1", Units = "s"))
	float PursuitLaneGuidanceRecentWindowSeconds = 1.25f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Pursuit|Lane Awareness|Retire", meta = (ClampMin = "1.0", Units = "s"))
	float PursuitLaneIneffectiveRetireSeconds = 22.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Pursuit|Lane Awareness|Retire", meta = (ClampMin = "1.0", Units = "s"))
	float PursuitPedestrianLaneIneffectiveRetireSeconds = 26.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Pursuit|Lane Awareness|Retire", meta = (ClampMin = "1.0", Units = "s"))
	float PursuitLaneTrafficQueuedRetireSeconds = 28.0f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Debug")
	EPolicePursuitV2DebugVerbosity DebugVerbosity = EPolicePursuitV2DebugVerbosity::Normal;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Debug")
	bool bEnableVehicleTelemetryFileLog = true;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Debug", meta = (ClampMin = "0.02", Units = "s"))
	float VehicleTelemetryIntervalSeconds = 0.10f;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Debug")
	bool bLogWheelTelemetry = true;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Debug")
	bool bLogComponentTelemetry = true;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Debug", meta = (ClampMin = "0.05", Units = "s"))
	float ComponentTelemetryIntervalSeconds = 0.50f;
};
