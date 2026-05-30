#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Kismet/GameplayStaticsTypes.h"
#include "MyGame/Weapon/WeaponTypes.h"
#include "MineThrowComponent.generated.h"

class ACharacter;
class AMineActor;
class AMineTrajectoryPreviewActor;
class UAnimInstance;
class UAnimMontage;
class UWeaponDefinition;
class UWeaponInventoryComponent;

UCLASS(ClassGroup = (Custom), BlueprintType, Blueprintable, meta = (BlueprintSpawnableComponent))
class CITYSAMPLE_API UMineThrowComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMineThrowComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintPure, Category = "Mine")
	bool IsActiveMineEquipped() const;

	UFUNCTION(BlueprintPure, Category = "Mine")
	bool IsThrowPreviewActive() const { return bPreviewActive; }

	UFUNCTION(BlueprintCallable, Category = "Mine")
	bool StartThrowPreview();

	UFUNCTION(BlueprintCallable, Category = "Mine")
	bool ReleaseThrow();

	UFUNCTION(BlueprintCallable, Category = "Mine")
	void CancelThrowPreview();

	UFUNCTION(BlueprintCallable, Category = "Mine|Animation")
	void HandleThrowAnimNotify(EMineThrowAnimNotifyEvent EventType);

	UFUNCTION(BlueprintCallable, Category = "Mine")
	int32 DetonateActiveMines();

	UFUNCTION(BlueprintPure, Category = "Mine")
	int32 GetActiveMineCount() const;

	UFUNCTION(BlueprintPure, Category = "Mine|Animation")
	bool IsThrowMontageActive() const { return ActiveThrowMontage != nullptr; }

private:
	UPROPERTY(Transient)
	TObjectPtr<ACharacter> OwnerCharacter = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UWeaponInventoryComponent> WeaponInventoryComponent = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<AMineTrajectoryPreviewActor> PreviewActor = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UWeaponDefinition> PreviewWeaponDefinition = nullptr;

	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<AMineActor>> ActiveMines;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> ActiveThrowMontage = nullptr;

	FPredictProjectilePathResult LastPathResult;
	FVector LastLaunchLocation = FVector::ZeroVector;
	FVector LastLaunchVelocity = FVector::ZeroVector;
	bool bPreviewActive = false;
	bool bLastPathValid = false;
	bool bThrowReleaseRequested = false;
	bool bThrowReleaseSectionStarted = false;
	bool bThrowHoldReadyReached = false;
	bool bThrowCommitted = false;

	UWeaponDefinition* GetActiveMineDefinition() const;
	const FWeaponMineConfig* GetActiveMineConfig() const;
	bool HasMineAmmo() const;
	bool BuildLaunchData(const FWeaponMineConfig& Config, FVector& OutLaunchLocation, FVector& OutLaunchVelocity) const;
	bool PredictMinePath(const FWeaponMineConfig& Config, const FVector& LaunchLocation, const FVector& LaunchVelocity, FPredictProjectilePathResult& OutResult) const;
	void UpdatePreview();
	AMineTrajectoryPreviewActor* GetOrSpawnPreviewActor(const FWeaponMineConfig& Config);
	void DestroyPreviewActor();
	void CompactActiveMines();
	bool CommitThrow(bool bStopMontageAfterCommit);
	bool TryStartThrowMontage(const FWeaponMineConfig& Config);
	bool RequestThrowMontageRelease();
	bool CanJumpToThrowReleaseSection() const;
	bool JumpToThrowReleaseSection();
	bool IsCurrentThrowReleaseSection() const;
	void RoutePendingReleaseThroughNextSection();
	void StopActiveThrowMontage(float BlendOutSeconds);
	void ClearThrowMontageState();
	void CancelThrowPreviewInternal(bool bStopThrowMontage);
	void HandleThrowMontageEnded(UAnimMontage* Montage, bool bInterrupted);
	UAnimInstance* GetOwnerAnimInstance() const;
};
