#include "MyGame/BaseBuilding/Runtime/BaseBuildingSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "MyGame/BaseBuilding/Actors/BaseBuildingActor.h"
#include "MyGame/BaseBuilding/Components/BaseStorageComponent.h"
#include "MyGame/BaseBuilding/Data/BuildingDefinition.h"
#include "MyGame/BaseBuilding/Data/ProductionRecipeDefinition.h"
#include "MyGame/BaseBuilding/Data/ProductionStationDefinition.h"
#include "MyGame/BaseBuilding/Data/ResourceDefinition.h"
#include "MyGame/BaseBuilding/Types/BaseBuildingTypes.h"
#include "MyGame/Crime/CrimeSubsystem.h"
#include "Stats/Stats.h"
#include "Kismet/GameplayStatics.h"

DEFINE_LOG_CATEGORY(LogBaseBuilding);

namespace
{
void AccumulateResourceAmounts(const TArray<FBaseResourceAmount>& ResourceAmounts, TMap<FName, int32>& OutAmountsById)
{
	for (const FBaseResourceAmount& ResourceAmount : ResourceAmounts)
	{
		if (!ResourceAmount.IsValid())
		{
			continue;
		}

		OutAmountsById.FindOrAdd(ResourceAmount.GetResourceId()) += ResourceAmount.Amount;
	}
}

int32 SumResourceAmounts(const TMap<FName, int32>& ResourceAmountsById)
{
	int32 TotalAmount = 0;
	for (const TPair<FName, int32>& ResourcePair : ResourceAmountsById)
	{
		if (!ResourcePair.Key.IsNone() && ResourcePair.Value > 0)
		{
			TotalAmount += ResourcePair.Value;
		}
	}

	return TotalAmount;
}

void SubmitBaseBuildingCrimeHeat(
	UWorld* World,
	const ABaseBuildingActor* BuildingActor,
	const UProductionRecipeDefinition* RecipeDefinition,
	const float HeatAmount,
	const FName Reason)
{
	if (!World || !IsValid(BuildingActor) || !RecipeDefinition || HeatAmount <= 0.0f)
	{
		return;
	}

	UCrimeSubsystem* CrimeSubsystem = World->GetSubsystem<UCrimeSubsystem>();
	if (!CrimeSubsystem)
	{
		return;
	}

	AActor* InstigatorActor = UGameplayStatics::GetPlayerPawn(World, 0);
	if (!InstigatorActor)
	{
		InstigatorActor = const_cast<ABaseBuildingActor*>(BuildingActor);
	}

	FCrimeEvent CrimeEvent;
	CrimeEvent.Type = ECrimeEventType::IllegalProduction;
	CrimeEvent.InstigatorActor = InstigatorActor;
	CrimeEvent.VictimActor = const_cast<ABaseBuildingActor*>(BuildingActor);
	CrimeEvent.Location = BuildingActor->GetActorLocation();
	CrimeEvent.Severity = FMath::Max(0.0f, HeatAmount);
	CrimeEvent.TimeSeconds = World->GetTimeSeconds();
	CrimeSubsystem->SubmitCrimeEvent(CrimeEvent);

	UE_LOG(
		LogBaseBuilding,
		Log,
		TEXT("UretimHeatBildirildi actor=%s tarif=%s heat=%.2f neden=%s"),
		*GetNameSafe(BuildingActor),
		*RecipeDefinition->GetRecipeId().ToString(),
		CrimeEvent.Severity,
		*Reason.ToString());
}

void DumpBaseBuildingSubsystems()
{
	if (!GEngine)
	{
		return;
	}

	for (const FWorldContext& WorldContext : GEngine->GetWorldContexts())
	{
		UWorld* CurrentWorld = WorldContext.World();
		if (!CurrentWorld)
		{
			continue;
		}

		if (const UBaseBuildingSubsystem* BaseSubsystem = CurrentWorld->GetSubsystem<UBaseBuildingSubsystem>())
		{
			BaseSubsystem->DumpDebugState();
		}
	}
}

void AddDebugResourceToBaseBuildingSubsystems(const TArray<FString>& Args)
{
	if (Args.Num() < 2)
	{
		UE_LOG(LogBaseBuilding, Warning, TEXT("Kullanim: UsKurma.KaynakEkle <KaynakKimligi> <Miktar>"));
		return;
	}

	const FName ResourceId(*Args[0]);
	const int32 Amount = FCString::Atoi(*Args[1]);
	if (ResourceId.IsNone() || Amount <= 0)
	{
		UE_LOG(LogBaseBuilding, Warning, TEXT("UsKurma.KaynakEkle gecersiz arguman aldi."));
		return;
	}

	if (!GEngine)
	{
		return;
	}

	for (const FWorldContext& WorldContext : GEngine->GetWorldContexts())
	{
		UWorld* CurrentWorld = WorldContext.World();
		if (!CurrentWorld)
		{
			continue;
		}

		if (UBaseBuildingSubsystem* BaseSubsystem = CurrentWorld->GetSubsystem<UBaseBuildingSubsystem>())
		{
			BaseSubsystem->AddResourceById(ResourceId, Amount);
		}
	}
}

void StartAllDebugBaseBuildingProduction()
{
	if (!GEngine)
	{
		return;
	}

	for (const FWorldContext& WorldContext : GEngine->GetWorldContexts())
	{
		UWorld* CurrentWorld = WorldContext.World();
		if (!CurrentWorld)
		{
			continue;
		}

		if (UBaseBuildingSubsystem* BaseSubsystem = CurrentWorld->GetSubsystem<UBaseBuildingSubsystem>())
		{
			BaseSubsystem->DebugStartAllDefaultProduction();
		}
	}
}

FAutoConsoleCommand BaseBuildingDumpCommand(
	TEXT("UsKurma.Dok"),
	TEXT("Kayitli us kaynaklarini ve uretim islerini loga doker."),
	FConsoleCommandDelegate::CreateStatic(&DumpBaseBuildingSubsystems));

FAutoConsoleCommand BaseBuildingAddResourceCommand(
	TEXT("UsKurma.KaynakEkle"),
	TEXT("Debug kaynak ekler. Kullanim: UsKurma.KaynakEkle Hurda 10"),
	FConsoleCommandWithArgsDelegate::CreateStatic(&AddDebugResourceToBaseBuildingSubsystems));

FAutoConsoleCommand BaseBuildingStartAllCommand(
	TEXT("UsKurma.UretimiBaslat"),
	TEXT("Kayitli tum binalarda varsayilan uretimi baslatir."),
	FConsoleCommandDelegate::CreateStatic(&StartAllDebugBaseBuildingProduction));
}

void UBaseBuildingSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	ResourceAmountsById.Reset();
	RegisteredBuildings.Reset();
	ProductionStates.Reset();
}

void UBaseBuildingSubsystem::Deinitialize()
{
	ResourceAmountsById.Reset();
	RegisteredBuildings.Reset();
	ProductionStates.Reset();

	Super::Deinitialize();
}

void UBaseBuildingSubsystem::Tick(const float DeltaTime)
{
	if (!ShouldRunForWorld() || ProductionStates.Num() == 0)
	{
		return;
	}

	TArray<FObjectKey> ProductionKeys;
	ProductionStates.GetKeys(ProductionKeys);

	for (const FObjectKey& ProductionKey : ProductionKeys)
	{
		FBaseProductionRuntimeState* RuntimeState = ProductionStates.Find(ProductionKey);
		if (!RuntimeState || !RuntimeState->bActive)
		{
			continue;
		}

		ABaseBuildingActor* BuildingActor = RuntimeState->BuildingActor.Get();
		UProductionRecipeDefinition* RecipeDefinition = RuntimeState->RecipeDefinition.Get();
		if (!IsValid(BuildingActor) || !IsValid(RecipeDefinition))
		{
			ProductionStates.Remove(ProductionKey);
			continue;
		}

		const float EffectiveDuration = ResolveProductionDurationSeconds(BuildingActor, RecipeDefinition);
		RuntimeState->ProgressSeconds += FMath::Max(0.0f, DeltaTime);

		if (RuntimeState->ProgressSeconds >= EffectiveDuration)
		{
			CompleteProduction(ProductionKey, *RuntimeState);
		}
	}

	RemoveInvalidRuntimeState();
}

TStatId UBaseBuildingSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBaseBuildingSubsystem, STATGROUP_Tickables);
}

bool UBaseBuildingSubsystem::IsTickable() const
{
	return ShouldRunForWorld();
}

bool UBaseBuildingSubsystem::RegisterBuilding(ABaseBuildingActor* BuildingActor)
{
	if (!IsValid(BuildingActor))
	{
		return false;
	}

	const FObjectKey BuildingKey(BuildingActor);
	RegisteredBuildings.FindOrAdd(BuildingKey) = BuildingActor;

	const UBuildingDefinition* BuildingDefinition = BuildingActor->GetBuildingDefinition();
	UE_LOG(
		LogBaseBuilding,
		Log,
		TEXT("BinaKaydedildi actor=%s binaId=%s"),
		*GetNameSafe(BuildingActor),
		BuildingDefinition ? *BuildingDefinition->GetBuildingId().ToString() : TEXT("None"));

	TryStartRegisteredDefaultProductions();
	return true;
}

void UBaseBuildingSubsystem::UnregisterBuilding(ABaseBuildingActor* BuildingActor)
{
	if (!BuildingActor)
	{
		return;
	}

	const FObjectKey BuildingKey(BuildingActor);
	StopProduction(BuildingActor, TEXT("KayitSilindi"));
	RegisteredBuildings.Remove(BuildingKey);

	UE_LOG(LogBaseBuilding, Log, TEXT("BinaKaydiSilindi actor=%s"), *GetNameSafe(BuildingActor));
}

bool UBaseBuildingSubsystem::AddResource(UResourceDefinition* ResourceDefinition, const int32 Amount)
{
	return AddResourceById(ResolveResourceId(ResourceDefinition), Amount);
}

