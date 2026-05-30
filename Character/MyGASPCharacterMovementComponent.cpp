#include "MyGame/Character/MyGASPCharacterMovementComponent.h"

#include "Engine/World.h"
#include "GameFramework/Character.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(MyGASPCharacterMovementComponent)

float UMyGASPCharacterMovementComponent::SlideAlongSurface(
	const FVector& Delta,
	const float Time,
	const FVector& InNormal,
	FHitResult& Hit,
	const bool bHandleImpact)
{
	FVector SurfaceNormal = InNormal;

	const bool bHitCharacter = Hit.GetHitObjectHandle().DoesRepresentClass(ACharacter::StaticClass());
	bLastSurfaceWasCharacter = bHitCharacter;

	const float EffectiveMinHorizontalSurfaceSlideAngle =
		bHitCharacter ? MinHorizontalSurfaceSlideAngleCharacter : MinHorizontalSurfaceSlideAngle;

	if (EffectiveMinHorizontalSurfaceSlideAngle > 0.0f)
	{
		const FVector MovementDirection = Acceleration.GetSafeNormal2D();
		if (!MovementDirection.IsNearlyZero())
		{
			const float MovementDotNormal = FVector::DotProduct(MovementDirection, SurfaceNormal);
			if (FMath::Abs(MovementDotNormal) > FMath::Cos(FMath::DegreesToRadians(EffectiveMinHorizontalSurfaceSlideAngle)))
			{
				SurfaceNormal = -MovementDirection;

				if (const UWorld* World = GetWorld())
				{
					TimeLastSlideAlongSurfaceBlock = World->GetTimeSeconds();
				}

				FVector BlockDirection2D = FVector::ZeroVector;
				if (CharacterOwner)
				{
					FVector ToImpact = Hit.ImpactPoint - CharacterOwner->GetActorLocation();
					ToImpact.Z = 0.0f;
					if (!ToImpact.IsNearlyZero())
					{
						BlockDirection2D = ToImpact.GetSafeNormal();
					}
				}

				if (BlockDirection2D.IsNearlyZero())
				{
					BlockDirection2D = (-Hit.ImpactNormal).GetSafeNormal2D();
				}

				if (BlockDirection2D.IsNearlyZero())
				{
					BlockDirection2D = (-SurfaceNormal).GetSafeNormal2D();
				}

				const FVector CharacterRight = CharacterOwner
					? CharacterOwner->GetActorRightVector().GetSafeNormal2D()
					: FVector::RightVector;

				float ResolvedSide = FVector::DotProduct(CharacterRight, BlockDirection2D);
				if (FMath::Abs(ResolvedSide) < MinBlockSideMagnitude && !FMath::IsNearlyZero(LastSlideAlongSurfaceBlockSide))
				{
					ResolvedSide = LastSlideAlongSurfaceBlockSide;
				}

				if (FMath::Abs(ResolvedSide) < KINDA_SMALL_NUMBER)
				{
					ResolvedSide = 1.0f;
				}

				LastSlideAlongSurfaceBlockSide = FMath::Clamp(ResolvedSide, -1.0f, 1.0f);
			}
		}
	}

	return Super::SlideAlongSurface(Delta, Time, SurfaceNormal, Hit, bHandleImpact);
}

bool UMyGASPCharacterMovementComponent::WasSlideAlongSurfaceBlockedRecently(const float Tolerance) const
{
	if (const UWorld* World = GetWorld())
	{
		const float TimeThreshold = FMath::Max(Tolerance, World->DeltaTimeSeconds + KINDA_SMALL_NUMBER);
		return World->TimeSince(TimeLastSlideAlongSurfaceBlock) <= TimeThreshold;
	}

	return false;
}
