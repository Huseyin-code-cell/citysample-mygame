#pragma once

#include "CoreMinimal.h"
#include "MyGame/Crowd/CrowdReactionTrait.h"
#include "MyGame/Npc/Mass/NPCMassBehaviorTypes.h"
#include "Crowd/CrowdCharacterDefinition.h"
#include "GameFramework/Character.h"
#include "GameplayTagContainer.h"
#include "Interfaces/GASPAnimationStateProvider.h"
#include "Interfaces/GASPHeldObjectInterface.h"
#include "IMassCrowdActor.h"
#include "MassActorPoolableInterface.h"
#include "MassEntityHandle.h"
#include "MyGame/AI/Brain/NPCBrainTypes.h"
#include "MyGame/Npc/Combat/CombatNPCVisualHandoffData.h"
#include "Types/StructTypes.h"
#include "Types/TagTypes.h"
#include "MassGASPNPCCharacter.generated.h"

class AActor;
class AController;
class ACombatNPCCharacter;
class APawn;
class UChooserTable;
class UAnimInstance;
class UAnimMontage;
class UAnimSequenceBase;
class UCrowdCharacterDataAsset;
class UGroomComponent;
class UIKRetargeter;
class AMoneyDropActor;
class UNPCBehaviorProfileDataAsset;
class UNPCOutfitComponent;
class UNPCOutfitSetDataAsset;
class UNPCModularAppearanceDataAsset;
class UNPCVisualProfileDataAsset;
class UNPCVisualSpawnSetDataAsset;
class UNiagaraComponent;
class UMassAgentComponent;
class UMeshComponent;
class UNiagaraSystem;
class UPhysicsAsset;
class UPrimitiveComponent;
class USceneComponent;
class USkeletalMesh;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class USoundBase;
enum class ECrowdMeshSlots : uint8;
struct FMassEntityManager;
struct FNPCVisualSpawnSetEntry;
struct FNPCResolvedModularAppearance;
struct FNPCResolvedModularSkeletalMeshSlot;
struct FNPCResolvedModularStaticMeshSlot;