bool UBaseBuildingSubsystem::AddResourceById(const FName ResourceId, const int32 Amount)
{
	if (ResourceId.IsNone() || Amount <= 0)
	{
		return false;
	}

	const bool bHasStorageNetwork = HasStorageNetwork();
	const int32 StorageAcceptedAmount = bHasStorageNetwork ? AddResourceToStorageById(ResourceId, Amount) : 0;
	int32 GlobalAcceptedAmount = 0;
	if (!bHasStorageNetwork)
	{
		int32& StoredAmount = ResourceAmountsById.FindOrAdd(ResourceId);
		StoredAmount = FMath::Max(0, StoredAmount + Amount);
		GlobalAcceptedAmount = Amount;
	}

	UE_LOG(
		LogBaseBuilding,
		Log,
		TEXT("KaynakEklendi id=%s istenen=%d depo=%d global=%d toplam=%d"),
		*ResourceId.ToString(),
		Amount,
		StorageAcceptedAmount,
		GlobalAcceptedAmount,
		GetResourceAmountById(ResourceId));

	if (bHasStorageNetwork && StorageAcceptedAmount < Amount)
	{
		UE_LOG(
			LogBaseBuilding,
			Warning,
			TEXT("KaynakEklemeKapasiteYetersiz id=%s istenen=%d kabul=%d bosKapasite=%d"),
			*ResourceId.ToString(),
			Amount,
			StorageAcceptedAmount,
			GetStorageFreeCapacity());
	}

	const bool bAcceptedAll = StorageAcceptedAmount + GlobalAcceptedAmount == Amount;
	if (StorageAcceptedAmount + GlobalAcceptedAmount > 0)
	{
		BroadcastResourceAmountChanged(ResourceId);
		if (!bAutoStartDefaultProductionsInProgress)
		{
			TryStartRegisteredDefaultProductions();
		}
	}

	return bAcceptedAll;
}

bool UBaseBuildingSubsystem::ConsumeResource(UResourceDefinition* ResourceDefinition, const int32 Amount)
{
	return ConsumeResourceById(ResolveResourceId(ResourceDefinition), Amount);
}

bool UBaseBuildingSubsystem::ConsumeResourceById(const FName ResourceId, const int32 Amount)
{
	if (ResourceId.IsNone() || Amount <= 0)
	{
		return false;
	}

	if (GetResourceAmountById(ResourceId) < Amount)
	{
		return false;
	}

	int32 RemainingAmount = Amount;
	const int32 StorageConsumedAmount = ConsumeResourceFromStorageById(ResourceId, RemainingAmount);
	RemainingAmount -= StorageConsumedAmount;

	int32* StoredAmount = ResourceAmountsById.Find(ResourceId);
	if (RemainingAmount > 0)
	{
		if (!StoredAmount || *StoredAmount < RemainingAmount)
		{
			return false;
		}

		*StoredAmount -= RemainingAmount;
	}

	UE_LOG(
		LogBaseBuilding,
		Log,
		TEXT("KaynakTuketildi id=%s miktar=%d depo=%d global=%d toplam=%d"),
		*ResourceId.ToString(),
		Amount,
		StorageConsumedAmount,
		RemainingAmount,
		GetResourceAmountById(ResourceId));

	BroadcastResourceAmountChanged(ResourceId);
	return true;
}

int32 UBaseBuildingSubsystem::GetResourceAmount(UResourceDefinition* ResourceDefinition) const
{
	return GetResourceAmountById(ResolveResourceId(ResourceDefinition));
}

int32 UBaseBuildingSubsystem::GetResourceAmountById(const FName ResourceId) const
{
	if (ResourceId.IsNone())
	{
		return 0;
	}

	const int32* StoredAmount = ResourceAmountsById.Find(ResourceId);
	return (StoredAmount ? *StoredAmount : 0) + GetStorageResourceAmountById(ResourceId);
}

void UBaseBuildingSubsystem::GetResourceSnapshots(TArray<FBaseResourceSnapshot>& OutSnapshots) const
{
	OutSnapshots.Reset();

	TSet<FName> ResourceIds;
	for (const TPair<FName, int32>& ResourcePair : ResourceAmountsById)
	{
		if (!ResourcePair.Key.IsNone())
		{
			ResourceIds.Add(ResourcePair.Key);
		}
	}

	for (const TPair<FObjectKey, TWeakObjectPtr<ABaseBuildingActor>>& BuildingPair : RegisteredBuildings)
	{
		const ABaseBuildingActor* BuildingActor = BuildingPair.Value.Get();
		const UBaseStorageComponent* StorageComponent = BuildingActor ? BuildingActor->GetBaseStorageComponent() : nullptr;
		if (!StorageComponent || !StorageComponent->IsStorageEnabled())
		{
			continue;
		}

		TArray<FBaseStorageResourceSnapshot> StorageSnapshots;
		StorageComponent->GetStoredResources(StorageSnapshots);
		for (const FBaseStorageResourceSnapshot& StorageSnapshot : StorageSnapshots)
		{
			if (!StorageSnapshot.ResourceId.IsNone())
			{
				ResourceIds.Add(StorageSnapshot.ResourceId);
			}
		}
	}

	TArray<FName> SortedResourceIds = ResourceIds.Array();
	SortedResourceIds.Sort([](const FName& Left, const FName& Right)
	{
		return Left.LexicalLess(Right);
	});

	for (const FName ResourceId : SortedResourceIds)
	{
		const int32 Amount = GetResourceAmountById(ResourceId);
		if (Amount <= 0)
		{
			continue;
		}

		FBaseResourceSnapshot& Snapshot = OutSnapshots.AddDefaulted_GetRef();
		Snapshot.ResourceId = ResourceId;
		Snapshot.Amount = Amount;
	}
}

bool UBaseBuildingSubsystem::CanAffordResources(const TArray<FBaseResourceAmount>& ResourceCosts) const
{
	TMap<FName, int32> RequiredAmountsById;
	for (const FBaseResourceAmount& ResourceCost : ResourceCosts)
	{
		if (!ResourceCost.IsValid())
		{
			if (ResourceCost.Amount > 0)
			{
				return false;
			}

			continue;
		}

		RequiredAmountsById.FindOrAdd(ResourceCost.GetResourceId()) += ResourceCost.Amount;
	}

	return CanAffordResourceMap(RequiredAmountsById);
}

