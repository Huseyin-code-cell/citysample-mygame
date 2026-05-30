#include "MyGame/Codex/UI/CodexMinimapBoundsActor.h"

#include "Components/BoxComponent.h"
#include "MyGame/Codex/UI/CodexMinimapMapDataAsset.h"

ACodexMinimapBoundsActor::ACodexMinimapBoundsActor()
{
	PrimaryActorTick.bCanEverTick = false;

	BoundsBox = CreateDefaultSubobject<UBoxComponent>(TEXT("BoundsBox"));
	SetRootComponent(BoundsBox);
	BoundsBox->SetBoxExtent(FVector(100000.0f, 100000.0f, 1000.0f));
	BoundsBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BoundsBox->SetHiddenInGame(true);
}

FVector2D ACodexMinimapBoundsActor::GetBoundsCenter2D() const
{
	const FVector Location = GetActorLocation();
	return FVector2D(Location.X, Location.Y);
}

FVector2D ACodexMinimapBoundsActor::GetBoundsSize2D() const
{
	if (!BoundsBox)
	{
		return FVector2D::ZeroVector;
	}

	const FVector Extent = BoundsBox->GetScaledBoxExtent();
	return FVector2D(FMath::Max(1.0f, Extent.X * 2.0f), FMath::Max(1.0f, Extent.Y * 2.0f));
}

FVector2D ACodexMinimapBoundsActor::GetBoundsMin2D() const
{
	const FVector2D Center = GetBoundsCenter2D();
	const FVector2D HalfSize = GetBoundsSize2D() * 0.5f;
	return Center - HalfSize;
}

FVector2D ACodexMinimapBoundsActor::GetBoundsMax2D() const
{
	const FVector2D Center = GetBoundsCenter2D();
	const FVector2D HalfSize = GetBoundsSize2D() * 0.5f;
	return Center + HalfSize;
}

float ACodexMinimapBoundsActor::GetSquareCaptureOrthoWidth() const
{
	const FVector2D Size = GetBoundsSize2D();
	return FMath::Max(Size.X, Size.Y);
}

void ACodexMinimapBoundsActor::ApplyBoundsToMapData()
{
	if (!MapData)
	{
		return;
	}

	const FVector2D Center = GetBoundsCenter2D();
	const FVector2D Size = GetBoundsSize2D();

	MapData->Modify();
	MapData->bUseExplicitWorldBounds = true;
	MapData->WorldMin = GetBoundsMin2D();
	MapData->WorldMax = GetBoundsMax2D();
	MapData->WorldCenter = Center;
	MapData->WorldSize = Size;
	MapData->MarkPackageDirty();
}