UCLASS(Blueprintable)
class CITYSAMPLE_API AMassGASPNPCCharacter
	: public ACharacter
	, public IMassCrowdActorInterface
	, public IMassActorPoolableInterface
	, public IGASPAnimationStateProvider
	, public IGASPHeldObjectInterface
{
	GENERATED_BODY()

public:
	AMassGASPNPCCharacter(const FObjectInitializer& ObjectInitializer);

	virtual void OnGetOrSpawn(FMassEntityManager* EntityManager, const FMassEntityHandle MassAgent) override;
	virtual void SetAdditionalMeshOffset(float Offset) override;

	virtual bool CanBePooled_Implementation() override;
	virtual void PrepareForPooling_Implementation() override;
	virtual void PrepareForGame_Implementation() override;

	virtual FGASPAnimationStateData GetGASPAnimationState_Implementation() const override;
	virtual UMeshComponent* GetHeldObject_Implementation() override;

	UFUNCTION(BlueprintCallable, Category = "NPC|GASP")
	void SetGASPOverlayMode(FGameplayTag NewOverlayMode, bool bForceLinkedLayers = false);

	UFUNCTION(BlueprintCallable, Category = "NPC|GASP")
	void SetGASPPoseMode(FGameplayTag NewPoseMode, bool bForceLinkedLayers = false);

	UFUNCTION(BlueprintCallable, Category = "NPC|GASP")
	void SetGASPLocomotionAction(FGameplayTag NewLocomotionAction);

	UFUNCTION(BlueprintCallable, Category = "NPC|GASP")
	void SetGASPInjured(bool bNewInjured);

	UFUNCTION(BlueprintCallable, Category = "NPC|GASP")
	void SetGASPDead(bool bNewDead);

	UFUNCTION(BlueprintCallable, Category = "NPC|GASP")
	void SetHeldObjectVisible(bool bNewVisible);

	UFUNCTION(BlueprintCallable, Category = "NPC|Crowd Wardrobe")
	void BuildCrowdWardrobe();

	UFUNCTION(BlueprintCallable, Category = "NPC|Crowd Wardrobe")
	void BuildCrowdWardrobeFromDefinition(const FCrowdCharacterDefinition& CharacterDefinition);

	UFUNCTION(BlueprintCallable, Category = "NPC|Crowd Wardrobe")
	USkeletalMeshComponent* GetCrowdWardrobeMeshComponentForSlot(ECrowdMeshSlots MeshSlot) const;

	UFUNCTION(BlueprintCallable, Category = "NPC|Profiles")
	void ApplySpawnProfileSelection(bool bRebuildCrowdWardrobe = true);

	UFUNCTION(BlueprintPure, Category = "NPC|Health")
	float GetCurrentHealth() const { return CurrentHealth; }

	UFUNCTION(BlueprintPure, Category = "NPC|Health")
	float GetMaxHealth() const { return MaxHealth; }

	UFUNCTION(BlueprintPure, Category = "NPC|Health")
	float GetHealthPercent() const;

	UFUNCTION(BlueprintPure, Category = "NPC|Health")
	bool IsDead() const { return bIsDead; }

	UFUNCTION(BlueprintPure, Category = "NPC|Behavior")
	bool IsLawEnforcement() const { return bIsLawEnforcement; }

	bool ApplyVehicleImpactDamage(
		float DamageAmount,
		const FHitResult& ImpactHit,
		const FVector& ImpactVelocityChange,
		AController* EventInstigator,
		AActor* DamageCauser,
		bool bForceRagdoll,
		bool bForceFatal,
		float RagdollRecoveryDelaySeconds);

	UCrowdCharacterDataAsset* GetCrowdCharacterDataAsset() const { return CrowdCharacterData.Get(); }

	const FCrowdCharacterOptions& GetCrowdWardrobeOptions() const { return CrowdWardrobeOptions; }

	UFUNCTION(BlueprintPure, Category = "NPC|Profiles")
	UNPCVisualProfileDataAsset* GetActiveVisualProfile() const { return ActiveVisualProfileAsset.Get(); }

	UFUNCTION(BlueprintPure, Category = "NPC|Profiles")
	ENPCVisualMode GetActiveVisualMode() const { return ActiveVisualMode; }

	UFUNCTION(BlueprintPure, Category = "NPC|Profiles")
	UNPCOutfitSetDataAsset* GetActiveOutfitSet() const { return ActiveOutfitSetAsset.Get(); }

	UFUNCTION(BlueprintPure, Category = "NPC|Profiles")
	UNPCBehaviorProfileDataAsset* GetActiveBehaviorProfile() const { return ActiveBehaviorProfileAsset.Get(); }

	UFUNCTION(BlueprintCallable, Category = "NPC|Combat Handoff")
	bool BuildCombatVisualHandoff(
		FCombatNPCVisualHandoffData& OutHandoffData,
		bool bHideSourceAfterApply = true) const;

	UFUNCTION(BlueprintCallable, Category = "NPC|Combat Handoff")
	ACombatNPCCharacter* SpawnCombatReplacement(
		TSubclassOf<ACombatNPCCharacter> CombatNPCClass,
		AActor* InitialCombatTarget,
		bool bHideSourceAfterSpawn = true,
		bool bRetireMassAfterSpawn = true,
		bool bStartAsWeaponDrawnWarning = false,
		float WarningStandDownSeconds = 0.0f);

	UFUNCTION(BlueprintCallable, Category = "NPC|Combat Handoff")
	ACombatNPCCharacter* SpawnConfiguredCombatReplacement(
		AActor* InitialCombatTarget,
		bool bHideSourceAfterSpawn = true,
		bool bRetireMassAfterSpawn = true,
		bool bStartAsWeaponDrawnWarning = false,
		float WarningStandDownSeconds = 0.0f);

	UFUNCTION(BlueprintCallable, Category = "NPC|Combat Handoff")
	bool ResumeFromCombatWarningStandDown(const FTransform& ResumeTransform);
	bool ResumeFromCombatWarningStandDownWithVisualState(
		const FTransform& ResumeTransform,
		const FCombatNPCVisualHandoffData& SourceVisualHandoff);

	UFUNCTION(BlueprintCallable, Category = "NPC|Combat Handoff")
	bool FindCombatReturnMassLocation(
		const FVector& SearchLocation,
		float SearchRadius,
		FVector& OutReturnLocation) const;

	UFUNCTION(BlueprintCallable, Category = "NPC|Combat Handoff")
	void RetireSourceAfterCombatReplacementEnded();

	UFUNCTION(BlueprintCallable, Category = "NPC|Combat Handoff")
	void CommitCombatWarningEscalation(ACombatNPCCharacter* CombatReplacement);

	UFUNCTION(BlueprintCallable, Category = "NPC|AI")
	void ReportThreatStimulus(ENPCThreatStimulusType StimulusType, FVector Location, AActor* SourceActor, float Strength = 1.0f);

	UFUNCTION(BlueprintCallable, Category = "NPC|AI")
	bool ClearThreatStimulus(ENPCThreatStimulusType StimulusType, AActor* SourceActor, FVector Location);

	FMassEntityHandle GetMassEntityHandle() const { return MassEntityHandle; }

protected:
	virtual float TakeDamage(
		float DamageAmount,
		struct FDamageEvent const& DamageEvent,
		class AController* EventInstigator,
		AActor* DamageCauser) override;

	virtual void Tick(float DeltaSeconds) override;
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void LoadGASPDefaultAssets();
	void ApplyGASPPresentationDefaults();
	void ApplyGASPMeshRelativeTransform();
	void RefreshGASPLinkedLayers(bool bForceLinkedLayers = false);
	void LinkGASPAnimInstance(const UChooserTable* DataTable, FGameplayTag OldState, FGameplayTag NewState);
	void ResolveSpawnProfileSelection();
	void LoadCrowdWardrobeDefaultAssets();
	void ApplyCrowdWardrobeRelativeTransform();
	bool TryBuildCrowdWardrobeFromMassVisualization();
	void BuildOutfitSetAppearance();
	void BuildModularAppearance();
	void ClearOutfitSetAppearance();
	void ClearModularAppearance();
	void ClearCrowdWardrobeAppearance();
	void RefreshCrowdWardrobeOptionsFromProfile();
	void ApplyBehaviorProfile(bool bSignalStateTree);
	void LoadDefaultReactionAnimations();
	void HandleReactionAnimationStateChanged(
		ENPCMassBehaviorState PreviousState,
		ENPCMassBehaviorState NewState,
		ECrowdResolvedReaction PreviousDesiredReaction,
		ECrowdResolvedReaction NewDesiredReaction);
	void TriggerReactionAnimationForMassState(
		ENPCMassBehaviorState RequestedState,
		ECrowdResolvedReaction RequestedReaction,
		bool bForceReplay = false);
	bool ShouldUseRootMotionForReaction(ENPCMassBehaviorState RequestedState, ECrowdResolvedReaction RequestedReaction) const;
	bool TryResolveThreatFacingRotation(FRotator& OutFacingRotation) const;
	bool TryStartBackAwayThreatFacing(float CurrentTimeSeconds);
	void UpdatePendingBackAwayThreatFacing(float DeltaSeconds);
	void ClearPendingBackAwayThreatFacing();
	bool TryConsumeWeaponDrawnThreatAfterReaction(float ReactionStartTimeSeconds);
	bool ShouldSpawnCombatReplacementForThreat(ENPCThreatStimulusType StimulusType, AActor* SourceActor) const;
	ACombatNPCCharacter* TrySpawnConfiguredCombatReplacementForThreat(ENPCThreatStimulusType StimulusType, AActor* SourceActor);
	void ResumeFromCombatWarningStandDownDeferred(FTransform ResumeTransform, FCombatNPCVisualHandoffData SourceVisualHandoff);
	void RestoreCombatWarningVisualState(const FCombatNPCVisualHandoffData& SourceVisualHandoff);
	void RetireMassEntityAfterCombatReplacement();
	void PlayReactionAnimationFromSet(
		const TArray<TObjectPtr<UAnimSequenceBase>>& AnimationSet,
		ENPCMassBehaviorState RequestedState,
		ECrowdResolvedReaction RequestedReaction,
		float PlayRate,
		float MaxDurationSeconds,
		bool bLooping);
	void StopActiveReactionAnimation(float BlendOutTime = 0.2f);
	void RestoreReactionRootMotionMode();
	void HandleReactionAnimationFinished();
	void LockMovementForReaction(bool bHoldUntilStateExit, float UnlockDelaySeconds, bool bDisableCharacterMovement);
	void UnlockMovementAfterReaction();
	void HandleReactionMovementUnlockTimerElapsed();
	bool FreezeMassMovementForReaction();
	void ReleaseMassMovementAfterReaction();
	UAnimInstance* GetReactionAnimInstance() const;
	void UpdateCrowdWardrobeMeshes(const FCrowdCharacterDefinition& CharacterDefinition);
	void UpdateCrowdWardrobeGrooms(const FCrowdCharacterDefinition& CharacterDefinition);
	void UpdateCrowdWardrobeMaterials(const FCrowdCharacterDefinition& CharacterDefinition) const;
	void UpdateCrowdWardrobeGroomMaterials(const FCrowdCharacterDefinition& CharacterDefinition) const;
	void UpdateCrowdWardrobeAnimationMode();
	void ApplyCrowdWardrobeLODPolicy() const;
	void ApplyCrowdFaceAnimationPolicy(USkeletalMeshComponent* MeshComponent) const;
	void ApplyCrowdWardrobeComponentPerformanceDefaults(USkeletalMeshComponent* MeshComponent) const;
	void ApplyCrowdWardrobePerformanceDefaults() const;
	void RefreshCrowdWardrobePerformanceBudget(bool bForce = false);
	void ApplyCrowdWardrobeShadowState(bool bEnableShadows);
	void UpdateCrowdWardrobeVisibilityState();
	void SetCrowdWardrobeRagdollPoseSync(bool bEnable);
	void SetCrowdWardrobeVisible(bool bNewVisible);
	void UpdateModularAppearanceAnimationMode();
	void SetOutfitSetAppearanceVisible(bool bNewVisible);
	void SetModularAppearanceVisible(bool bNewVisible);
	void UpdateCrowdWardrobeSkeletalMesh(USkeletalMeshComponent* MeshComponent, TSoftObjectPtr<USkeletalMesh> SoftSkeletalMeshPtr) const;
	bool ShouldUseVisualProfileCrowdAppearance() const;
	bool ShouldRandomizeCrowdWardrobeBuild() const;
	bool HasOutfitSetAppearanceConfigured() const;
	bool HasModularAppearanceConfigured() const;
	bool ShouldShowCrowdWardrobe() const;
	bool ShouldShowOutfitSetAppearance() const;
	bool ShouldShowModularAppearance() const;
	int32 GetCrowdWardrobeRandomSeed() const;
	UNPCOutfitSetDataAsset* GetResolvedOutfitSet() const;
	const UNPCVisualProfileDataAsset* GetResolvedVisualProfile() const;
	const UNPCBehaviorProfileDataAsset* GetResolvedBehaviorProfile() const;
	const FNPCVisualSpawnSetEntry* ResolveVisualSpawnSetEntry() const;
	const UNPCModularAppearanceDataAsset* GetModularAppearanceData() const;
	TSubclassOf<UAnimInstance> ResolveModularAppearanceAnimClass() const;
	TSubclassOf<UAnimInstance> ResolveModularAppearanceHeadAnimClass() const;
	UIKRetargeter* ResolveModularAppearanceRetargeter() const;
	void ApplyModularSkeletalMeshSlot(
		USkeletalMeshComponent* MeshComponent,
		const FNPCResolvedModularSkeletalMeshSlot& ResolvedSlot,
		USceneComponent* AttachParentComponent) const;
	void ApplyModularStaticMeshSlot(
		UStaticMeshComponent* MeshComponent,
		const FNPCResolvedModularStaticMeshSlot& ResolvedSlot,
		USceneComponent* AttachParentComponent) const;
	UGroomComponent* GetCrowdWardrobeGroomComponentForSlot(ECrowdHairSlots HairSlot) const;
	bool TryGetMassEntityManager(FMassEntityManager*& OutEntityManager) const;
	void RefreshCachedMassBehaviorState();
	void ResolveMassMovementSample(FVector& OutVelocity, FVector& OutAcceleration) const;
	void RefreshGASPAnimationDrivingState(float DeltaSeconds);
	void BuildGASPAnimationDrivingState(float DeltaSeconds, FVector& InOutVelocity, FVector& InOutAcceleration, FTransform& OutActorTransform);
	void RefreshCrowdPassReactState(float DeltaSeconds);
	void ResetCrowdPassReactState();
	bool ShouldEvaluateCrowdPassReact() const;
	APawn* ResolveCrowdPassReactTargetPawn() const;
	void SyncCharacterMovementVelocity(const FVector& SampleVelocity) const;
	void ApplyInjuredMovementState();
	void RefreshInjuredBloodVFX();
	bool ShouldRunInjuredBloodVFX() const;
	bool IsAnyLocalViewerWithinDistance(float Distance) const;
	void StartInjuredBloodVFX();
	void StopInjuredBloodVFX(bool bImmediate);
	bool IsHeadshotDamageEvent(const FDamageEvent& DamageEvent) const;
	bool TryResolveHeadshotRegion(FVector& OutCenter, float& OutRadius) const;
	bool TryResolveHeadshotGroundLocation(const FVector& HeadshotLocation, FVector& OutGroundLocation, FVector& OutGroundNormal) const;
	void ApplyFatalHeadshotPresentation(const FDamageEvent& DamageEvent);
	void ResetFatalHeadshotPresentation();
	void RefreshFatalHeadshotVisibilityState();
	FName ResolveHeadshotBleedAttachBoneName() const;
	void StartHeadshotBleedVFX();
	void StopHeadshotBleedVFX(bool bImmediate);
	FGameplayTag ResolveGASPGait(float Speed2D) const;
	FGameplayTag ResolveGASPOverlayMode() const;
	FGameplayTag ResolveGASPPoseMode() const;
	FGameplayTag ResolveGASPRotationMode() const;
	bool IsMassStateFlee() const;
	bool IsMassStateDead() const;
	bool IsMassStateSurrender() const;
	void StopMovementForDeath();
	void DisableDeathCollision();
	void ConfigureDamageCollision();
	void ScheduleDeathDespawn();
	void HandleDeathDespawnTimerElapsed();
	void HandleDeathDespawnMeshHideTimerElapsed();
	void ActivateDeathDespawnNiagara();
	UFUNCTION()
	void HandleDeathDespawnNiagaraFinished(UNiagaraComponent* FinishedComponent);
	void TryFinalizeMassDeath();
	void SpawnDeathDrop();
	void CacheDeathDespawnImpactData(const FDamageEvent* DamageEvent);
	void ResetDeathDespawnImpactData();
	void SpawnBloodEffectsFromDamageEvent(const FDamageEvent& DamageEvent) const;
	void ClearLifecycleTimers();
	bool StartDeathDespawnSurfaceDissolve();
	bool StartDeathDespawnDissolve();
	UNiagaraComponent* SpawnDeathDespawnDissolveSystemForBounds(
		UWorld* World,
		const FBoxSphereBounds& Bounds,
		const FVector& BoundsPadding,
		const FVector& Velocity);
	void FinalizeDeathDespawn();
	void ResetDeathDespawnDissolveState();
	void SetDeathDespawnSourceVisible(bool bVisible);
	void SetDeathDespawnCustomDepthEnabled(bool bEnabled, int32 StencilValue);
	void CollectDeathDespawnSkeletalMeshComponents(TArray<USkeletalMeshComponent*>& OutComponents) const;
	void CollectDeathDespawnPrimitiveComponents(TArray<UPrimitiveComponent*>& OutComponents) const;
	void ApplyDeathImpulse(const FDamageEvent* DamageEvent, float KillingDamage);
	bool StartDeathRagdoll(const FDamageEvent* DamageEvent = nullptr, float KillingDamage = 0.0f);
	void RefreshDeathRagdoll(float DeltaSeconds);
	FVector TraceDeathRagdollGround(bool& bOutGrounded) const;
	void ConstrainDeathRagdollSpeed() const;
	void ResetDeathRagdoll();
	void LoadDefaultVehicleImpactGetUpMontages();
	UAnimMontage* SelectVehicleImpactGetUpMontage(bool bRagdollFacingUpward) const;
	void ApplyVehicleImpactVelocityChange(const FVector& ImpactVelocityChange);
	bool StopVehicleImpactRagdoll();
	void RecoverFromVehicleImpactRagdoll();
	void Die(const FDamageEvent* DamageEvent = nullptr, float KillingDamage = 0.0f);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Mass")
	TObjectPtr<UMassAgentComponent> MassAgentComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|GASP")
	TObjectPtr<USkeletalMeshComponent> HeldObjectMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe")
	TObjectPtr<USkeletalMeshComponent> CrowdBaseMeshComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe")
	TArray<TObjectPtr<USkeletalMeshComponent>> CrowdWardrobeMeshes;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe")
	TArray<TObjectPtr<UGroomComponent>> CrowdWardrobeGroomComponents;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe")
	TObjectPtr<UStaticMeshComponent> CrowdAccessoryMeshComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Outfit")
	TObjectPtr<UNPCOutfitComponent> OutfitComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Modular Appearance")
	TObjectPtr<USkeletalMeshComponent> ModularBaseMeshComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Modular Appearance")
	TObjectPtr<USkeletalMeshComponent> ModularHeadMeshComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Modular Appearance")
	TObjectPtr<USkeletalMeshComponent> ModularTopMeshComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Modular Appearance")
	TObjectPtr<USkeletalMeshComponent> ModularBottomMeshComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Modular Appearance")
	TObjectPtr<USkeletalMeshComponent> ModularShoesMeshComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Modular Appearance")
	TObjectPtr<USkeletalMeshComponent> ModularGlovesMeshComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Modular Appearance")
	TObjectPtr<USkeletalMeshComponent> ModularChestMeshComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Modular Appearance")
	TObjectPtr<UStaticMeshComponent> ModularHeadAccessoryComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Modular Appearance")
	TObjectPtr<UStaticMeshComponent> ModularFaceAccessoryComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Modular Appearance")
	TObjectPtr<UStaticMeshComponent> ModularBackAccessoryComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Modular Appearance")
	TObjectPtr<UStaticMeshComponent> ModularRightHandAccessoryComponent = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Assets")
	bool bUseDefaultGASPMesh = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Assets")
	bool bApplyGASPCharacterMeshOffset = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Assets")
	bool bOverridePhysicsAssetWithGASP = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Assets")
	TObjectPtr<USkeletalMesh> GASPSkeletalMesh = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Assets")
	TObjectPtr<UPhysicsAsset> GASPPhysicsAsset = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Assets")
	TSubclassOf<UAnimInstance> GASPAnimClass = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Assets")
	TSubclassOf<UAnimInstance> GASPPostProcessAnimClass = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Assets")
	TObjectPtr<UChooserTable> OverlayTable = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Assets")
	TObjectPtr<UChooserTable> PosesTable = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|GASP|State")
	FGameplayTag OverlayMode = OverlayModeTags::Default;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|GASP|State")
	FGameplayTag PoseMode = PoseModeTags::Masculine;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|GASP|State")
	bool bAutoMapCrowdGenderToGASPPoseMode = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|GASP|State")
	FGameplayTag PoseModeForSkeletonA = PoseModeTags::Masculine;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|GASP|State")
	FGameplayTag PoseModeForSkeletonB = PoseModeTags::Feminine;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|GASP|State")
	FGameplayTag RotationMode = RotationTags::OrientToMovement;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|GASP|State")
	FGameplayTag StanceMode = StanceTags::Standing;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|GASP|State")
	FGameplayTag LocomotionAction = FGameplayTag::EmptyTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|GASP|State")
	bool bMapMassStateToGASPOverlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|GASP|State")
	bool bUseHandsTiedOverlayForSurrender = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|GASP|State")
	bool bUseStrafeForWeaponOverlay = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Tuning", meta = (ClampMin = "0.0"))
	float IdleSpeedThreshold = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Tuning", meta = (ClampMin = "0.0"))
	float RunSpeedThreshold = 260.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Stabilization")
	bool bOverrideGASPActorTransformFromMovement = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Stabilization")
	bool bProjectVelocityToGASPFacing = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Stabilization")
	bool bOverrideGASPTrajectoryFromMovement = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Stabilization")
	bool bSyncCharacterMovementVelocityForGASP = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Stabilization")
	bool bAlwaysTickHiddenGASPDriver = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Stabilization", meta = (ClampMin = "0.0"))
	float AnimationFacingMinSpeed = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Stabilization", meta = (ClampMin = "0.0"))
	float AnimationFacingInterpSpeed = 18.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Pass React")
	bool bEnableCrowdPassReact = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Pass React")
	bool bInvertCrowdPassReactSide = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Pass React", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float CrowdPassReactActivationDistance = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Pass React", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float CrowdPassReactReleaseDistance = 155.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Pass React", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CrowdPassReactMinSideDot = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Pass React", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CrowdPassReactMaxForwardDot = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Pass React", meta = (ClampMin = "0.0", ForceUnits = "cm/s"))
	float CrowdPassReactMinMotionSpeed = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Pass React", meta = (ClampMin = "0.0"))
	float CrowdPassReactHoldSeconds = 0.16f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Pass React", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CrowdPassReactMinBlendMagnitude = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Pass React", meta = (ClampMin = "0.0"))
	float CrowdPassReactAlphaInterpSpeed = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Pass React", meta = (ClampMin = "0.0"))
	float CrowdPassReactSideInterpSpeed = 14.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Health", meta = (ClampMin = "0.0"))
	float MaxHealth = 100.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Health")
	float CurrentHealth = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Health", meta = (ClampMin = "0.0"))
	float InjuredHealthThreshold = 50.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Health|Injured Movement", meta = (ClampMin = "0.0", ForceUnits = "cm/s"))
	float HealthyMaxWalkSpeed = 650.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Health|Injured Movement", meta = (ClampMin = "0.0", ForceUnits = "cm/s"))
	float InjuredMaxWalkSpeed = 360.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Health|Injured Movement", meta = (ClampMin = "0.0", ForceUnits = "cm/s^2"))
	float HealthyMaxAcceleration = 250.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Health|Injured Movement", meta = (ClampMin = "0.0", ForceUnits = "cm/s^2"))
	float InjuredMaxAcceleration = 160.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Death", meta = (ClampMin = "0.0"))
	float DeathDespawnDelaySeconds = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Death")
	TObjectPtr<UNiagaraSystem> DeathDespawnVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Death")
	bool bUseSurfaceDeathDissolve = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Death")
	TObjectPtr<UNiagaraSystem> DeathDespawnSurfaceVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Death", meta = (ClampMin = "1", ClampMax = "255"))
	int32 DeathDespawnStencilValue = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Death")
	FVector DeathDespawnBoundsPadding = FVector(30.0f, 30.0f, 40.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Drop")
	TSubclassOf<AMoneyDropActor> DeathDropActorClass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Drop")
	bool bHasSpawnedDeathDrop = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|VFX")
	TObjectPtr<UNiagaraSystem> BloodImpactVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|VFX")
	TObjectPtr<UNiagaraSystem> BloodGroundVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|VFX")
	float BloodGroundOffsetZ = 85.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|VFX|Injured")
	TObjectPtr<UNiagaraSystem> InjuredBloodVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|VFX|Injured")
	FName InjuredBloodVFXAttachSocket = TEXT("spine_03");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|VFX|Injured")
	FVector InjuredBloodVFXRelativeLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|VFX|Injured")
	FRotator InjuredBloodVFXRelativeRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|VFX|Injured", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float InjuredBloodVFXCullDistance = 4500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Headshot")
	bool bEnableFatalHeadshotHide = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Headshot|Debug")
	bool bDebugHeadshotDetection = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Headshot", meta = (ClampMin = "0.0"))
	float HeadshotDamageMultiplier = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Headshot")
	TObjectPtr<UNiagaraSystem> HeadshotImpactVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Headshot")
	TObjectPtr<UNiagaraSystem> HeadshotBleedVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Headshot")
	TObjectPtr<UNiagaraSystem> HeadshotGroundVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Headshot")
	TObjectPtr<USoundBase> HeadshotSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Headshot|Audio", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float HeadshotSoundAttenuationInnerRadius = 150.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Headshot|Audio", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float HeadshotSoundAttenuationOuterRadius = 3500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Headshot")
	FName HeadshotDriverBoneName = TEXT("head");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Headshot")
	FName HeadshotBleedAttachBoneName = TEXT("neck_01");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Headshot")
	FName HeadshotBleedFallbackBoneName = TEXT("head");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Headshot", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HeadshotWardrobeBoundsRadiusScale = 0.72f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Headshot", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float HeadshotFallbackRadius = 18.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Headshot", meta = (ClampMin = "0.1"))
	float HeadshotCapsuleHorizontalRadiusScale = 1.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Headshot")
	FVector HeadshotBleedRelativeLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Headshot")
	FRotator HeadshotBleedRelativeRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Headshot", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float HeadshotGroundTraceDistance = 600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Headshot", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float HeadshotGroundTraceStartHeight = 40.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Ragdoll")
	bool bLimitInitialDeathRagdollSpeed = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Ragdoll")
	TObjectPtr<UAnimMontage> VehicleImpactGetUpMontageFront = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Ragdoll")
	TObjectPtr<UAnimMontage> VehicleImpactGetUpMontageBack = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe")
	bool bUseCrowdWardrobe = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Profiles")
	TObjectPtr<UNPCVisualSpawnSetDataAsset> VisualSpawnSetAsset = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Profiles")
	TObjectPtr<UNPCOutfitSetDataAsset> ForcedOutfitSetAsset = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deprecated", meta = (DeprecatedProperty, DeprecationMessage = "Use VisualSpawnSet entry VisualMode + OutfitSet or ForcedOutfitSetAsset."))
	TObjectPtr<UNPCVisualProfileDataAsset> ForcedVisualProfileAsset = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Profiles")
	TObjectPtr<UNPCBehaviorProfileDataAsset> DefaultBehaviorProfileAsset = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Profiles")
	TObjectPtr<UNPCBehaviorProfileDataAsset> ForcedBehaviorProfileAsset = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Reaction|Animation")
	bool bEnableReactionAnimations = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Reaction|Animation")
	TArray<TObjectPtr<UAnimSequenceBase>> AlertReactionAnimations;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Reaction|Animation")
	TArray<TObjectPtr<UAnimSequenceBase>> BackAwayReactionAnimations;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Reaction|Animation")
	TArray<TObjectPtr<UAnimSequenceBase>> FleeReactionAnimations;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Reaction|Animation")
	TArray<TObjectPtr<UAnimSequenceBase>> SurrenderReactionAnimations;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Reaction|Animation")
	FName ReactionAnimationSlotName = TEXT("DefaultSlot");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Reaction|Animation", meta = (ClampMin = "0.0"))
	float ReactionAnimationBlendInTime = 0.12f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Reaction|Animation", meta = (ClampMin = "0.0"))
	float ReactionAnimationBlendOutTime = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Reaction|Animation", meta = (ClampMin = "0.01"))
	float BackAwayReactionPlayRate = 1.05f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Reaction|Animation|BackAway")
	bool bUseRootMotionForBackAwayReaction = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Reaction|Animation|BackAway")
	bool bFaceThreatBeforeBackAwayReaction = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Reaction|Animation|BackAway", meta = (ClampMin = "0.0", ClampMax = "1080.0"))
	float BackAwayThreatFacingInterpSpeedDegrees = 540.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Reaction|Animation|BackAway", meta = (ClampMin = "0.0", ClampMax = "90.0"))
	float BackAwayThreatFacingToleranceDegrees = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Reaction|Animation|BackAway", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BackAwayThreatFacingMaxPrepSeconds = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Reaction|Animation|BackAway")
	bool bClearWeaponDrawnThreatAfterBackAwayReaction = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Reaction|Animation|BackAway", meta = (ClampMin = "0.0", ClampMax = "0.5"))
	float BackAwayThreatConsumeToleranceSeconds = 0.05f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Reaction|Animation", meta = (ClampMin = "0.01"))
	float FleeReactionPlayRate = 1.10f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Reaction|Animation", meta = (ClampMin = "0.01"))
	float SurrenderReactionPlayRate = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Reaction|Animation", meta = (ClampMin = "1"))
	int32 SurrenderReactionLoopCount = 999;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Reaction|Animation", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float BackAwayReactionMaxDurationSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Reaction|Animation", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float FleeReactionMaxDurationSeconds = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Reaction|Animation", meta = (ClampMin = "0.0"))
	float ReactionMovementLockPaddingSeconds = 0.05f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Reaction|Animation", meta = (ClampMin = "0.0"))
	float ReactionAnimationReplayCooldown = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe")
	bool bRandomizeCrowdWardrobeOnBuild = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe")
	bool bRebuildCrowdWardrobeOnSpawn = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe")
	bool bRequireCrowdWardrobeAnimClassToShow = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe")
	bool bHideGASPDriverWhenCrowdWardrobeVisible = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe")
	bool bApplyCrowdWardrobeMaterials = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe")
	bool bEnableCrowdWardrobeAccessory = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe")
	bool bEnableCrowdWardrobeGroom = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe")
	bool bUseCardsForCrowdWardrobeGroom = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe")
	bool bEnableCrowdWardrobeGroomBinding = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe|Animation")
	bool bDisableCrowdFacePostProcessAnimation = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe|Performance")
	bool bUseCrowdWardrobePerformanceBudget = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe|Performance")
	bool bUseCrowdWardrobeUpdateRateOptimization = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe|Performance")
	bool bUseRenderedOnlyCrowdWardrobeAnimTicks = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe|Performance")
	bool bDisableDistantCrowdWardrobeShadows = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe|Performance", meta = (ClampMin = "0.05", EditCondition = "bUseCrowdWardrobePerformanceBudget"))
	float CrowdWardrobePerformanceBudgetInterval = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe|Performance", meta = (ClampMin = "0.0", EditCondition = "bDisableDistantCrowdWardrobeShadows"))
	float CrowdWardrobeShadowCullDistance = 3500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe|LOD")
	bool bForceHighQualityCrowdHeadLOD = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe|LOD", meta = (ClampMin = "0", EditCondition = "bForceHighQualityCrowdHeadLOD"))
	int32 CrowdHeadForcedLOD = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe")
	FRotator CrowdWardrobeMeshRelativeRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe")
	FVector CrowdWardrobeMeshRelativeLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe|Assets")
	TObjectPtr<UCrowdCharacterDataAsset> CrowdCharacterData = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe|Assets")
	TSubclassOf<UAnimInstance> CrowdWardrobeAnimClass = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe|Assets")
	TSubclassOf<UAnimInstance> CrowdWardrobeHeadAnimClass = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Wardrobe|Assets")
	TObjectPtr<UIKRetargeter> CrowdWardrobeIKRetargeter = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Crowd Wardrobe|Options")
	FCrowdCharacterOptions CrowdWardrobeOptions;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Profiles|Runtime")
	TObjectPtr<UNPCVisualProfileDataAsset> ActiveVisualProfileAsset = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Profiles|Runtime")
	ENPCVisualMode ActiveVisualMode = ENPCVisualMode::CrowdRandom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Profiles|Runtime")
	TObjectPtr<UNPCOutfitSetDataAsset> ActiveOutfitSetAsset = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Profiles|Runtime")
	int32 ActiveOutfitSeed = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Profiles|Runtime")
	TObjectPtr<UNPCBehaviorProfileDataAsset> ActiveBehaviorProfileAsset = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Profiles|Runtime")
	FName ActiveVisualSpawnEntryName = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Modular Appearance|Runtime")
	bool bModularAppearanceBuilt = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Behavior|Runtime")
	bool bIsLawEnforcement = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Behavior|Runtime")
	bool bCanUseWeapons = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Combat Handoff|Runtime")
	TObjectPtr<ACombatNPCCharacter> SpawnedCombatReplacement = nullptr;

	UPROPERTY(Transient)
	bool bCombatReplacementSpawned = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Runtime")
	FGameplayTagContainer StateContainer;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Runtime")
	FGameplayTag CurrentGait = GaitTags::Walk;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Runtime")
	FGameplayTag CurrentMovementState = MovementStateTags::Idle;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Runtime")
	FGameplayTag CurrentMovementMode = MovementModeTags::Grounded;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Runtime")
	FVector ReplicatedAcceleration = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Runtime")
	FRagdollingState RagdollingState;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Runtime")
	bool bIsInjured = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|GASP|Runtime")
	bool bIsDead = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Pass React|Runtime")
	bool bCrowdPassReactActive = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Pass React|Runtime")
	float CrowdPassReactAlpha = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Crowd Pass React|Runtime")
	float CrowdPassReactSide = 0.0f;

	UPROPERTY(Transient)
	FVector DeathRagdollTargetLocation = FVector::ZeroVector;

	UPROPERTY(Transient)
	FVector DeathDespawnImpactLocation = FVector::ZeroVector;

	UPROPERTY(Transient)
	FVector DeathDespawnImpactNormal = FVector::UpVector;

	UPROPERTY(Transient)
	bool bHasDeathDespawnImpactData = false;

	UPROPERTY(Transient)
	FName DeathRagdollBodyName = NAME_None;

	FTimerHandle DeathDespawnTimerHandle;
	FTimerHandle DeathDespawnNiagaraActivationTimerHandle;
	FTimerHandle DeathDespawnMeshHideTimerHandle;
	FTimerHandle MassDeathFinalizeTimerHandle;
	FTimerHandle VehicleImpactRagdollRecoveryTimerHandle;

	UPROPERTY(Transient)
	FMassEntityHandle MassEntityHandle;

	UPROPERTY(Transient)
	float AdditionalMeshOffset = 0.0f;

	UPROPERTY(Transient)
	FVector CachedGASPVelocity = FVector::ZeroVector;

	UPROPERTY(Transient)
	FVector CachedGASPAcceleration = FVector::ZeroVector;

	UPROPERTY(Transient)
	FTransform CachedGASPActorTransform = FTransform::Identity;

	UPROPERTY(Transient)
	FRotator CachedGASPFacingRotation = FRotator::ZeroRotator;

	UPROPERTY(Transient)
	bool bHasCachedGASPDrivingState = false;

	UPROPERTY(Transient)
	bool bHasCachedGASPFacingRotation = false;

	UPROPERTY(Transient)
	float CrowdPassReactHoldUntilTime = -1000.0f;

	UPROPERTY(Transient)
	float CrowdPassReactLockedSide = 0.0f;

	UPROPERTY(Transient)
	bool bCachedMassStateFlee = false;

	UPROPERTY(Transient)
	bool bCachedMassStateDead = false;

	UPROPERTY(Transient)
	bool bCachedMassStateSurrender = false;

	UPROPERTY(Transient)
	ENPCMassBehaviorState CachedMassBehaviorState = ENPCMassBehaviorState::Idle;

	UPROPERTY(Transient)
	ECrowdResolvedReaction CachedMassDesiredReaction = ECrowdResolvedReaction::None;

	UPROPERTY(Transient)
	FVector CachedMassThreatLocation = FVector::ZeroVector;

	UPROPERTY(Transient)
	bool bHasCachedMassThreatLocation = false;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> ActiveReactionMontage = nullptr;

	UPROPERTY(Transient)
	ENPCMassBehaviorState ActiveReactionState = ENPCMassBehaviorState::None;

	UPROPERTY(Transient)
	ECrowdResolvedReaction ActiveReactionResolvedReaction = ECrowdResolvedReaction::None;

	UPROPERTY(Transient)
	float LastReactionAnimationTimeSeconds = -1000.0f;

	UPROPERTY(Transient)
	bool bHasSavedReactionRootMotionMode = false;

	UPROPERTY(Transient)
	uint8 SavedReactionRootMotionMode = 0;

	UPROPERTY(Transient)
	bool bReactionMovementLocked = false;

	UPROPERTY(Transient)
	bool bHoldReactionMovementUntilStateExit = false;

	UPROPERTY(Transient)
	bool bMassMovementSuspendedForReaction = false;

	UPROPERTY(Transient)
	bool bPendingBackAwayThreatFacing = false;

	UPROPERTY(Transient)
	float PendingBackAwayThreatFacingStartTime = -1000.0f;

	UPROPERTY(Transient)
	bool bDeathRagdollActive = false;

	UPROPERTY(Transient)
	bool bVehicleImpactRagdollActive = false;

	UPROPERTY(Transient)
	bool bPendingVehicleImpactDeathRagdoll = false;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> InjuredBloodVFXComponent = nullptr;

	UPROPERTY(Transient)
	bool bInjuredMovementCapApplied = false;

	UPROPERTY(Transient)
	bool bFatalHeadshotVisualActive = false;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> HeadshotBleedVFXComponent = nullptr;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UNiagaraComponent>> ActiveDeathDespawnNiagaraComponents;

	UPROPERTY(Transient)
	bool bDeathDespawnSourceHidden = false;

	UPROPERTY(Transient)
	int32 ActiveDeathDespawnStencilValue = 0;

	UPROPERTY(Transient)
	FCrowdCharacterDefinition CurrentCrowdWardrobeDefinition;

	UPROPERTY(Transient)
	bool bCrowdWardrobeBuilt = false;

	UPROPERTY(Transient)
	float NextCrowdWardrobePerformanceBudgetTimeSeconds = -1000.0f;

	UPROPERTY(Transient)
	bool bCrowdWardrobeBudgetShadowsEnabled = true;

	FTimerHandle ReactionAnimationFinishTimerHandle;
	FTimerHandle ReactionMovementUnlockTimerHandle;
};