bool UBaseBuildingSubsystem::StartProduction(
	ABaseBuildingActor* BuildingActor,
	UProductionRecipeDefinition* RecipeDefinition,
	const bool bLoopRecipe)
{
	if (!IsValid(BuildingActor) || !IsValid(RecipeDefinition))
	{
		return false;
	}

	if (!RegisteredBuildings.Contains(FObjectKey(BuildingActor)))
	{
		RegisterBuilding(BuildingActor);
	}

	if (IsProductionActive(BuildingActor))
	{
		return false;
	}

	if (!CanBuildingRunRecipe(BuildingActor, RecipeDefinition))
	{
		UE_LOG(
			LogBaseBuilding,
			Warning,
			TEXT("UretimBaslatmaBasarisiz sebep=BinaIzinliDegil actor=%s tarif=%s"),
			*GetNameSafe(BuildingActor),
			*RecipeDefinition->GetRecipeId().ToString());
		return false;
	}

	if (!CanStoreRecipeOutputs(RecipeDefinition))
	{
		UE_LOG(
			LogBaseBuilding,
			Log,
			TEXT("UretimBaslatmaEngellendi sebep=DepoDolu actor=%s tarif=%s"),
			*GetNameSafe(BuildingActor),
			*RecipeDefinition->GetRecipeId().ToString());
		return false;
	}

	if (!TryConsumeProductionStartCosts(BuildingActor, RecipeDefinition))
	{
		UE_LOG(
			LogBaseBuilding,
			Log,
			TEXT("UretimBaslatmaEngellendi sebep=GirdiEksik actor=%s tarif=%s"),
			*GetNameSafe(BuildingActor),
			*RecipeDefinition->GetRecipeId().ToString());
		return false;
	}

	FBaseProductionRuntimeState& RuntimeState = ProductionStates.FindOrAdd(FObjectKey(BuildingActor));
	RuntimeState.BuildingActor = BuildingActor;
	RuntimeState.RecipeDefinition = RecipeDefinition;
	RuntimeState.ProgressSeconds = 0.0f;
	RuntimeState.bLoopRecipe = bLoopRecipe;
	RuntimeState.bActive = true;
	RuntimeState.bWaitingForOutputStorage = false;

	BuildingActor->NotifyProductionStarted(RecipeDefinition);
	SubmitBaseBuildingCrimeHeat(GetWorld(), BuildingActor, RecipeDefinition, RecipeDefinition->HeatOnStart, RecipeDefinition->HeatReason);

	UE_LOG(
		LogBaseBuilding,
		Log,
		TEXT("UretimBasladi actor=%s tarif=%s sure=%.2f dongu=%d"),
		*GetNameSafe(BuildingActor),
		*RecipeDefinition->GetRecipeId().ToString(),
		ResolveProductionDurationSeconds(BuildingActor, RecipeDefinition),
		bLoopRecipe ? 1 : 0);

	return true;
}

void UBaseBuildingSubsystem::StopProduction(ABaseBuildingActor* BuildingActor, const FName StopReason)
{
	if (!BuildingActor)
	{
		return;
	}

	const FObjectKey BuildingKey(BuildingActor);
	FBaseProductionRuntimeState RuntimeState;
	const bool bHadState = ProductionStates.RemoveAndCopyValue(BuildingKey, RuntimeState);
	if (!bHadState)
	{
		return;
	}

	BuildingActor->NotifyProductionStopped(RuntimeState.RecipeDefinition.Get(), StopReason);

	UE_LOG(
		LogBaseBuilding,
		Log,
		TEXT("UretimDurdu actor=%s tarif=%s sebep=%s"),
		*GetNameSafe(BuildingActor),
		RuntimeState.RecipeDefinition.IsValid() ? *RuntimeState.RecipeDefinition->GetRecipeId().ToString() : TEXT("None"),
		*StopReason.ToString());
}

bool UBaseBuildingSubsystem::IsProductionActive(ABaseBuildingActor* BuildingActor) const
{
	if (!BuildingActor)
	{
		return false;
	}

	const FBaseProductionRuntimeState* RuntimeState = ProductionStates.Find(FObjectKey(BuildingActor));
	return RuntimeState && RuntimeState->bActive;
}

float UBaseBuildingSubsystem::GetProductionProgress01(ABaseBuildingActor* BuildingActor) const
{
	if (!BuildingActor)
	{
		return 0.0f;
	}

	const FBaseProductionRuntimeState* RuntimeState = ProductionStates.Find(FObjectKey(BuildingActor));
	const UProductionRecipeDefinition* RecipeDefinition = RuntimeState ? RuntimeState->RecipeDefinition.Get() : nullptr;
	if (!RuntimeState || !RecipeDefinition)
	{
		return 0.0f;
	}

	return FMath::Clamp(RuntimeState->ProgressSeconds / ResolveProductionDurationSeconds(BuildingActor, RecipeDefinition), 0.0f, 1.0f);
}

