#pragma once

#include "CoreMinimal.h"
#include "MyGame/Character/MyGASPCharacter.h"
#include "MyGame/Npc/Combat/CombatNPCRoleProfileDataAsset.h"
#include "MyGame/Npc/Combat/CombatNPCStatusTypes.h"
#include "MyGame/Npc/Combat/CombatNPCVisualHandoffData.h"
#include "CombatNPCCharacter.generated.h"

class ACombatNPCController;
class AMassGASPNPCCharacter;
class UAudioComponent;
class UGroomComponent;
class UMeshComponent;
class UNPCOutfitComponent;
class USoundBase;
class USceneComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UUserWidget;
class UWidgetComponent;
class UWeaponDefinition;

UCLASS(Blueprintable)
class CITYSAMPLE_API ACombatNPCCharacter : public AMyGASPCharacter
{
	GENERATED_BODY()

public:
	explicit ACombatNPCCharacter(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void SetCombatTarget(AActor* NewTarget);

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void ClearCombatTarget();

	UFUNCTION(BlueprintPure, Category = "Combat")
	AActor* GetCombatTarget() const;

	UFUNCTION(BlueprintPure, Category = "Combat")
	bool HasCombatTarget() const;

	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool EquipCombatWeapon();

	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool StartCombatFire();

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void StopCombatFire();

	UFUNCTION(BlueprintCallable, Category = "Combat|Police Cleanup")
	void EnterPassivePoliceCleanupPresentation(FName Reason);

	void UpdatePassivePoliceCleanupLocomotion(FVector MoveTarget, bool bHasMoveTarget, float DeltaSeconds);
	void StartPoliceDismountCommandVoiceLines(
		AActor* VoiceTarget,
		const TArray<TSoftObjectPtr<USoundBase>>& VoiceLineSounds,
		bool bEnabled,
		float InitialMinDelaySeconds,
		float InitialMaxDelaySeconds,
		float RepeatMinDelaySeconds,
		float RepeatMaxDelaySeconds,
		float GlobalMinGapSeconds,
		float MaxAudibleDistance,
		float VolumeMultiplier,
		float PitchMultiplier,
		float CurrentTimeSeconds);
	void StopPoliceDismountCommandVoice(FName Reason);

	UFUNCTION(BlueprintCallable, Category = "Combat|Warning")
	void BeginWeaponDrawnWarning(AActor* WarningTarget, float StandDownSeconds, bool bReturnToMassOnStandDown = true);

	UFUNCTION(BlueprintCallable, Category = "Combat|Warning")
	bool AuthorizeCombatFire(AActor* NewTarget, FVector ThreatLocation, FName Reason);

	UFUNCTION(BlueprintCallable, Category = "Combat|Warning")
	bool RequestWarningStandDown(FName Reason);

	UFUNCTION(BlueprintCallable, Category = "Combat|Warning")
	bool ReturnToMassAfterWarningStandDown();

	UFUNCTION(BlueprintCallable, Category = "Combat|Mass Return")
	bool ReturnToMassAfterCombatDisengage();

	UFUNCTION(BlueprintCallable, Category = "Combat|Mass Return")
	void DespawnAfterMassReturnFailure();

	bool CanReturnToMassAfterCombat() const;
	bool ShouldEndMassCombatAfterDisengage() const;
	bool FindMassReturnLocation(FVector& OutReturnLocation) const;
	float GetMassReturnLaneSearchRadius() const { return MassReturnLaneSearchRadius; }
	float GetMassReturnAcceptanceRadius() const { return MassReturnAcceptanceRadius; }
	float GetMassReturnMaxDurationSeconds() const { return MassReturnMaxDurationSeconds; }
	float GetMassReturnRetryIntervalSeconds() const { return MassReturnRetryIntervalSeconds; }
	int32 GetMassReturnMaxMoveFailures() const { return MassReturnMaxMoveFailures; }

	UFUNCTION(BlueprintCallable, Category = "Combat|Warning")
	void CommitWarningCombatEscalation();

	UFUNCTION(BlueprintCallable, Category = "Combat|Status")
	void SetCombatStatusIndicatorState(ECombatNPCStatusIndicatorState NewState);

	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool TryReloadCombatWeapon();

	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsCombatWeaponAutomatic() const;

	UFUNCTION(BlueprintPure, Category = "Combat")
	ECombatNPCFireDiscipline GetResolvedCombatFireDiscipline() const;

	UFUNCTION(BlueprintPure, Category = "Combat")
	UWeaponDefinition* GetCombatWeaponDefinition() const;

	UFUNCTION(BlueprintPure, Category = "Combat")
	FVector GetCombatAimLocation() const;

	UFUNCTION(BlueprintPure, Category = "Combat")
	FVector GetResolvedCombatFireAimPoint(const FVector& DefaultAimPoint) const;

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void SnapCombatFacingToTarget();

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void ApplyCombatAISettingsToController();

	UFUNCTION(BlueprintCallable, Category = "Combat Role")
	void SetCombatRoleProfile(UCombatNPCRoleProfileDataAsset* NewCombatRoleProfile, bool bEnableRoleProfile = true);

	UFUNCTION(BlueprintPure, Category = "Combat Role")
	bool IsLawEnforcement() const;

	UFUNCTION(BlueprintCallable, Category = "Combat|Visual Handoff")
	bool ApplyVisualHandoff(const FCombatNPCVisualHandoffData& HandoffData);

	UFUNCTION(BlueprintCallable, Category = "Combat|Visual Handoff")
	void ClearVisualHandoff();

	UFUNCTION(BlueprintPure, Category = "Combat|Visual Handoff")
	bool HasAppliedVisualHandoff() const { return bVisualHandoffApplied; }

	UFUNCTION(BlueprintCallable, Category = "Combat|Visual Handoff")
	static bool BuildVisualHandoffFromActor(
		AActor* SourceActor,
		FCombatNPCVisualHandoffData& OutHandoffData,
		bool bHideSourceAfterApply = true,
		bool bIncludeHiddenComponents = false);

	UFUNCTION(BlueprintCallable, Category = "Combat|Visual Handoff", meta = (WorldContext = "WorldContextObject"))
	static ACombatNPCCharacter* SpawnFromVisualHandoff(
		UObject* WorldContextObject,
		TSubclassOf<ACombatNPCCharacter> CombatNPCClass,
		const FCombatNPCVisualHandoffData& HandoffData,
		AActor* InitialCombatTarget,
		UCombatNPCRoleProfileDataAsset* CombatRoleProfileOverride = nullptr);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat Visual Handoff")
	TObjectPtr<USceneComponent> VisualHandoffRootComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat Visual Handoff")
	TObjectPtr<UNPCOutfitComponent> OutfitComponent = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat Visual Handoff")
	bool bApplyPendingVisualHandoffOnBeginPlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat Visual Handoff")
	bool bHideBaseMeshWhenVisualHandoffApplied = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat Role (Çatışma Rolü)", meta = (DisplayName = "Use Combat Role Profile (Çatışma Rol Profilini Kullan)"))
	bool bUseCombatRoleProfile = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat Role (Çatışma Rolü)", meta = (DisplayName = "Combat Role Profile Asset (Çatışma Rol Profil Asseti)", EditCondition = "bUseCombatRoleProfile"))
	TObjectPtr<UCombatNPCRoleProfileDataAsset> CombatRoleProfileAsset = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat (Çatışma)", meta = (DisplayName = "Combat Weapon State (Çatışma Silah Durumu)"))
	EWeaponState CombatWeaponState = EWeaponState::Rifle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat (Ã‡atÄ±ÅŸma)", meta = (DisplayName = "Combat Fire Discipline (Atis Disiplini)"))
	ECombatNPCFireDiscipline CombatFireDiscipline = ECombatNPCFireDiscipline::WeaponDefault;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat (Catismada Silah)", meta = (DisplayName = "Fire Discipline Overrides Weapon Fire Mode"))
	bool bFireDisciplineOverridesWeaponFireMode = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat (Çatışma)", meta = (ClampMin = "0", DisplayName = "Preferred Combat Weapon Slot Index (Tercih Edilen Çatışma Slotu)"))
	int32 PreferredCombatWeaponSlotIndex = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat (Çatışma)", meta = (DisplayName = "Auto Equip Combat Weapon On Begin Play (Başlangıçta Çatışma Silahını Kuşan)"))
	bool bAutoEquipCombatWeaponOnBeginPlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat (Çatışma)", meta = (DisplayName = "Disable Inherited Camera Components (Kalıtılmış Kamera Bileşenlerini Kapat)"))
	bool bDisableInheritedCameraComponents = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat (Çatışma)", meta = (ClampMin = "0.0", Units = "deg/s", DisplayName = "Combat Facing Interp Speed Degrees (Hedefe Dönme Hızı)"))
	float CombatFacingInterpSpeedDegrees = 540.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat Death (Catismada Olum)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Death Despawn Delay Seconds (Olumden Sonra Despawn Suresi)"))
	float DeathDespawnDelaySeconds = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Mass Return", meta = (DisplayName = "Return To Mass After Combat"))
	bool bReturnToMassAfterCombat = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Mass Return", meta = (ClampMin = "100.0", Units = "cm", DisplayName = "Mass Return Lane Search Radius"))
	float MassReturnLaneSearchRadius = 6000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Mass Return", meta = (ClampMin = "25.0", Units = "cm", DisplayName = "Mass Return Acceptance Radius"))
	float MassReturnAcceptanceRadius = 180.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Mass Return", meta = (ClampMin = "1.0", Units = "s", DisplayName = "Mass Return Max Duration Seconds"))
	float MassReturnMaxDurationSeconds = 24.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Mass Return", meta = (ClampMin = "0.1", Units = "s", DisplayName = "Mass Return Retry Interval Seconds"))
	float MassReturnRetryIntervalSeconds = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Mass Return", meta = (ClampMin = "0", DisplayName = "Mass Return Max Move Failures"))
	int32 MassReturnMaxMoveFailures = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat (Ã‡atÄ±ÅŸma)", meta = (ClampMin = "0.0", Units = "deg/s", DisplayName = "Combat Aim Pitch Interp Speed Degrees (Dikey Nisan Hizi)"))
	float CombatAimPitchInterpSpeedDegrees = 360.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat (Çatışma)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Semi Auto Fire Release Delay (Tekli Atış Bırakma Gecikmesi)"))
	float SemiAutoFireReleaseDelay = 0.05f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI (Çatışma AI)", meta = (DisplayName = "Auto Target Player (Oyuncuyu Otomatik Hedefle)"))
	bool bAutoTargetPlayer = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI (Çatışma AI)", meta = (ClampMin = "100.0", Units = "cm", DisplayName = "Attack Range (Saldırı Menzili)"))
	float AttackRange = 1800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI (Çatışma AI)", meta = (ClampMin = "100.0", Units = "cm", DisplayName = "Chase Acceptance Radius (Takip Kabul Yarıçapı)"))
	float ChaseAcceptanceRadius = 650.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI (Çatışma AI)", meta = (ClampMin = "100.0", Units = "cm", DisplayName = "Lose Target Distance (Hedefi Kaybetme Mesafesi)"))
	float LoseTargetDistance = 3200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI (Catismada AI)", meta = (DisplayName = "Chase Visible Target Outside Attack Range"))
	bool bChaseVisibleTargetOutsideAttackRange = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI (Çatışma AI)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Aim Delay Seconds (Nişan Alma Gecikmesi)"))
	float AimDelaySeconds = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI (Çatışma AI)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Semi Auto Shot Interval Seconds (Tekli Atış Aralığı)"))
	float SemiAutoShotIntervalSeconds = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Rhythm (Catismada Ritim)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Semi Auto Shot Interval Jitter Seconds (Tekli Atis Aralik Jitter Suresi)"))
	float SemiAutoShotIntervalJitterSeconds = 0.12f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Rhythm (Catismada Ritim)", meta = (ClampMin = "0.0", ClampMax = "1.0", DisplayName = "Semi Auto Double Shot Chance (Tekli Cift Atis Olasiligi)"))
	float SemiAutoDoubleShotChance = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Rhythm (Catismada Ritim)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Semi Auto Double Shot Delay Min Seconds (Tekli Cift Atis Minimum Gecikme)"))
	float SemiAutoDoubleShotDelayMinSeconds = 0.07f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Rhythm (Catismada Ritim)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Semi Auto Double Shot Delay Max Seconds (Tekli Cift Atis Maksimum Gecikme)"))
	float SemiAutoDoubleShotDelayMaxSeconds = 0.14f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Rhythm (Catismada Ritim)", meta = (ClampMin = "0.0", ClampMax = "1.0", DisplayName = "Semi Auto Pause Chance (Tekli Duraksama Olasiligi)"))
	float SemiAutoPauseChance = 0.18f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Rhythm (Catismada Ritim)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Semi Auto Pause Extra Delay Min Seconds (Tekli Duraksama Minimum Ek Gecikme)"))
	float SemiAutoPauseExtraDelayMinSeconds = 0.18f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Rhythm (Catismada Ritim)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Semi Auto Pause Extra Delay Max Seconds (Tekli Duraksama Maksimum Ek Gecikme)"))
	float SemiAutoPauseExtraDelayMaxSeconds = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI (Çatışma AI)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Automatic Fire Burst Seconds (Otomatik Atış Burst Süresi)"))
	float AutomaticFireBurstSeconds = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Rhythm (Catismada Ritim)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Automatic Fire Burst Jitter Seconds (Otomatik Burst Jitter Suresi)"))
	float AutomaticFireBurstJitterSeconds = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI (Çatışma AI)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Automatic Fire Cooldown Seconds (Otomatik Atış Bekleme Süresi)"))
	float AutomaticFireCooldownSeconds = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Rhythm (Catismada Ritim)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Automatic Fire Cooldown Jitter Seconds (Otomatik Bekleme Jitter Suresi)"))
	float AutomaticFireCooldownJitterSeconds = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI (Çatışma AI)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Move Request Interval Seconds (Hareket İsteği Aralığı)"))
	float MoveRequestIntervalSeconds = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Tactical Movement (Taktik Hareket)", meta = (DisplayName = "Use Proximity Retreat (Yaklasinca Geri Cekil)"))
	bool bUseProximityRetreat = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Tactical Movement (Taktik Hareket)", meta = (ClampMin = "100.0", Units = "cm", DisplayName = "Proximity Retreat Trigger Distance (Geri Cekilme Tetik Mesafesi)"))
	float ProximityRetreatTriggerDistance = 650.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Tactical Movement (Taktik Hareket)", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Proximity Retreat Move Distance (Geri Cekilme Hareket Mesafesi)"))
	float ProximityRetreatMoveDistance = 450.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Tactical Movement (Taktik Hareket)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Proximity Retreat Cooldown Seconds (Geri Cekilme Bekleme Suresi)"))
	float ProximityRetreatCooldownSeconds = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Tactical Movement (Taktik Hareket)", meta = (DisplayName = "Proximity Retreat Fire While Moving"))
	bool bProximityRetreatFireWhileMoving = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Tactical Movement (Taktik Hareket)", meta = (DisplayName = "Use Combat Reposition (Catismada Yer Degistir)"))
	bool bUseCombatReposition = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Tactical Movement (Taktik Hareket)", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Combat Reposition Radius (Catismada Yer Degistirme Yaricapi)"))
	float CombatRepositionRadius = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Tactical Movement (Taktik Hareket)", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Combat Reposition Min Move Distance (Minimum Yer Degistirme Mesafesi)"))
	float CombatRepositionMinMoveDistance = 180.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Tactical Movement (Taktik Hareket)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Combat Reposition Delay Min Seconds"))
	float CombatRepositionDelayMinSeconds = 1.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Tactical Movement (Taktik Hareket)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Combat Reposition Delay Max Seconds"))
	float CombatRepositionDelayMaxSeconds = 3.4f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Tactical Movement (Taktik Hareket)", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Combat Reposition Preferred Distance Min"))
	float CombatRepositionPreferredDistanceMin = 850.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Tactical Movement (Taktik Hareket)", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Combat Reposition Preferred Distance Max"))
	float CombatRepositionPreferredDistanceMax = 1500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Tactical Movement (Taktik Hareket)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Combat Reposition Cooldown Min Seconds (Yer Degistirme Minimum Bekleme)"))
	float CombatRepositionCooldownMinSeconds = 1.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Tactical Movement (Taktik Hareket)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Combat Reposition Cooldown Max Seconds (Yer Degistirme Maksimum Bekleme)"))
	float CombatRepositionCooldownMaxSeconds = 3.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Tactical Movement (Taktik Hareket)", meta = (DisplayName = "Combat Reposition Can Advance"))
	bool bCombatRepositionCanAdvance = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Tactical Movement (Taktik Hareket)", meta = (DisplayName = "Combat Reposition Fire While Moving"))
	bool bCombatRepositionFireWhileMoving = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Tactical Movement (Taktik Hareket)", meta = (DisplayName = "Use Combat Reposition Group Spacing"))
	bool bUseCombatRepositionGroupSpacing = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Tactical Movement (Taktik Hareket)", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Combat Reposition Group Radius"))
	float CombatRepositionGroupRadius = 1400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Tactical Movement (Taktik Hareket)", meta = (ClampMin = "1", DisplayName = "Combat Reposition Max Simultaneous Group Movers"))
	int32 CombatRepositionMaxSimultaneousGroupMovers = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Tactical Movement (Taktik Hareket)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Combat Reposition Group Retry Min Seconds"))
	float CombatRepositionGroupRetryMinSeconds = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Tactical Movement (Taktik Hareket)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Combat Reposition Group Retry Max Seconds"))
	float CombatRepositionGroupRetryMaxSeconds = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Tactical Movement (Taktik Hareket)", meta = (DisplayName = "Use Combat Reposition Sector Bias"))
	bool bUseCombatRepositionSectorBias = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Tactical Movement (Taktik Hareket)", meta = (ClampMin = "0.0", ClampMax = "180.0", Units = "deg", DisplayName = "Combat Reposition Flank Angle Min Degrees"))
	float CombatRepositionFlankAngleMinDegrees = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Tactical Movement (Taktik Hareket)", meta = (ClampMin = "0.0", ClampMax = "180.0", Units = "deg", DisplayName = "Combat Reposition Flank Angle Max Degrees"))
	float CombatRepositionFlankAngleMaxDegrees = 70.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Tactical Movement (Taktik Hareket)", meta = (ClampMin = "0.0", ClampMax = "1.0", DisplayName = "Combat Reposition Forward Pressure Chance"))
	float CombatRepositionForwardPressureChance = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Tactical Movement (Taktik Hareket)", meta = (ClampMin = "0.0", ClampMax = "180.0", Units = "deg", DisplayName = "Combat Reposition Sector Crowding Angle Degrees"))
	float CombatRepositionSectorCrowdingAngleDegrees = 32.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Tactical Movement (Taktik Hareket)", meta = (ClampMin = "0.0", DisplayName = "Combat Reposition Sector Crowding Penalty"))
	float CombatRepositionSectorCrowdingPenalty = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Suppression Support", meta = (DisplayName = "Use Suppression Support"))
	bool bUseSuppressionSupport = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Suppression Support", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Suppression Support Radius"))
	float SuppressionSupportRadius = 1800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Suppression Support", meta = (ClampMin = "1", DisplayName = "Suppression Max Supporters"))
	int32 SuppressionMaxSupporters = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Suppression Support", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Suppression Duration Seconds"))
	float SuppressionDurationSeconds = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Suppression Support", meta = (ClampMin = "0.1", ClampMax = "1.0", DisplayName = "Suppression Semi Auto Interval Multiplier"))
	float SuppressionSemiAutoIntervalMultiplier = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Suppression Support", meta = (ClampMin = "1.0", ClampMax = "3.0", DisplayName = "Suppression Automatic Burst Multiplier"))
	float SuppressionAutomaticBurstMultiplier = 1.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Suppression Support", meta = (ClampMin = "0.1", ClampMax = "1.0", DisplayName = "Suppression Automatic Cooldown Multiplier"))
	float SuppressionAutomaticCooldownMultiplier = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Friendly Fire Discipline", meta = (DisplayName = "Use Friendly Fire Discipline"))
	bool bUseFriendlyFireDiscipline = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Friendly Fire Discipline", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Friendly Fire Trace Radius"))
	float FriendlyFireTraceRadius = 35.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Friendly Fire Discipline", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Friendly Fire Blocked Hold Seconds"))
	float FriendlyFireBlockedHoldSeconds = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Friendly Fire Discipline", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Friendly Fire Adjustment Cooldown Seconds"))
	float FriendlyFireAdjustmentCooldownSeconds = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Friendly Fire Discipline", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Friendly Fire Adjustment Distance"))
	float FriendlyFireAdjustmentDistance = 320.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Friendly Fire Discipline", meta = (ClampMin = "0.0", ClampMax = "1.0", DisplayName = "Friendly Fire Risk Tolerance Chance"))
	float FriendlyFireRiskToleranceChance = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Friendly Fire Discipline", meta = (ClampMin = "0.0", ClampMax = "1.0", DisplayName = "Friendly Fire Close Range Risk Tolerance Chance"))
	float FriendlyFireCloseRangeRiskToleranceChance = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Friendly Fire Discipline", meta = (DisplayName = "Use Friendly Fire Close Range Pressure"))
	bool bUseFriendlyFireCloseRangePressure = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Friendly Fire Discipline", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Friendly Fire Close Range Pressure Distance"))
	float FriendlyFireCloseRangePressureDistance = 900.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Friendly Fire Discipline", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Friendly Fire Close Range Trace Radius"))
	float FriendlyFireCloseRangeTraceRadius = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Threat Memory", meta = (DisplayName = "Use Threat Memory Pressure"))
	bool bUseThreatMemoryPressure = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Threat Memory", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Threat Memory Pressure Duration Seconds"))
	float ThreatMemoryPressureDurationSeconds = 2.4f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Threat Memory", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Threat Memory Pressure Start Delay Seconds"))
	float ThreatMemoryPressureStartDelaySeconds = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Threat Memory", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Threat Memory Pressure Move Delay Seconds"))
	float ThreatMemoryPressureMoveDelaySeconds = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Threat Memory", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Threat Memory Pressure Move Radius"))
	float ThreatMemoryPressureMoveRadius = 550.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Threat Memory", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Threat Memory Pressure Min Move Distance"))
	float ThreatMemoryPressureMinMoveDistance = 200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Threat Memory", meta = (ClampMin = "0.0", ClampMax = "1.0", DisplayName = "Threat Memory Pressure Advance Chance"))
	float ThreatMemoryPressureAdvanceChance = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Threat Memory", meta = (DisplayName = "Threat Memory Stop Fire"))
	bool bThreatMemoryStopFire = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Search Sweep", meta = (DisplayName = "Use Controlled Search Sweep"))
	bool bUseControlledSearchSweep = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Search Sweep", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Search Sweep Radius"))
	float SearchSweepRadius = 700.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Search Sweep", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Search Sweep Min Move Distance"))
	float SearchSweepMinMoveDistance = 240.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Search Sweep", meta = (ClampMin = "0.0", ClampMax = "1.0", DisplayName = "Search Sweep Advance Chance"))
	float SearchSweepAdvanceChance = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Search Sweep", meta = (ClampMin = "0.0", ClampMax = "180.0", Units = "deg", DisplayName = "Search Sweep Flank Angle Min Degrees"))
	float SearchSweepFlankAngleMinDegrees = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Search Sweep", meta = (ClampMin = "0.0", ClampMax = "180.0", Units = "deg", DisplayName = "Search Sweep Flank Angle Max Degrees"))
	float SearchSweepFlankAngleMaxDegrees = 135.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Search Sweep", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Search Sweep Coordination Radius"))
	float SearchSweepCoordinationRadius = 1800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Search Sweep", meta = (ClampMin = "0.0", ClampMax = "180.0", Units = "deg", DisplayName = "Search Sweep Sector Crowding Angle Degrees"))
	float SearchSweepSectorCrowdingAngleDegrees = 36.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Search Sweep", meta = (ClampMin = "0.0", DisplayName = "Search Sweep Sector Crowding Penalty"))
	float SearchSweepSectorCrowdingPenalty = 450.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Search Sweep", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Search Sweep Wait Min Seconds"))
	float SearchSweepWaitMinSeconds = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Search Sweep", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Search Sweep Wait Max Seconds"))
	float SearchSweepWaitMaxSeconds = 1.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Search Sweep", meta = (DisplayName = "Use Search Sweep Containment"))
	bool bUseSearchSweepContainment = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Search Sweep", meta = (ClampMin = "0.0", ClampMax = "1.0", DisplayName = "Search Sweep Containment Chance"))
	float SearchSweepContainmentChance = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Search Sweep", meta = (ClampMin = "0.0", ClampMax = "1.0", DisplayName = "Search Sweep Probe Chance"))
	float SearchSweepProbeChance = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Search Sweep", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Search Sweep Look Around Radius"))
	float SearchSweepLookAroundRadius = 750.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Search Sweep", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Search Sweep Look Around Interval Min Seconds"))
	float SearchSweepLookAroundIntervalMinSeconds = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Search Sweep", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Search Sweep Look Around Interval Max Seconds"))
	float SearchSweepLookAroundIntervalMaxSeconds = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Target Trail Hunt", meta = (DisplayName = "Use Target Trail Hunt"))
	bool bUseTargetTrailHunt = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Target Trail Hunt", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Target Trail Hunt Max Age Seconds"))
	float TargetTrailHuntMaxAgeSeconds = 28.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Target Trail Hunt", meta = (ClampMin = "0", DisplayName = "Target Trail Hunt Look Ahead Points"))
	int32 TargetTrailHuntLookAheadPoints = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Target Trail Hunt", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Target Trail Hunt Min Move Distance"))
	float TargetTrailHuntMinMoveDistance = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Target Trail Hunt", meta = (ClampMin = "25.0", Units = "cm", DisplayName = "Target Trail Hunt Acceptance Radius"))
	float TargetTrailHuntAcceptanceRadius = 145.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Target Trail Hunt", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Target Trail Hunt Request Interval Seconds"))
	float TargetTrailHuntRequestIntervalSeconds = 0.12f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Target Trail Hunt", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Target Trail Hunt Pursuit Distance"))
	float TargetTrailHuntPursuitDistance = 9000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Shared Target Memory", meta = (DisplayName = "Use Shared Target Memory"))
	bool bUseSharedTargetMemory = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Shared Target Memory", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Shared Target Memory Radius"))
	float SharedTargetMemoryRadius = 3200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Shared Target Memory", meta = (ClampMin = "1", DisplayName = "Shared Target Memory Max Receivers"))
	int32 SharedTargetMemoryMaxReceivers = 8;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Shared Target Memory", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Shared Target Memory Refresh Interval Seconds"))
	float SharedTargetMemoryRefreshIntervalSeconds = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Shared Target Memory", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Shared Target Memory Hold Seconds"))
	float SharedTargetMemoryHoldSeconds = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Shared Target Memory", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Shared Target Memory Move Reset Distance"))
	float SharedTargetMemoryMoveResetDistance = 550.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Shared Target Memory", meta = (ClampMin = "100.0", Units = "cm", DisplayName = "Shared Target Memory Pursuit Distance"))
	float SharedTargetMemoryPursuitDistance = 6500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Accuracy (Catismada Isabet)", meta = (ClampMin = "0.0", ClampMax = "1.0", DisplayName = "Miss Shot Chance (Iskalama Olasiligi)"))
	float MissShotChance = 0.18f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Accuracy (Catismada Isabet)", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Miss Lateral Offset Min Cm (Iskalama Yanal Minimum Ofset)"))
	float MissLateralOffsetMinCm = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Accuracy (Catismada Isabet)", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Miss Lateral Offset Max Cm (Iskalama Yanal Maksimum Ofset)"))
	float MissLateralOffsetMaxCm = 180.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI Accuracy (Catismada Isabet)", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Miss Vertical Offset Max Cm (Iskalama Dikey Maksimum Ofset)"))
	float MissVerticalOffsetMaxCm = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI (Çatışma AI)", meta = (DisplayName = "Investigate Lost Target (Hedef Kaybedilince Araştır)"))
	bool bInvestigateLostTarget = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI (Çatışma AI)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Investigation Duration Seconds (Araştırma Süresi)"))
	float InvestigationDurationSeconds = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI (Çatışma AI)", meta = (ClampMin = "25.0", Units = "cm", DisplayName = "Investigation Acceptance Radius (Araştırma Kabul Yarıçapı)"))
	float InvestigationAcceptanceRadius = 125.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI (Çatışma AI)", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Investigation Search Radius (Araştırma Arama Yarıçapı)"))
	float InvestigationSearchRadius = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI (Çatışma AI)", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Investigation Min Move Distance (Araştırma Minimum Hareket Mesafesi)"))
	float InvestigationMinMoveDistance = 250.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI (Çatışma AI)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Investigation Wait Min Seconds (Araştırma Minimum Bekleme Süresi)"))
	float InvestigationWaitMinSeconds = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat AI (Çatışma AI)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Investigation Wait Max Seconds (Araştırma Maksimum Bekleme Süresi)"))
	float InvestigationWaitMaxSeconds = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light Cover (Hafif Siper)", meta = (DisplayName = "Use Light Cover (Hafif Siper Kullan)"))
	bool bUseLightCover = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light Cover (Hafif Siper)", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Light Cover Search Radius (Hafif Siper Arama Yarıçapı)"))
	float LightCoverSearchRadius = 900.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light Cover (Hafif Siper)", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Light Cover Min Move Distance (Hafif Siper Minimum Hareket Mesafesi)"))
	float LightCoverMinMoveDistance = 350.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light Cover (Hafif Siper)", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Light Cover Expose Distance Min Cm (Hafif Siperde Minimum Çıkış Mesafesi)"))
	float LightCoverExposeDistanceMinCm = 110.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light Cover (Hafif Siper)", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Light Cover Expose Distance Max Cm (Hafif Siperde Maksimum Çıkış Mesafesi)"))
	float LightCoverExposeDistanceMaxCm = 220.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light Cover (Hafif Siper)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Light Cover Hide Duration Min Seconds (Hafif Siperde Minimum Gizlenme Süresi)"))
	float LightCoverHideDurationMinSeconds = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light Cover (Hafif Siper)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Light Cover Hide Duration Max Seconds (Hafif Siperde Maksimum Gizlenme Süresi)"))
	float LightCoverHideDurationMaxSeconds = 1.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light Cover (Hafif Siper)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Light Cover Expose Duration Min Seconds (Hafif Siperde Minimum Ateş Süresi)"))
	float LightCoverExposeDurationMinSeconds = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light Cover (Hafif Siper)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Light Cover Expose Duration Max Seconds (Hafif Siperde Maksimum Ateş Süresi)"))
	float LightCoverExposeDurationMaxSeconds = 1.75f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light Cover (Hafif Siper)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Light Cover Reuse Cooldown Min Seconds (Hafif Siper Minimum Tekrar Bekleme Süresi)"))
	float LightCoverReuseCooldownMinSeconds = 1.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light Cover (Hafif Siper)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Light Cover Reuse Cooldown Max Seconds (Hafif Siper Maksimum Tekrar Bekleme Süresi)"))
	float LightCoverReuseCooldownMaxSeconds = 3.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light Cover (Hafif Siper)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Light Cover Forced Duration Seconds (Hasar Sonrasi Hafif Siper Suresi)"))
	float LightCoverForcedDurationSeconds = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light Cover|Exposed Combat", meta = (DisplayName = "Use Exposed Combat Cover"))
	bool bUseExposedCombatCover = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light Cover|Exposed Combat", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Exposed Combat Cover Delay Min Seconds"))
	float ExposedCombatCoverDelayMinSeconds = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light Cover|Exposed Combat", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Exposed Combat Cover Delay Max Seconds"))
	float ExposedCombatCoverDelayMaxSeconds = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light Cover|Exposed Combat", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Exposed Combat Cover Duration Seconds"))
	float ExposedCombatCoverDurationSeconds = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug (Hata Ayıklama)", meta = (DisplayName = "Log Investigation Debug (Araştırma Debug Logu)"))
	bool bLogInvestigationDebug = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat Status Widget")
	bool bEnableCombatStatusWidget = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat Status Widget", meta = (EditCondition = "bEnableCombatStatusWidget"))
	TSubclassOf<UUserWidget> CombatStatusWidgetClass = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat Status Widget", meta = (EditCondition = "bEnableCombatStatusWidget", DisplayName = "Widget Head Offset"))
	FVector CombatStatusWidgetOffset = FVector(0.0f, 0.0f, 220.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat Status Widget", meta = (EditCondition = "bEnableCombatStatusWidget", ClampMin = "1.0"))
	FVector2D CombatStatusWidgetDrawSize = FVector2D(48.0f, 48.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat Status Widget", meta = (EditCondition = "bEnableCombatStatusWidget"))
	bool bCombatStatusWidgetDrawAtDesiredSize = true;

private:
	struct FVisualHandoffHiddenMeshState
	{
		TWeakObjectPtr<UMeshComponent> MeshComponent;
		bool bWasVisible = false;
		bool bWasHiddenInGame = false;
	};

	TWeakObjectPtr<AActor> CombatTargetActor;
	TWeakObjectPtr<AMassGASPNPCCharacter> VisualHandoffSourceMassActor;
	TWeakObjectPtr<AActor> PendingWarningTargetActor;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat Status", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UWidgetComponent> CombatStatusWidgetComponent = nullptr;
	FTimerHandle SemiAutoFireReleaseTimerHandle;
	FTimerHandle DeathDespawnTimerHandle;
	UPROPERTY(Transient)
	FCombatNPCVisualHandoffData PendingVisualHandoffData;
	UPROPERTY(Transient)
	TArray<TObjectPtr<USkeletalMeshComponent>> VisualHandoffSkeletalMeshComponents;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> VisualHandoffStaticMeshComponents;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UGroomComponent>> VisualHandoffGroomComponents;
	UPROPERTY(Transient)
	bool bHasPendingVisualHandoff = false;
	UPROPERTY(Transient)
	bool bVisualHandoffApplied = false;
	UPROPERTY(Transient)
	bool bBaseMeshHiddenByVisualHandoff = false;
	TArray<FVisualHandoffHiddenMeshState> VisualHandoffHiddenMeshStates;
	bool bDeathDespawnScheduled = false;
	bool bCombatDeathCleanupApplied = false;
	float PendingWarningStandDownSeconds = 0.0f;
	bool bPendingWeaponDrawnWarning = false;
	bool bPendingWarningReturnToMass = true;
	bool bPassivePoliceCleanupLocomotionActive = false;
	bool bPassivePoliceCleanupHasMoveTarget = false;
	float PassivePoliceCleanupLocomotionLastUpdateTime = -1000.0f;
	FVector PassivePoliceCleanupLocomotionTarget = FVector::ZeroVector;
	ECombatNPCStatusIndicatorState CombatStatusIndicatorState = ECombatNPCStatusIndicatorState::Hidden;
	UPROPERTY(Transient)
	TArray<TSoftObjectPtr<USoundBase>> PoliceDismountCommandVoiceLineSounds;
	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> PoliceDismountCommandVoiceTarget;
	UPROPERTY(Transient)
	TWeakObjectPtr<UAudioComponent> PoliceDismountCommandVoiceLineAudioComponent;
	bool bPoliceDismountCommandVoiceLinesEnabled = false;
	float PoliceDismountCommandInitialMinDelaySeconds = 0.25f;
	float PoliceDismountCommandInitialMaxDelaySeconds = 1.25f;
	float PoliceDismountCommandRepeatMinDelaySeconds = 4.0f;
	float PoliceDismountCommandRepeatMaxDelaySeconds = 9.0f;
	float PoliceDismountCommandGlobalMinGapSeconds = 0.65f;
	float PoliceDismountCommandMaxAudibleDistance = 5500.0f;
	float PoliceDismountCommandVolumeMultiplier = 1.0f;
	float PoliceDismountCommandPitchMultiplier = 1.0f;
	float NextPoliceDismountCommandVoiceLineTimeSeconds = -1.0f;

	const UCombatNPCRoleProfileDataAsset* GetResolvedCombatRoleProfile() const;
	ECombatNPCFireDiscipline ResolveCombatFireDisciplineFromProfileOrDefault() const;
	bool ShouldFireDisciplineOverrideWeaponFireMode() const;
	EWeaponState GetResolvedCombatWeaponState() const;
	int32 GetResolvedPreferredCombatWeaponSlotIndex() const;
	float GetResolvedCombatFacingInterpSpeedDegrees() const;
	float GetResolvedCombatAimPitchInterpSpeedDegrees() const;
	void ApplyCombatFacingMovementLock(bool bEnable);
	void ApplyPassivePoliceCleanupLocomotion(float DeltaSeconds);
	void UpdatePoliceDismountCommandVoiceLines(float CurrentTimeSeconds);
	void ScheduleNextPoliceDismountCommandVoiceLine(float CurrentTimeSeconds, bool bInitial);
	void StopPoliceDismountCommandVoiceLine(FName Reason);
	USoundBase* ResolveRandomPoliceDismountCommandVoiceLine() const;
	bool IsPoliceDismountCommandVoiceAudioRelevant() const;
	void RefreshCombatPresentation();
	void UpdateCombatFacing(float DeltaSeconds);
	void HandleCombatDeathState();
	void ReleaseSemiAutoCombatFire();
	void ApplyPendingWeaponDrawnWarning();
	void ApplyCombatStatusWidgetSettings();
	void RefreshCombatStatusIndicator();
	void ScheduleDeathDespawn();
	void HandleDeathDespawn();
	void RetireMassSourceAfterCombatReplacementEnded();
	bool SelectWeaponSlotForCombat();
	bool ShouldPreserveMeshComponentDuringVisualHandoff(const UMeshComponent* MeshComponent) const;
	void HideExistingMeshComponentsForVisualHandoff();
	void RestoreExistingMeshComponentsHiddenForVisualHandoff();
	void PrepareVisualHandoffForCombatDeath();
	void SuppressVisualHandoffSourceActor(const FCombatNPCVisualHandoffData& HandoffData) const;
};
