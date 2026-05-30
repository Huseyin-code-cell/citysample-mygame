#include "MyGame/Data/StaticMeshCollisionRemovalDataAsset.h"

#include "Engine/StaticMesh.h"
#include "PhysicsEngine/BodySetup.h"

DEFINE_LOG_CATEGORY_STATIC(LogStaticMeshCollisionRemovalDataAsset, Log, All);

#if WITH_EDITOR
void UStaticMeshCollisionRemovalDataAsset::RemoveCollisionFromStaticMeshes()
{
	ResetLastRunStats();

	TArray<FString> ModifiedMeshNames;
	TArray<FString> SkippedMeshReasons;
	TSet<UStaticMesh*> ProcessedMeshes;

	for (const TSoftObjectPtr<UStaticMesh>& StaticMeshRef : StaticMeshes)
	{
		if (StaticMeshRef.IsNull())
		{
			++LastSkippedMeshCount;
			SkippedMeshReasons.Add(TEXT("Null mesh entry"));
			continue;
		}

		UStaticMesh* StaticMesh = StaticMeshRef.LoadSynchronous();
		if (!IsValid(StaticMesh))
		{
			++LastSkippedMeshCount;
			SkippedMeshReasons.Add(FString::Printf(TEXT("Failed to load %s"), *StaticMeshRef.ToSoftObjectPath().ToString()));
			continue;
		}

		if (ProcessedMeshes.Contains(StaticMesh))
		{
			++LastSkippedMeshCount;
			SkippedMeshReasons.Add(FString::Printf(TEXT("Duplicate mesh %s"), *GetPathNameSafe(StaticMesh)));
			continue;
		}

		ProcessedMeshes.Add(StaticMesh);
		++LastProcessedMeshCount;

		UBodySetup* BodySetup = StaticMesh->GetBodySetup();
		if (!BodySetup)
		{
			++LastSkippedMeshCount;
			SkippedMeshReasons.Add(FString::Printf(TEXT("No BodySetup on %s"), *GetPathNameSafe(StaticMesh)));
			continue;
		}

		const int32 SimpleCollisionCountBefore = BodySetup->AggGeom.GetElementCount();
		const bool bHadCookedCollisionData = !BodySetup->bNeverNeedsCookedCollisionData;
		const ECollisionTraceFlag CollisionTraceFlagBefore = BodySetup->CollisionTraceFlag;
		const bool bHadNavigationCollision = StaticMesh->GetNavCollision() != nullptr;

		const bool bNeedsSimpleCollisionRemoval = bRemoveSimpleCollision && SimpleCollisionCountBefore > 0;
		const bool bNeedsCookedCollisionDisable = bDisableCookedCollisionData && bHadCookedCollisionData;
		const bool bNeedsComplexityReset =
			bResetCollisionComplexityToProjectDefault &&
			CollisionTraceFlagBefore != ECollisionTraceFlag::CTF_UseDefault;
		const bool bNeedsNavigationRemoval = bRemoveNavigationCollisionData && bHadNavigationCollision;

		if (!bNeedsSimpleCollisionRemoval && !bNeedsCookedCollisionDisable && !bNeedsComplexityReset && !bNeedsNavigationRemoval)
		{
			continue;
		}

		StaticMesh->Modify();
		BodySetup->Modify();

		if (bNeedsSimpleCollisionRemoval)
		{
			BodySetup->RemoveSimpleCollision();
		}

		if (bDisableCookedCollisionData)
		{
			BodySetup->bNeverNeedsCookedCollisionData = true;
		}

		if (bResetCollisionComplexityToProjectDefault)
		{
			BodySetup->CollisionTraceFlag = ECollisionTraceFlag::CTF_UseDefault;
		}

		if (bRemoveNavigationCollisionData)
		{
			StaticMesh->MarkAsNotHavingNavigationData();
		}

		BodySetup->InvalidatePhysicsData();
		if (!BodySetup->bNeverNeedsCookedCollisionData)
		{
			BodySetup->CreatePhysicsMeshes();
		}

		StaticMesh->PostEditChange();
		StaticMesh->MarkPackageDirty();

		++LastModifiedMeshCount;
		ModifiedMeshNames.Add(FString::Printf(
			TEXT("%s simpleBefore=%d cookedBefore=%d traceBefore=%d navBefore=%d"),
			*GetPathNameSafe(StaticMesh),
			SimpleCollisionCountBefore,
			bHadCookedCollisionData ? 1 : 0,
			static_cast<int32>(CollisionTraceFlagBefore),
			bHadNavigationCollision ? 1 : 0));
	}

	LastRunSummary = FString::Printf(
		TEXT("Processed=%d Modified=%d Skipped=%d"),
		LastProcessedMeshCount,
		LastModifiedMeshCount,
		LastSkippedMeshCount);

	if (!ModifiedMeshNames.IsEmpty())
	{
		LastRunSummary += TEXT("\n\nModified:\n");
		LastRunSummary += FString::Join(ModifiedMeshNames, TEXT("\n"));
	}

	if (!SkippedMeshReasons.IsEmpty())
	{
		LastRunSummary += TEXT("\n\nSkipped:\n");
		LastRunSummary += FString::Join(SkippedMeshReasons, TEXT("\n"));
	}

	UE_LOG(LogStaticMeshCollisionRemovalDataAsset, Display, TEXT("%s"), *LastRunSummary);
}

void UStaticMeshCollisionRemovalDataAsset::ClearStaticMeshList()
{
	Modify();
	StaticMeshes.Reset();
	ResetLastRunStats();
	MarkPackageDirty();
}

void UStaticMeshCollisionRemovalDataAsset::ResetLastRunStats()
{
	LastProcessedMeshCount = 0;
	LastModifiedMeshCount = 0;
	LastSkippedMeshCount = 0;
	LastRunSummary.Reset();
}
#endif