bool UBaseBuildingSubsystem::GetProductionDebugSnapshot(
	ABaseBuildingActor* BuildingActor,
	FBaseProductionDebugSnapshot& OutSnapshot) const
{
	OutSnapshot = FBaseProductionDebugSnapshot();

	if (!BuildingActor)
	{
		return false;
	}

	const FBaseProductionRuntimeState* RuntimeState = ProductionStates.Find(FObjectKey(BuildingActor));
	if (!RuntimeState)
	{
		return false;
	}

	const UBuildingDefinition* BuildingDefinition = BuildingActor->GetBuildingDefinition();
	const UProductionRecipeDefinition* RecipeDefinition = RuntimeState->RecipeDefinition.Get();
	OutSnapshot.BuildingId = BuildingDefinition ? BuildingDefinition->GetBuildingId() : NAME_None;
	OutSnapshot.RecipeId = RecipeDefinition ? RecipeDefinition->GetRecipeId() : NAME_None;
	OutSnapshot.Progress01 = GetProductionProgress01(BuildingActor);
	OutSnapshot.bActive = RuntimeState->bActive;
	return true;
}

void UBaseBuildingSubsystem::DumpDebugState() const
{
	UE_LOG(
		LogBaseBuilding,
		Log,
		TEXT("DebugDurumu kayitliBina=%d aktifUretim=%d kaynakTipi=%d"),
		RegisteredBuildings.Num(),
		ProductionStates.Num(),
		ResourceAmountsById.Num());

	for (const TPair<FName, int32>& ResourcePair : ResourceAmountsById)
	{
		UE_LOG(
			LogBaseBuilding,
			Log,
			TEXT("Kaynak id=%s miktar=%d"),
			*ResourcePair.Key.ToString(),
			ResourcePair.Value);
	}

	for (const TPair<FObjectKey, TWeakObjectPtr<ABaseBuildingActor>>& BuildingPair : RegisteredBuildings)
	{
		const ABaseBuildingActor* BuildingActor = BuildingPair.Value.Get();
		const UBaseStorageComponent* StorageComponent = BuildingActor ? BuildingActor->GetBaseStorageComponent() : nullptr;
		if (!StorageComponent || !StorageComponent->IsStorageEnabled())
		{
			continue;
		}

		UE_LOG(
			LogBaseBuilding,
			Log,
			TEXT("Depo actor=%s dolu=%d kapasite=%d bos=%d"),
			*GetNameSafe(BuildingActor),
			StorageComponent->GetStoredAmount(),
			StorageComponent->GetCapacity(),
			StorageComponent->GetFreeCapacity());

		TArray<FBaseStorageResourceSnapshot> StorageResources;
		StorageComponent->GetStoredResources(StorageResources);
		for (const FBaseStorageResourceSnapshot& StorageResource : StorageResources)
		{
			UE_LOG(
				LogBaseBuilding,
				Log,
				TEXT("DepoKaynak actor=%s id=%s miktar=%d"),
				*GetNameSafe(BuildingActor),
				*StorageResource.ResourceId.ToString(),
				StorageResource.Amount);
		}
	}

	for (const TPair<FObjectKey, FBaseProductionRuntimeState>& ProductionPair : ProductionStates)
	{
		const ABaseBuildingActor* BuildingActor = ProductionPair.Value.BuildingActor.Get();
		const UProductionRecipeDefinition* RecipeDefinition = ProductionPair.Value.RecipeDefinition.Get();
		const float Progress01 = RecipeDefinition
			? FMath::Clamp(
				ProductionPair.Value.ProgressSeconds / ResolveProductionDurationSeconds(BuildingActor, RecipeDefinition),
				0.0f,
				1.0f)
			: 0.0f;
		UE_LOG(
			LogBaseBuilding,
			Log,
			TEXT("Uretim actor=%s tarif=%s ilerleme=%.2f aktif=%d"),
			*GetNameSafe(BuildingActor),
			RecipeDefinition ? *RecipeDefinition->GetRecipeId().ToString() : TEXT("None"),
			Progress01,
			ProductionPair.Value.bActive ? 1 : 0);
	}
}

int32 UBaseBuildingSubsystem::DebugStartAllDefaultProduction()
{
	int32 StartedCount = 0;

	for (const TPair<FObjectKey, TWeakObjectPtr<ABaseBuildingActor>>& BuildingPair : RegisteredBuildings)
	{
		ABaseBuildingActor* BuildingActor = BuildingPair.Value.Get();
		if (!IsValid(BuildingActor))
		{
			continue;
		}

		if (BuildingActor->StartDefaultProduction())
		{
			++StartedCount;
		}
	}

	UE_LOG(LogBaseBuilding, Log, TEXT("DebugVarsayilanUretimleriBaslat baslatilan=%d"), StartedCount);
	return StartedCount;
}

bool UBaseBuildingSubsystem::ShouldRunForWorld() const
{
	const UWorld* CurrentWorld = GetWorld();
	return CurrentWorld && CurrentWorld->IsGameWorld();
}

bool UBaseBuildingSubsystem::CanBuildingRunRecipe(
	const ABaseBuildingActor* BuildingActor,
	const UProductionRecipeDefinition* RecipeDefinition) const
{
	if (!BuildingActor || !RecipeDefinition)
	{
		return false;
	}

	return RecipeDefinition->CanRunOnBuildingDefinition(BuildingActor->GetBuildingDefinition());
}

bool UBaseBuildingSubsystem::HasStorageNetwork() const
{
	for (const TPair<FObjectKey, TWeakObjectPtr<ABaseBuildingActor>>& BuildingPair : RegisteredBuildings)
	{
		const ABaseBuildingActor* BuildingActor = BuildingPair.Value.Get();
		const UBaseStorageComponent* StorageComponent = BuildingActor ? BuildingActor->GetBaseStorageComponent() : nullptr;
		if (StorageComponent && StorageComponent->IsStorageEnabled())
		{
			return true;
		}
	}

	return false;
}

