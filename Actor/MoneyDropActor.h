#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "MoneyDropActor.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;
class URotatingMovementComponent;
class UPrimitiveComponent;
class USphereComponent;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EMoneyDropState : uint8
{
	Falling   UMETA(DisplayName = "Falling"),
	Settled   UMETA(DisplayName = "Settled"),
	Collected UMETA(DisplayName = "Collected")
};

UCLASS()
class CITYSAMPLE_API AMoneyDropActor : public AActor
{
	GENERATED_BODY()

public:
	AMoneyDropActor();

	UFUNCTION(BlueprintPure, Category = "Drop")
	int32 GetCurrencyAmount() const { return CurrencyAmount; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void HandlePickupOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);

	UFUNCTION()
	void HandleDropMeshSleep(UPrimitiveComponent* SleepingComponent, FName BoneName);

	void AlignToGround();
	void StartFalling();
	void SettleDrop();
	void EnablePickup();
	void DisablePickup();
	void HandleForcedSettleTimerElapsed();
	FVector BuildInitialDropImpulse() const;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Drop")
	TObjectPtr<UStaticMeshComponent> DropMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Drop")
	TObjectPtr<USphereComponent> PickupCollision = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Drop")
	TObjectPtr<UNiagaraComponent> DropVFX = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Drop")
	TObjectPtr<URotatingMovementComponent> RotatingMovement = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Drop")
	EMoneyDropState DropState = EMoneyDropState::Falling;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drop")
	int32 CurrencyAmount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drop", meta = (ClampMin = "0.0"))
	float InitialDropHeight = 55.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drop", meta = (ClampMin = "0.0"))
	float GroundHoverOffset = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drop", meta = (ClampMin = "0.0"))
	float GroundTraceDistance = 600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drop", meta = (ClampMin = "0.0"))
	float GroundTraceStartOffset = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drop", meta = (ClampMin = "0.1"))
	float MaxFallingTimeSeconds = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drop", meta = (ClampMin = "0.0"))
	float HorizontalImpulseMin = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drop", meta = (ClampMin = "0.0"))
	float HorizontalImpulseMax = 160.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drop", meta = (ClampMin = "0.0"))
	float UpwardImpulseMin = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drop", meta = (ClampMin = "0.0"))
	float UpwardImpulseMax = 190.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drop", meta = (ClampMin = "0.0"))
	float SpinYawDegreesPerSecond = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drop")
	FVector VFXRelativeOffset = FVector(0.0f, 0.0f, 35.0f);

	FTimerHandle ForcedSettleTimerHandle;
	FVector FallingStartLocation = FVector::ZeroVector;
};