int32 UBaseBuildingSubsystem::GetStorageFreeCapacity() const
{
	int32 FreeCapacity = 0;
	for (const TPair<FObjectKey, TWeakObjectPtr<ABaseBuildingActor>>& BuildingPair : RegisteredBuildings)
	{
		const ABaseBuildingActor* BuildingActor = BuildingPair.Value.Get();
		const UBaseStorageComponent* StorageComponent = BuildingActor ? BuildingActor->GetBaseStorageComponent() : nullptr;
		if (StorageComponent && StorageComponent->IsStorageEnabled())
		{
			FreeCapacity += StorageComponent->GetFreeCapacity();
		}
	}

	return FreeCapacity;
}

int32 UBaseBuildingSubsystem::GetStorageResourceAmountById(const FName ResourceId) const
{
	if (ResourceId.IsNone())
	{
		return 0;
	}

	int32 StoredAmount = 0;
	for (const TPair<FObjectKey, TWeakObjectPtr<ABaseBuildingActor>>& BuildingPair : RegisteredBuildings)
	{
		const ABaseBuildingActor* BuildingActor = BuildingPair.Value.Get();
		const UBaseStorageComponent* StorageComponent = BuildingActor ? BuildingActor->GetBaseStorageComponent() : nullptr;
		if (StorageComponent && StorageComponent->IsStorageEnabled())
		{
			StoredAmount += StorageComponent->GetResourceAmountById(ResourceId);
		}
	}

	return StoredAmount;
}

int32 UBaseBuildingSubsystem::AddResourceToStorageById(const FName ResourceId, const int32 Amount)
{
	if (ResourceId.IsNone() || Amount <= 0)
	{
		return 0;
	}

	int32 RemainingAmount = Amount;
	for (const TPair<FObjectKey, TWeakObjectPtr<ABaseBuildingActor>>& BuildingPair : RegisteredBuildings)
	{
		ABaseBuildingActor* BuildingActor = BuildingPair.Value.Get();
		UBaseStorageComponent* StorageComponent = BuildingActor ? BuildingActor->GetBaseStorageComponent() : nullptr;
		if (!StorageComponent || !StorageComponent->IsStorageEnabled())
		{
			continue;
		}

		RemainingAmount -= StorageComponent->AddResourceById(ResourceId, RemainingAmount);
		if (RemainingAmount <= 0)
		{
			break;
		}
	}

	return Amount - FMath::Max(0, RemainingAmount);
}

int32 UBaseBuildingSubsystem::ConsumeResourceFromStorageById(const FName ResourceId, const int32 Amount)
{
	if (ResourceId.IsNone() || Amount <= 0)
	{
		return 0;
	}

	int32 RemainingAmount = Amount;
	for (const TPair<FObjectKey, TWeakObjectPtr<ABaseBuildingActor>>& BuildingPair : RegisteredBuildings)
	{
		ABaseBuildingActor* BuildingActor = BuildingPair.Value.Get();
		UBaseStorageComponent* StorageComponent = BuildingActor ? BuildingActor->GetBaseStorageComponent() : nullptr;
		if (!StorageComponent || !StorageComponent->IsStorageEnabled())
		{
			continue;
		}

		RemainingAmount -= StorageComponent->RemoveResourceById(ResourceId, RemainingAmount);
		if (RemainingAmount <= 0)
		{
			break;
		}
	}

	return Amount - FMath::Max(0, RemainingAmount);
}

bool UBaseBuildingSubsystem::TryConsumeResourceAmounts(const TArray<FBaseResourceAmount>& ResourceCosts)
{
	TMap<FName, int32> RequiredAmountsById;
	AccumulateResourceAmounts(ResourceCosts, RequiredAmountsById);

	return TryConsumeResourceMap(RequiredAmountsById);
}

bool UBaseBuildingSubsystem::CanAffordResourceMap(const TMap<FName, int32>& ResourceAmounts) const
{
	for (const TPair<FName, int32>& RequiredAmountPair : ResourceAmounts)
	{
		if (RequiredAmountPair.Key.IsNone() || RequiredAmountPair.Value <= 0)
		{
			continue;
		}

		if (GetResourceAmountById(RequiredAmountPair.Key) < RequiredAmountPair.Value)
		{
			return false;
		}
	}

	return true;
}

bool UBaseBuildingSubsystem::TryConsumeResourceMap(const TMap<FName, int32>& ResourceAmounts)
{
	if (!CanAffordResourceMap(ResourceAmounts))
	{
		return false;
	}

	for (const TPair<FName, int32>& RequiredAmountPair : ResourceAmounts)
	{
		if (!RequiredAmountPair.Key.IsNone() && RequiredAmountPair.Value > 0)
		{
			ConsumeResourceById(RequiredAmountPair.Key, RequiredAmountPair.Value);
		}
	}

	return true;
}

bool UBaseBuildingSubsystem::TryConsumeProductionStartCosts(
	const ABaseBuildingActor* BuildingActor,
	const UProductionRecipeDefinition* RecipeDefinition)
{
	if (!RecipeDefinition)
	{
		return false;
	}

	TMap<FName, int32> RequiredAmountsById;
	AccumulateResourceAmounts(RecipeDefinition->Inputs, RequiredAmountsById);
	AccumulateResourceAmounts(RecipeDefinition->UtilityInputs, RequiredAmountsById);

	const UBuildingDefinition* BuildingDefinition = BuildingActor ? BuildingActor->GetBuildingDefinition() : nullptr;
	const UProductionStationDefinition* StationDefinition = BuildingDefinition ? BuildingDefinition->ProductionStation.Get() : nullptr;
	if (StationDefinition)
	{
		AccumulateResourceAmounts(StationDefinition->StartupCost, RequiredAmountsById);
	}

	return TryConsumeResourceMap(RequiredAmountsById);
}

bool UBaseBuildingSubsystem::TryConsumeRecipeInputs(const UProductionRecipeDefinition* RecipeDefinition)
{
	if (!RecipeDefinition)
	{
		return false;
	}

	TMap<FName, int32> RequiredAmountsById;
	AccumulateResourceAmounts(RecipeDefinition->Inputs, RequiredAmountsById);
	AccumulateResourceAmounts(RecipeDefinition->UtilityInputs, RequiredAmountsById);

	return TryConsumeResourceMap(RequiredAmountsById);
}

bool UBaseBuildingSubsystem::CanStoreResourceMap(const TMap<FName, int32>& CandidateAmountsById) const
{
	if (!HasStorageNetwork())
	{
		return true;
	}

	return GetStorageFreeCapacity() >= SumResourceAmounts(CandidateAmountsById);
}

bool UBaseBuildingSubsystem::CanStoreResourceAmounts(const TArray<FBaseResourceAmount>& ResourceAmounts) const
{
	TMap<FName, int32> CandidateAmountsById;
	AccumulateResourceAmounts(ResourceAmounts, CandidateAmountsById);
	return CanStoreResourceMap(CandidateAmountsById);
}

bool UBaseBuildingSubsystem::CanStoreRecipeOutputs(const UProductionRecipeDefinition* RecipeDefinition) const
{
	if (!RecipeDefinition)
	{
		return false;
	}

	TMap<FName, int32> OutputAmountsById;
	AccumulateResourceAmounts(RecipeDefinition->Outputs, OutputAmountsById);
	AccumulateResourceAmounts(RecipeDefinition->Byproducts, OutputAmountsById);
	return CanStoreResourceMap(OutputAmountsById);
}

bool UBaseBuildingSubsystem::AddResourceMap(const TMap<FName, int32>& AddedAmountsById)
{
	if (!CanStoreResourceMap(AddedAmountsById))
	{
		return false;
	}

	for (const TPair<FName, int32>& ResourcePair : AddedAmountsById)
	{
		if (!ResourcePair.Key.IsNone() && ResourcePair.Value > 0 && !AddResourceById(ResourcePair.Key, ResourcePair.Value))
		{
			return false;
		}
	}

	return true;
}

bool UBaseBuildingSubsystem::AddResourceAmounts(const TArray<FBaseResourceAmount>& ResourceAmounts)
{
	TMap<FName, int32> AddedAmountsById;
	for (const FBaseResourceAmount& ResourceAmount : ResourceAmounts)
	{
		if (ResourceAmount.IsValid())
		{
			AddedAmountsById.FindOrAdd(ResourceAmount.GetResourceId()) += ResourceAmount.Amount;
		}
	}

	return AddResourceMap(AddedAmountsById);
}

bool UBaseBuildingSubsystem::AddRecipeOutputs(const UProductionRecipeDefinition* RecipeDefinition)
{
	if (!RecipeDefinition)
	{
		return false;
	}

	TMap<FName, int32> OutputAmountsById;
	AccumulateResourceAmounts(RecipeDefinition->Outputs, OutputAmountsById);
	AccumulateResourceAmounts(RecipeDefinition->Byproducts, OutputAmountsById);
	return AddResourceMap(OutputAmountsById);
}

float UBaseBuildingSubsystem::ResolveProductionDurationSeconds(
	const ABaseBuildingActor* BuildingActor,
	const UProductionRecipeDefinition* RecipeDefinition) const
{
	if (!RecipeDefinition)
	{
		return 0.01f;
	}

	float SpeedMultiplier = 1.0f;
	const UBuildingDefinition* BuildingDefinition = BuildingActor ? BuildingActor->GetBuildingDefinition() : nullptr;
	const UProductionStationDefinition* StationDefinition = BuildingDefinition ? BuildingDefinition->ProductionStation.Get() : nullptr;
	if (StationDefinition)
	{
		SpeedMultiplier = FMath::Max(0.01f, StationDefinition->ProductionSpeedMultiplier);
	}

	return FMath::Max(0.01f, RecipeDefinition->DurationSeconds / SpeedMultiplier);
}

void UBaseBuildingSubsystem::CompleteProduction(
	const FObjectKey BuildingKey,
	FBaseProductionRuntimeState& RuntimeState)
{
	ABaseBuildingActor* BuildingActor = RuntimeState.BuildingActor.Get();
	UProductionRecipeDefinition* RecipeDefinition = RuntimeState.RecipeDefinition.Get();
	if (!IsValid(BuildingActor) || !IsValid(RecipeDefinition))
	{
		ProductionStates.Remove(BuildingKey);
		return;
	}

	if (!CanStoreRecipeOutputs(RecipeDefinition))
	{
		RuntimeState.ProgressSeconds = ResolveProductionDurationSeconds(BuildingActor, RecipeDefinition);
		if (!RuntimeState.bWaitingForOutputStorage)
		{
			RuntimeState.bWaitingForOutputStorage = true;
			UE_LOG(
				LogBaseBuilding,
				Log,
				TEXT("UretimBekliyor sebep=DepoDolu actor=%s tarif=%s bosKapasite=%d"),
				*GetNameSafe(BuildingActor),
				*RecipeDefinition->GetRecipeId().ToString(),
				GetStorageFreeCapacity());
		}

		return;
	}

	if (!AddRecipeOutputs(RecipeDefinition))
	{
		RuntimeState.ProgressSeconds = ResolveProductionDurationSeconds(BuildingActor, RecipeDefinition);
		RuntimeState.bWaitingForOutputStorage = true;
		return;
	}

	RuntimeState.bWaitingForOutputStorage = false;
	BuildingActor->NotifyProductionCompleted(RecipeDefinition);
	BroadcastProductionOutputsCompleted(RecipeDefinition);
	SubmitBaseBuildingCrimeHeat(GetWorld(), BuildingActor, RecipeDefinition, RecipeDefinition->HeatOnComplete, RecipeDefinition->HeatReason);

	UE_LOG(
		LogBaseBuilding,
		Log,
		TEXT("UretimTamamlandi actor=%s tarif=%s"),
		*GetNameSafe(BuildingActor),
		*RecipeDefinition->GetRecipeId().ToString());

	if (RuntimeState.bLoopRecipe && CanStoreRecipeOutputs(RecipeDefinition) && TryConsumeRecipeInputs(RecipeDefinition))
	{
		RuntimeState.ProgressSeconds = 0.0f;
		RuntimeState.bActive = true;
		RuntimeState.bWaitingForOutputStorage = false;
		BuildingActor->NotifyProductionStarted(RecipeDefinition);
		return;
	}

	const FName StopReason = RuntimeState.bLoopRecipe
		? (CanStoreRecipeOutputs(RecipeDefinition) ? TEXT("GirdiBitti") : TEXT("DepoDolu"))
		: TEXT("Tamamlandi");
	ProductionStates.Remove(BuildingKey);
	BuildingActor->NotifyProductionStopped(RecipeDefinition, StopReason);
}

void UBaseBuildingSubsystem::RemoveInvalidRuntimeState()
{
	for (auto ProductionIt = ProductionStates.CreateIterator(); ProductionIt; ++ProductionIt)
	{
		const FBaseProductionRuntimeState& RuntimeState = ProductionIt.Value();
		if (!RuntimeState.BuildingActor.IsValid() || !RuntimeState.RecipeDefinition.IsValid())
		{
			ProductionIt.RemoveCurrent();
		}
	}

	for (auto BuildingIt = RegisteredBuildings.CreateIterator(); BuildingIt; ++BuildingIt)
	{
		if (!BuildingIt.Value().IsValid())
		{
			BuildingIt.RemoveCurrent();
		}
	}
}

void UBaseBuildingSubsystem::BroadcastResourceAmountChanged(const FName ResourceId)
{
	if (ResourceId.IsNone())
	{
		return;
	}

	OnResourceAmountChanged.Broadcast(ResourceId, GetResourceAmountById(ResourceId));
}

void UBaseBuildingSubsystem::BroadcastProductionOutputsCompleted(const UProductionRecipeDefinition* RecipeDefinition)
{
	if (!RecipeDefinition)
	{
		return;
	}

	auto BroadcastAmounts = [this, RecipeDefinition](const TArray<FBaseResourceAmount>& ResourceAmounts)
	{
		for (const FBaseResourceAmount& ResourceAmount : ResourceAmounts)
		{
			const FName ResourceId = ResourceAmount.GetResourceId();
			if (!ResourceId.IsNone() && ResourceAmount.Amount > 0)
			{
				OnProductionResourceCompleted.Broadcast(RecipeDefinition->GetRecipeId(), ResourceId, ResourceAmount.Amount);
			}
		}
	};

	BroadcastAmounts(RecipeDefinition->Outputs);
	BroadcastAmounts(RecipeDefinition->Byproducts);
}

void UBaseBuildingSubsystem::TryStartRegisteredDefaultProductions()
{
	if (bAutoStartDefaultProductionsInProgress)
	{
		return;
	}

	TGuardValue<bool> AutoStartGuard(bAutoStartDefaultProductionsInProgress, true);

	TArray<TWeakObjectPtr<ABaseBuildingActor>> BuildingActors;
	BuildingActors.Reserve(RegisteredBuildings.Num());
	for (const TPair<FObjectKey, TWeakObjectPtr<ABaseBuildingActor>>& BuildingPair : RegisteredBuildings)
	{
		BuildingActors.Add(BuildingPair.Value);
	}

	for (const TWeakObjectPtr<ABaseBuildingActor>& BuildingActorPtr : BuildingActors)
	{
		ABaseBuildingActor* BuildingActor = BuildingActorPtr.Get();
		if (!IsValid(BuildingActor) || IsProductionActive(BuildingActor))
		{
			continue;
		}

		BuildingActor->StartDefaultProduction();
	}
}

FName UBaseBuildingSubsystem::ResolveResourceId(const UResourceDefinition* ResourceDefinition) const
{
	return ResourceDefinition ? ResourceDefinition->GetResourceId() : NAME_None;
}
