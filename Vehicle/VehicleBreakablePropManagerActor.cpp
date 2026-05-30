#include "MyGame/Vehicle/VehicleBreakablePropManagerActor.h"

#include "CitySample.h"
#include "Components/ActorComponent.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Controller.h"
#include "MyGame/Vehicle/VehicleInteractionDebug.h"
#include "UObject/UObjectGlobals.h"
#include "Vehicles/CitySampleVehicleBase.h"

namespace VehicleBreakablePropManager
{
	static const FName BrokenComponentTag(TEXT("VehicleBreakablePropBroken"));
	static const FName GeneratedProxyComponentTag(TEXT("VehicleBreakablePropProxy"));

	static FVector GetAbsVector(const FVector& Value)
	{
		return FVector(FMath::Abs(Value.X), FMath::Abs(Value.Y), FMath::Abs(Value.Z));
	}

	static float GetMaxExtent(const FVector& Extent)
	{
		return FMath::Max3(Extent.X, Extent.Y, Extent.Z);
	}

	static FVector FlattenVector(const FVector& Value)
	{
		return FVector(Value.X, Value.Y, 0.0f);
	}
}

AVehicleBreakablePropManagerActor::AVehicleBreakablePropManagerActor()
{
	USceneComponent* const SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("VehicleBreakablePropRoot"));
	SceneRoot->SetMobility(EComponentMobility::Static);
	RootComponent = SceneRoot;
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
	bAllowSmallMeshFallback = true;

	IncludeNameTokens = {
		TEXT("Trash"),
		TEXT("street_furniture"),
		TEXT("StreetFurniture"),
		TEXT("Garbage"),
		TEXT("Bin"),
		TEXT("Cone"),
		TEXT("Barricade"),
		TEXT("Barrier"),
		TEXT("Bollard"),
		TEXT("Hydrant"),
		TEXT("Mailbox"),
		TEXT("Parking"),
		TEXT("ParkingMeter"),
		TEXT("Parking_Meter"),
		TEXT("Meter"),
		TEXT("StopSign"),
		TEXT("StreetSign"),
		TEXT("Street_Sign"),
		TEXT("TrafficSign"),
		TEXT("Traffic_Sign"),
		TEXT("Sign"),
		TEXT("BusStop"),
		TEXT("Bench"),
		TEXT("Newsstand"),
		TEXT("PhoneBooth")
	};

	ExcludeNameTokens = {
		TEXT("GroundCollision"),
		TEXT("CollisionCube"),
		TEXT("RoadCollision"),
		TEXT("SidewalkCollision"),
		TEXT("Landscape"),
		TEXT("Building"),
		TEXT("Bldg"),
		TEXT("Facade"),
		TEXT("Wall"),
		TEXT("Roof"),
		TEXT("Road_"),
		TEXT("Sidewalk_"),
		TEXT("Asphalt"),
		TEXT("Lane"),
		TEXT("Mass"),
		TEXT("MassRepresentation"),
		TEXT("MassCrowd"),
		TEXT("ZoneGraph"),
		TEXT("Crowd"),
		TEXT("Wardrobe"),
		TEXT("MassTraffic"),
		TEXT("Vehicle"),
		TEXT("vehCar"),
		TEXT("Skeletal"),
		TEXT("Character"),
		TEXT("NPC"),
		TEXT("GASP"),
		TEXT("MetaHuman"),
		TEXT("Pedestrian"),
		TEXT("Hair"),
		TEXT("FaceMesh"),
		TEXT("Face_"),
		TEXT("_Face"),
		TEXT("Body"),
		TEXT("Head"),
		TEXT("Torso"),
		TEXT("Shirt"),
		TEXT("Jacket"),
		TEXT("Skirt"),
		TEXT("Pants"),
		TEXT("Shoes"),
		TEXT("Oxfords"),
		TEXT("Sneaker"),
		TEXT("Cloth"),
		TEXT("driver"),
		TEXT("Tree"),
		TEXT("Foliage"),
		TEXT("LampPost"),
		TEXT("StreetLight"),
		TEXT("TrafficLight"),
		TEXT("Window"),
		TEXT("Door"),
		TEXT("Arbitrary_Collision")
	};
}

void AVehicleBreakablePropManagerActor::BeginPlay()
{
	Super::BeginPlay();

	SetActorTickEnabled(true);

	RegisterGeneratedProxyRecordsForRuntime();

	if (UWorld* const World = GetWorld())
	{
		const float SafeInterval = FMath::Max(0.01f, VehicleCheckIntervalSeconds);
		World->GetTimerManager().SetTimer(VehicleBreakableUpdateTimerHandle, this, &ThisClass::RunVehicleBreakableUpdate, SafeInterval, true, SafeInterval);
	}

	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("VehicleBreakablePropManager begin manager=%s generatedProxies=%d registered=%d tickCanEver=%d tickEnabled=%d timerActive=%d interval=%.3f logDiagnostics=%d"),
			*GetName(),
			GeneratedProxyRecords.Num(),
			RegisteredProps.Num(),
			PrimaryActorTick.bCanEverTick ? 1 : 0,
			IsActorTickEnabled() ? 1 : 0,
			VehicleBreakableUpdateTimerHandle.IsValid() ? 1 : 0,
			FMath::Max(0.01f, VehicleCheckIntervalSeconds),
			bLogProbeDiagnostics ? 1 : 0));
}

void AVehicleBreakablePropManagerActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* const World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(VehicleBreakableUpdateTimerHandle);
	}

	Super::EndPlay(EndPlayReason);
}

void AVehicleBreakablePropManagerActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
}

void AVehicleBreakablePropManagerActor::RunVehicleBreakableUpdate()
{
	UWorld* const World = GetWorld();
	if (!World)
	{
		return;
	}

	const double CurrentTimeSeconds = World->GetTimeSeconds();
	const float DeltaSeconds = LastVehicleUpdateTimeSeconds > 0.0
		? FMath::Max(KINDA_SMALL_NUMBER, static_cast<float>(CurrentTimeSeconds - LastVehicleUpdateTimeSeconds))
		: FMath::Max(0.01f, VehicleCheckIntervalSeconds);
	LastVehicleUpdateTimeSeconds = CurrentTimeSeconds;

	if (RegisteredProps.Num() == 0 && GeneratedProxyRecords.Num() > 0)
	{
		RegisterGeneratedProxyRecordsForRuntime();
	}

	EvaluateVehicleImpacts(DeltaSeconds);
}

void AVehicleBreakablePropManagerActor::GenerateBreakablePropCollisionProxies()
{
	Modify();
	ClearBreakablePropCollisionProxies();

	UWorld* const World = GetWorld();
	if (!World)
	{
		return;
	}

	int32 ActorsScanned = 0;
	int32 ComponentsScanned = 0;
	int32 InstancesScanned = 0;
	int32 CreatedProxies = 0;
	const int32 SafeMaxProxyCount = FMath::Max(1, MaxGeneratedProxyCount);
	bool bHitProxyLimit = false;

	for (TActorIterator<AActor> ActorIt(World); ActorIt; ++ActorIt)
	{
		AActor* const Actor = *ActorIt;
		if (!IsValid(Actor) || Actor == this || Actor->GetOwner() == this || Actor->IsHidden())
		{
			continue;
		}

		++ActorsScanned;

		TInlineComponentArray<UStaticMeshComponent*> StaticMeshComponents(Actor);
		for (UStaticMeshComponent* StaticMeshComponent : StaticMeshComponents)
		{
			if (GeneratedProxyRecords.Num() >= SafeMaxProxyCount)
			{
				bHitProxyLimit = true;
				break;
			}

			++ComponentsScanned;
			if (!IsValid(StaticMeshComponent) || !StaticMeshComponent->IsRegistered() || !StaticMeshComponent->IsVisible())
			{
				continue;
			}

			UStaticMesh* const StaticMesh = StaticMeshComponent->GetStaticMesh();
			if (!IsValid(StaticMesh) || StaticMeshComponent->ComponentHasTag(VehicleBreakablePropManager::BrokenComponentTag))
			{
				continue;
			}

			if (UInstancedStaticMeshComponent* const InstancedComponent = Cast<UInstancedStaticMeshComponent>(StaticMeshComponent))
			{
				const int32 InstanceCount = InstancedComponent->GetInstanceCount();
				for (int32 InstanceIndex = 0; InstanceIndex < InstanceCount; ++InstanceIndex)
				{
					if (GeneratedProxyRecords.Num() >= SafeMaxProxyCount)
					{
						bHitProxyLimit = true;
						break;
					}

					++InstancesScanned;
					FTransform InstanceTransform;
					if (!InstancedComponent->GetInstanceTransform(InstanceIndex, InstanceTransform, true))
					{
						continue;
					}

					const FBox WorldBounds = BuildStaticMeshWorldBounds(StaticMesh, InstanceTransform);
					if (!WorldBounds.IsValid || !IsInsideScanRadius(WorldBounds.GetCenter()))
					{
						continue;
					}

					if (!ShouldRegisterComponent(InstancedComponent, StaticMesh, WorldBounds.GetExtent()))
					{
						continue;
					}

					if (TryCreateGeneratedProxyRecord(InstancedComponent, InstanceTransform, WorldBounds, InstanceIndex, true))
					{
						++CreatedProxies;
					}
				}
			}
			else
			{
				const FBox WorldBounds = StaticMeshComponent->Bounds.GetBox();
				if (!WorldBounds.IsValid || !IsInsideScanRadius(WorldBounds.GetCenter()))
				{
					continue;
				}

				if (!ShouldRegisterComponent(StaticMeshComponent, StaticMesh, WorldBounds.GetExtent()))
				{
					continue;
				}

				if (TryCreateGeneratedProxyRecord(StaticMeshComponent, StaticMeshComponent->GetComponentTransform(), WorldBounds, INDEX_NONE, false))
				{
					++CreatedProxies;
				}
			}
		}

		if (bHitProxyLimit)
		{
			break;
		}
	}

	RegisterGeneratedProxyRecordsForRuntime();
	MarkPackageDirty();

	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("VehicleBreakablePropManager generated-proxies manager=%s actors=%d components=%d instances=%d created=%d records=%d gridCells=%d max=%d hitLimit=%d scanRadius=%.1f"),
			*GetName(),
			ActorsScanned,
			ComponentsScanned,
			InstancesScanned,
			CreatedProxies,
			GeneratedProxyRecords.Num(),
			SpatialGrid.Num(),
			SafeMaxProxyCount,
			bHitProxyLimit ? 1 : 0,
			ScanRadius));
}

void AVehicleBreakablePropManagerActor::ClearBreakablePropCollisionProxies()
{
	Modify();

	TSet<UBoxComponent*> DestroyedProxyComponents;
	auto DestroyProxyComponent = [this, &DestroyedProxyComponents](UBoxComponent* ProxyComponent)
	{
		if (!IsValid(ProxyComponent) || DestroyedProxyComponents.Contains(ProxyComponent))
		{
			return;
		}

		DestroyedProxyComponents.Add(ProxyComponent);
		ProxyComponent->Modify();
		RemoveInstanceComponent(ProxyComponent);
		ProxyComponent->DestroyComponent();
	};

	for (FVehicleBreakablePropProxyRecord& Record : GeneratedProxyRecords)
	{
		DestroyProxyComponent(Record.ProxyComponent.Get());
	}

	TInlineComponentArray<UBoxComponent*> BoxComponents(this);
	for (UBoxComponent* BoxComponent : BoxComponents)
	{
		if (IsValid(BoxComponent) && BoxComponent->ComponentHasTag(VehicleBreakablePropManager::GeneratedProxyComponentTag))
		{
			DestroyProxyComponent(BoxComponent);
		}
	}

	const int32 ClearedProxyCount = GeneratedProxyRecords.Num();
	GeneratedProxyRecords.Reset();
	RegisteredProps.Reset();
	SpatialGrid.Reset();
	MarkPackageDirty();

	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("VehicleBreakablePropManager cleared-proxies manager=%s cleared=%d"),
			*GetName(),
			ClearedProxyCount));
}

bool AVehicleBreakablePropManagerActor::TryCreateGeneratedProxyRecord(UStaticMeshComponent* SourceComponent, const FTransform& SourceTransform, const FBox& WorldBounds, const int32 SourceInstanceIndex, const bool bSourceInstanced)
{
	if (!IsValid(SourceComponent) || !WorldBounds.IsValid)
	{
		return false;
	}

	UStaticMesh* const StaticMesh = SourceComponent->GetStaticMesh();
	if (!IsValid(StaticMesh))
	{
		return false;
	}

	const FVector BoxExtent = WorldBounds.GetExtent() + FVector(FMath::Max(0.0f, ProxyExtentPadding));
	if (VehicleBreakablePropManager::GetMaxExtent(BoxExtent) <= KINDA_SMALL_NUMBER)
	{
		return false;
	}

	UBoxComponent* const ProxyComponent = NewObject<UBoxComponent>(
		this,
		MakeUniqueObjectName(this, UBoxComponent::StaticClass(), TEXT("VehicleBreakablePropProxy")),
		RF_Transactional);
	if (!IsValid(ProxyComponent))
	{
		return false;
	}

	ProxyComponent->CreationMethod = EComponentCreationMethod::Instance;
	ProxyComponent->SetMobility(EComponentMobility::Static);
	ProxyComponent->SetupAttachment(GetRootComponent());
	ProxyComponent->SetWorldLocation(WorldBounds.GetCenter());
	ProxyComponent->SetWorldRotation(FRotator::ZeroRotator);
	ProxyComponent->SetBoxExtent(BoxExtent, false);
	ProxyComponent->ComponentTags.AddUnique(VehicleBreakablePropManager::GeneratedProxyComponentTag);
	ConfigureGeneratedProxyCollision(ProxyComponent);

	AddInstanceComponent(ProxyComponent);
	ProxyComponent->RegisterComponent();
	ProxyComponent->SetWorldLocation(WorldBounds.GetCenter());
	ProxyComponent->SetWorldRotation(FRotator::ZeroRotator);
	ProxyComponent->SetBoxExtent(BoxExtent, true);

	FVehicleBreakablePropProxyRecord& Record = GeneratedProxyRecords.AddDefaulted_GetRef();
	Record.ProxyComponent = ProxyComponent;
	Record.SourceComponent = SourceComponent;
	Record.StaticMesh = StaticMesh;
	Record.SourceTransform = SourceTransform;
	Record.BoxExtent = BoxExtent;
	Record.SourceInstanceIndex = SourceInstanceIndex;
	Record.bSourceInstanced = bSourceInstanced;
	Record.bBroken = false;

	return true;
}

void AVehicleBreakablePropManagerActor::ConfigureGeneratedProxyCollision(UBoxComponent* ProxyComponent) const
{
	if (!IsValid(ProxyComponent))
	{
		return;
	}

	ProxyComponent->SetHiddenInGame(true);
	ProxyComponent->SetVisibility(false, true);
	ProxyComponent->SetGenerateOverlapEvents(false);
	ProxyComponent->SetCanEverAffectNavigation(false);
	ProxyComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	ProxyComponent->SetCollisionObjectType(ECC_WorldStatic);
	ProxyComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	ProxyComponent->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Block);
}

void AVehicleBreakablePropManagerActor::RegisterGeneratedProxyRecordsForRuntime()
{
	RegisteredProps.Reset();
	SpatialGrid.Reset();

	int32 MissingProxyCount = 0;
	int32 MissingMeshCount = 0;
	int32 MissingSourceCount = 0;
	int32 BrokenCount = 0;
	for (FVehicleBreakablePropProxyRecord& Record : GeneratedProxyRecords)
	{
		if (Record.bBroken)
		{
			++BrokenCount;
			continue;
		}

		UBoxComponent* const ProxyComponent = Record.ProxyComponent.Get();
		if (!IsValid(ProxyComponent))
		{
			++MissingProxyCount;
			continue;
		}

		UStaticMesh* const StaticMesh = Record.StaticMesh.Get();
		if (!IsValid(StaticMesh))
		{
			++MissingMeshCount;
			continue;
		}

		ConfigureGeneratedProxyCollision(ProxyComponent);

		const FVector ProxyCenter = ProxyComponent->GetComponentLocation();
		const FVector ProxyExtent = ProxyComponent->GetScaledBoxExtent();
		const FBox ProxyBounds(ProxyCenter - ProxyExtent, ProxyCenter + ProxyExtent);
		if (!ProxyBounds.IsValid)
		{
			continue;
		}

		UPrimitiveComponent* const SourceComponent = Record.SourceComponent.Get();
		const bool bHasSourceComponent = IsValid(SourceComponent);
		MissingSourceCount += bHasSourceComponent ? 0 : 1;

		FVehicleBreakablePropEntry Entry;
		Entry.Component = bHasSourceComponent ? SourceComponent : Cast<UPrimitiveComponent>(ProxyComponent);
		Entry.ProxyComponent = ProxyComponent;
		Entry.Owner = bHasSourceComponent ? SourceComponent->GetOwner() : this;
		Entry.StaticMesh = StaticMesh;
		Entry.WorldTransform = Record.SourceTransform;
		Entry.WorldBounds = ProxyBounds;
		Entry.InstanceIndex = Record.SourceInstanceIndex;
		Entry.bInstanced = Record.bSourceInstanced && bHasSourceComponent;
		Entry.bBroken = false;
		RegisteredProps.Add(Entry);
	}

	RebuildSpatialGrid();

	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("VehicleBreakablePropManager registered-generated-proxies manager=%s records=%d registered=%d broken=%d missingProxy=%d missingMesh=%d missingSource=%d gridCells=%d"),
			*GetName(),
			GeneratedProxyRecords.Num(),
			RegisteredProps.Num(),
			BrokenCount,
			MissingProxyCount,
			MissingMeshCount,
			MissingSourceCount,
			SpatialGrid.Num()));
}

bool AVehicleBreakablePropManagerActor::ShouldRegisterComponent(const UStaticMeshComponent* StaticMeshComponent, const UStaticMesh* StaticMesh, const FVector& WorldExtent) const
{
	if (!IsValid(StaticMeshComponent) || !IsValid(StaticMesh))
	{
		return false;
	}

	const AActor* const OwnerActor = StaticMeshComponent->GetOwner();
	if (!IsValid(OwnerActor) || OwnerActor == this || OwnerActor->GetOwner() == this || OwnerActor->IsA<ACitySampleVehicleBase>())
	{
		return false;
	}

	if (StaticMeshComponent->GetMobility() != EComponentMobility::Static)
	{
		return false;
	}

	const FString SearchText = BuildComponentSearchText(StaticMeshComponent, StaticMesh);
	if (ContainsAnyToken(SearchText, ExcludeNameTokens))
	{
		return false;
	}

	if (IsLikelyWorldCollisionProxy(StaticMeshComponent))
	{
		return false;
	}

	const float MaxExtent = VehicleBreakablePropManager::GetMaxExtent(WorldExtent);
	if (ContainsAnyToken(SearchText, IncludeNameTokens) && MaxExtent <= ExplicitPropMaxExtent)
	{
		return true;
	}

	return bAllowSmallMeshFallback && MaxExtent <= SmallPropMaxExtent;
}

bool AVehicleBreakablePropManagerActor::IsLikelyWorldCollisionProxy(const UPrimitiveComponent* Component) const
{
	if (!IsValid(Component))
	{
		return true;
	}

	const FBox WorldBounds = Component->Bounds.GetBox();
	const FVector WorldExtent = WorldBounds.GetExtent();
	if (VehicleBreakablePropManager::GetMaxExtent(WorldExtent) > CollisionProxyMaxExtent)
	{
		return true;
	}

	const FString SearchText = Component->GetName() + TEXT(" ") + Component->GetPathName();
	static const TArray<FString> HardCollisionTokens = {
		TEXT("GroundCollision"),
		TEXT("CollisionCube"),
		TEXT("RoadCollision"),
		TEXT("SidewalkCollision"),
		TEXT("Arbitrary_Collision"),
		TEXT("CollisionProxy")
	};

	return ContainsAnyToken(SearchText, HardCollisionTokens);
}

bool AVehicleBreakablePropManagerActor::ContainsAnyToken(const FString& Value, const TArray<FString>& Tokens) const
{
	for (const FString& Token : Tokens)
	{
		if (!Token.IsEmpty() && Value.Contains(Token, ESearchCase::IgnoreCase))
		{
			return true;
		}
	}

	return false;
}

FString AVehicleBreakablePropManagerActor::BuildComponentSearchText(const UStaticMeshComponent* StaticMeshComponent, const UStaticMesh* StaticMesh) const
{
	FString SearchText;
	if (const AActor* const OwnerActor = IsValid(StaticMeshComponent) ? StaticMeshComponent->GetOwner() : nullptr)
	{
		SearchText += OwnerActor->GetName();
		SearchText += TEXT(" ");
		SearchText += OwnerActor->GetPathName();
		SearchText += TEXT(" ");
		for (const FName& Tag : OwnerActor->Tags)
		{
			SearchText += Tag.ToString();
			SearchText += TEXT(" ");
		}
	}

	if (IsValid(StaticMeshComponent))
	{
		SearchText += StaticMeshComponent->GetName();
		SearchText += TEXT(" ");
		SearchText += StaticMeshComponent->GetPathName();
		SearchText += TEXT(" ");
		for (const FName& Tag : StaticMeshComponent->ComponentTags)
		{
			SearchText += Tag.ToString();
			SearchText += TEXT(" ");
		}
	}

	if (IsValid(StaticMesh))
	{
		SearchText += StaticMesh->GetName();
		SearchText += TEXT(" ");
		SearchText += StaticMesh->GetPathName();
	}

	return SearchText;
}

bool AVehicleBreakablePropManagerActor::IsInsideScanRadius(const FVector& WorldLocation) const
{
	if (ScanRadius <= 0.0f)
	{
		return true;
	}

	return FVector::DistSquared2D(WorldLocation, GetActorLocation()) <= FMath::Square(ScanRadius);
}

FBox AVehicleBreakablePropManagerActor::BuildStaticMeshWorldBounds(const UStaticMesh* StaticMesh, const FTransform& WorldTransform) const
{
	if (!IsValid(StaticMesh))
	{
		return FBox(ForceInit);
	}

	const FBoxSphereBounds LocalBounds = StaticMesh->GetBounds();
	const FVector WorldCenter = WorldTransform.TransformPosition(LocalBounds.Origin);
	const FVector AbsScale = VehicleBreakablePropManager::GetAbsVector(WorldTransform.GetScale3D());
	const FVector WorldExtent(
		LocalBounds.BoxExtent.X * AbsScale.X,
		LocalBounds.BoxExtent.Y * AbsScale.Y,
		LocalBounds.BoxExtent.Z * AbsScale.Z);

	return FBox(WorldCenter - WorldExtent, WorldCenter + WorldExtent);
}

void AVehicleBreakablePropManagerActor::RebuildSpatialGrid()
{
	SpatialGrid.Reset();
	for (int32 EntryIndex = 0; EntryIndex < RegisteredProps.Num(); ++EntryIndex)
	{
		AddEntryToSpatialGrid(EntryIndex);
	}
}

void AVehicleBreakablePropManagerActor::AddEntryToSpatialGrid(const int32 EntryIndex)
{
	if (!RegisteredProps.IsValidIndex(EntryIndex) || !RegisteredProps[EntryIndex].WorldBounds.IsValid)
	{
		return;
	}

	const FBox& Bounds = RegisteredProps[EntryIndex].WorldBounds;
	const FIntVector MinCell = ToGridCell(Bounds.Min);
	const FIntVector MaxCell = ToGridCell(Bounds.Max);

	for (int32 X = MinCell.X; X <= MaxCell.X; ++X)
	{
		for (int32 Y = MinCell.Y; Y <= MaxCell.Y; ++Y)
		{
			for (int32 Z = MinCell.Z; Z <= MaxCell.Z; ++Z)
			{
				SpatialGrid.FindOrAdd(FIntVector(X, Y, Z)).Add(EntryIndex);
			}
		}
	}
}

FIntVector AVehicleBreakablePropManagerActor::ToGridCell(const FVector& WorldLocation) const
{
	const float SafeCellSize = FMath::Max(100.0f, SpatialCellSize);
	return FIntVector(
		FMath::FloorToInt(WorldLocation.X / SafeCellSize),
		FMath::FloorToInt(WorldLocation.Y / SafeCellSize),
		FMath::FloorToInt(WorldLocation.Z / SafeCellSize));
}

void AVehicleBreakablePropManagerActor::GatherGridCandidates(const FBox& QueryBounds, TSet<int32>& OutCandidateIndices) const
{
	if (!QueryBounds.IsValid)
	{
		return;
	}

	const FIntVector MinCell = ToGridCell(QueryBounds.Min);
	const FIntVector MaxCell = ToGridCell(QueryBounds.Max);
	for (int32 X = MinCell.X; X <= MaxCell.X; ++X)
	{
		for (int32 Y = MinCell.Y; Y <= MaxCell.Y; ++Y)
		{
			for (int32 Z = MinCell.Z; Z <= MaxCell.Z; ++Z)
			{
				const TArray<int32>* const CellEntries = SpatialGrid.Find(FIntVector(X, Y, Z));
				if (!CellEntries)
				{
					continue;
				}

				for (const int32 EntryIndex : *CellEntries)
				{
					OutCandidateIndices.Add(EntryIndex);
				}
			}
		}
	}
}

void AVehicleBreakablePropManagerActor::EvaluateVehicleImpacts(float DeltaSeconds)
{
	UWorld* const World = GetWorld();
	if (!World)
	{
		return;
	}

	if (RegisteredProps.Num() == 0)
	{
		VehicleInteractionDebug::WriteThrottled(this, TEXT("VehicleBreakablePropManager.EmptyRegistry"), 5.0f, FString::Printf(TEXT("VehicleBreakablePropManager has no registered generated proxies manager=%s records=%d"), *GetName(), GeneratedProxyRecords.Num()));
		return;
	}

	for (auto It = LastVehicleLocations.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid())
		{
			It.RemoveCurrent();
		}
	}

	int32 BreaksThisTick = 0;
	bool bNeedsRegistryRebuild = false;
	int32 VehiclesSeen = 0;
	int32 VehiclesOverSpeed = 0;
	int32 VehiclesWithBounds = 0;
	int32 VehiclesQueried = 0;
	int32 TotalQueryCandidates = 0;
	int32 TotalPreciseCandidates = 0;
	float MaxObservedSpeed = 0.0f;
	FString FastestVehicleName = TEXT("None");
	for (TActorIterator<ACitySampleVehicleBase> VehicleIt(World); VehicleIt; ++VehicleIt)
	{
		ACitySampleVehicleBase* const Vehicle = *VehicleIt;
		if (!IsValid(Vehicle) || (bOnlyPlayerDrivenVehicles && !Vehicle->IsPossessedByPlayer()))
		{
			continue;
		}

		++VehiclesSeen;
		const FVector VehicleVelocity = ResolveVehicleVelocity(Vehicle, DeltaSeconds);
		const float VehicleSpeed = VehicleBreakablePropManager::FlattenVector(VehicleVelocity).Size();
		if (VehicleSpeed > MaxObservedSpeed)
		{
			MaxObservedSpeed = VehicleSpeed;
			FastestVehicleName = Vehicle->GetName();
		}
		if (VehicleSpeed < MinBreakSpeed)
		{
			continue;
		}
		++VehiclesOverSpeed;

		FVector VehicleDirection = VehicleBreakablePropManager::FlattenVector(VehicleVelocity).GetSafeNormal();
		if (VehicleDirection.IsNearlyZero())
		{
			VehicleDirection = VehicleBreakablePropManager::FlattenVector(Vehicle->GetActorForwardVector()).GetSafeNormal();
		}
		if (VehicleDirection.IsNearlyZero())
		{
			continue;
		}

		const FVector VehicleRight = FVector::CrossProduct(FVector::UpVector, VehicleDirection).GetSafeNormal();
		FVector ProbeOrigin = Vehicle->GetActorLocation();
		float VehicleHalfLength = 220.0f;
		float VehicleHalfWidth = 110.0f;
		float VehicleHalfHeight = 90.0f;
		if (!ResolveVehicleProbeBounds(Vehicle, VehicleDirection, VehicleRight, ProbeOrigin, VehicleHalfLength, VehicleHalfWidth, VehicleHalfHeight))
		{
			continue;
		}
		++VehiclesWithBounds;

		const FVector QueryCenter = ProbeOrigin + VehicleDirection * (VehicleHalfLength + FrontProbeLength * 0.5f);
		const float QueryXYExtent = VehicleHalfLength + VehicleHalfWidth + FrontProbeLength + LateralPadding + ExplicitPropMaxExtent;
		const FBox QueryBounds(QueryCenter - FVector(QueryXYExtent, QueryXYExtent, VehicleHalfHeight + VerticalPadding + ExplicitPropMaxExtent), QueryCenter + FVector(QueryXYExtent, QueryXYExtent, VehicleHalfHeight + VerticalPadding + ExplicitPropMaxExtent));

		TSet<int32> CandidateIndices;
		GatherGridCandidates(QueryBounds, CandidateIndices);
		++VehiclesQueried;
		TotalQueryCandidates += CandidateIndices.Num();
		if (CandidateIndices.Num() == 0)
		{
			if (bLogProbeDiagnostics)
			{
				VehicleInteractionDebug::WriteThrottled(
					this,
					FString::Printf(TEXT("VehicleBreakablePropManager.ProbeDiagnostics.%s.%s"), *GetPathName(), *GetPathNameSafe(Vehicle)),
					1.0f,
					FString::Printf(
						TEXT("VehicleBreakablePropManager probe manager=%s vehicle=%s speed=%.1f queryCandidates=0 preciseCandidates=0 probeOrigin=%s halfLength=%.1f halfWidth=%.1f halfHeight=%.1f direction=%s"),
						*GetName(),
						*VehicleInteractionDebug::GetObjectName(Vehicle),
						VehicleSpeed,
						*VehicleInteractionDebug::GetVectorString(ProbeOrigin),
						VehicleHalfLength,
						VehicleHalfWidth,
						VehicleHalfHeight,
						*VehicleInteractionDebug::GetVectorString(VehicleDirection)));
			}
			continue;
		}

		struct FVehicleBreakCandidate
		{
			int32 EntryIndex = INDEX_NONE;
			float ForwardDistance = 0.0f;
		};

		TArray<FVehicleBreakCandidate> Candidates;
		Candidates.Reserve(CandidateIndices.Num());
		for (const int32 EntryIndex : CandidateIndices)
		{
			if (!RegisteredProps.IsValidIndex(EntryIndex) || RegisteredProps[EntryIndex].bBroken)
			{
				continue;
			}

			float ForwardDistance = 0.0f;
			if (IsEntryInsideVehicleProbe(RegisteredProps[EntryIndex], ProbeOrigin, VehicleDirection, VehicleRight, VehicleHalfLength, VehicleHalfWidth, VehicleHalfHeight, ForwardDistance))
			{
				Candidates.Add({ EntryIndex, ForwardDistance });
			}
		}

		if (bLogProbeDiagnostics)
		{
			VehicleInteractionDebug::WriteThrottled(
				this,
				FString::Printf(TEXT("VehicleBreakablePropManager.ProbeDiagnostics.%s.%s"), *GetPathName(), *GetPathNameSafe(Vehicle)),
				1.0f,
				FString::Printf(
					TEXT("VehicleBreakablePropManager probe manager=%s vehicle=%s speed=%.1f queryCandidates=%d preciseCandidates=%d probeOrigin=%s halfLength=%.1f halfWidth=%.1f halfHeight=%.1f direction=%s"),
					*GetName(),
					*VehicleInteractionDebug::GetObjectName(Vehicle),
					VehicleSpeed,
					CandidateIndices.Num(),
					Candidates.Num(),
					*VehicleInteractionDebug::GetVectorString(ProbeOrigin),
					VehicleHalfLength,
					VehicleHalfWidth,
					VehicleHalfHeight,
					*VehicleInteractionDebug::GetVectorString(VehicleDirection)));
		}
		TotalPreciseCandidates += Candidates.Num();

		Candidates.Sort([](const FVehicleBreakCandidate& Left, const FVehicleBreakCandidate& Right)
		{
			return Left.ForwardDistance < Right.ForwardDistance;
		});

		for (const FVehicleBreakCandidate& Candidate : Candidates)
		{
			if (BreaksThisTick >= MaxBreaksPerTick)
			{
				break;
			}

			bool bEntryNeedsRegistryRebuild = false;
			if (TryBreakEntry(Candidate.EntryIndex, Vehicle, VehicleVelocity, bEntryNeedsRegistryRebuild))
			{
				++BreaksThisTick;
				bNeedsRegistryRebuild |= bEntryNeedsRegistryRebuild;
				if (bEntryNeedsRegistryRebuild)
				{
					break;
				}
			}
		}

		if (BreaksThisTick >= MaxBreaksPerTick || bNeedsRegistryRebuild)
		{
			break;
		}
	}

	VehicleInteractionDebug::WriteThrottled(
		this,
		FString::Printf(TEXT("VehicleBreakablePropManager.TickSummary.%s"), *GetPathName()),
		1.0f,
		FString::Printf(
			TEXT("VehicleBreakablePropManager tick manager=%s registered=%d vehicles=%d overSpeed=%d withBounds=%d queried=%d queryCandidates=%d preciseCandidates=%d breaks=%d maxSpeed=%.1f fastestVehicle=%s minBreakSpeed=%.1f"),
			*GetName(),
			RegisteredProps.Num(),
			VehiclesSeen,
			VehiclesOverSpeed,
			VehiclesWithBounds,
			VehiclesQueried,
			TotalQueryCandidates,
			TotalPreciseCandidates,
			BreaksThisTick,
			MaxObservedSpeed,
			*FastestVehicleName,
			MinBreakSpeed));

	if (bNeedsRegistryRebuild)
	{
		RebuildSpatialGrid();
	}
}

FVector AVehicleBreakablePropManagerActor::ResolveVehicleVelocity(ACitySampleVehicleBase* Vehicle, float DeltaSeconds)
{
	if (!IsValid(Vehicle))
	{
		return FVector::ZeroVector;
	}

	FVector BestVelocity = Vehicle->GetVelocity();

	if (UPrimitiveComponent* const RootPrimitive = Cast<UPrimitiveComponent>(Vehicle->GetRootComponent()))
	{
		const FVector PhysicsVelocity = RootPrimitive->GetPhysicsLinearVelocity();
		if (PhysicsVelocity.SizeSquared2D() > BestVelocity.SizeSquared2D())
		{
			BestVelocity = PhysicsVelocity;
		}
	}

	const FVector CurrentLocation = Vehicle->GetActorLocation();
	FVector& LastLocation = LastVehicleLocations.FindOrAdd(Vehicle);
	if (!LastLocation.IsNearlyZero() && DeltaSeconds > KINDA_SMALL_NUMBER)
	{
		const FVector MeasuredVelocity = (CurrentLocation - LastLocation) / DeltaSeconds;
		if (MeasuredVelocity.SizeSquared2D() > BestVelocity.SizeSquared2D())
		{
			BestVelocity = MeasuredVelocity;
		}
	}
	LastLocation = CurrentLocation;

	return BestVelocity;
}

bool AVehicleBreakablePropManagerActor::ResolveVehicleProbeBounds(ACitySampleVehicleBase* Vehicle, const FVector& VehicleDirection, const FVector& VehicleRight, FVector& OutOrigin, float& OutHalfLength, float& OutHalfWidth, float& OutHalfHeight) const
{
	if (!IsValid(Vehicle))
	{
		return false;
	}

	FBox Bounds(ForceInit);
	if (const USkeletalMeshComponent* const MeshComponent = Vehicle->GetMesh())
	{
		const FBox MeshBounds = MeshComponent->Bounds.GetBox();
		if (MeshBounds.IsValid)
		{
			Bounds = MeshBounds;
		}
	}

	if (!Bounds.IsValid)
	{
		FVector ActorBoundsOrigin;
		FVector ActorBoundsExtent;
		Vehicle->GetActorBounds(false, ActorBoundsOrigin, ActorBoundsExtent);
		Bounds = FBox(ActorBoundsOrigin - ActorBoundsExtent, ActorBoundsOrigin + ActorBoundsExtent);
	}

	if (!Bounds.IsValid)
	{
		return false;
	}

	const FVector BoundsExtent = Bounds.GetExtent();
	OutOrigin = Bounds.GetCenter();
	OutHalfLength = FMath::Max(120.0f, ProjectExtentOntoAxis(VehicleDirection, BoundsExtent));
	OutHalfWidth = FMath::Max(65.0f, ProjectExtentOntoAxis(VehicleRight, BoundsExtent));
	OutHalfHeight = FMath::Max(60.0f, BoundsExtent.Z);
	return true;
}

bool AVehicleBreakablePropManagerActor::IsEntryInsideVehicleProbe(const FVehicleBreakablePropEntry& Entry, const FVector& VehicleOrigin, const FVector& VehicleDirection, const FVector& VehicleRight, float VehicleHalfLength, float VehicleHalfWidth, float VehicleHalfHeight, float& OutForwardDistance) const
{
	if (!Entry.WorldBounds.IsValid)
	{
		return false;
	}

	const FVector EntryCenter = Entry.WorldBounds.GetCenter();
	const FVector EntryExtent = Entry.WorldBounds.GetExtent();
	const FVector ToEntry = EntryCenter - VehicleOrigin;
	const float ForwardDistance = FVector::DotProduct(ToEntry, VehicleDirection);
	const float LateralDistance = FMath::Abs(FVector::DotProduct(ToEntry, VehicleRight));
	const float ForwardExtent = ProjectExtentOntoAxis(VehicleDirection, EntryExtent);
	const float LateralExtent = ProjectExtentOntoAxis(VehicleRight, EntryExtent);

	const float ProbeStart = -VehicleHalfLength * 0.25f;
	const float ProbeEnd = VehicleHalfLength + FrontProbeLength;
	if (ForwardDistance + ForwardExtent < ProbeStart || ForwardDistance - ForwardExtent > ProbeEnd)
	{
		return false;
	}

	if (LateralDistance - LateralExtent > VehicleHalfWidth + LateralPadding)
	{
		return false;
	}

	const float VehicleMinZ = VehicleOrigin.Z - VehicleHalfHeight - VerticalPadding;
	const float VehicleMaxZ = VehicleOrigin.Z + VehicleHalfHeight + VerticalPadding;
	if (Entry.WorldBounds.Max.Z < VehicleMinZ || Entry.WorldBounds.Min.Z > VehicleMaxZ)
	{
		return false;
	}

	OutForwardDistance = ForwardDistance;
	return true;
}

bool AVehicleBreakablePropManagerActor::TryBreakEntry(const int32 EntryIndex, ACitySampleVehicleBase* Vehicle, const FVector& VehicleVelocity, bool& bOutNeedsRegistryRebuild)
{
	bOutNeedsRegistryRebuild = false;
	if (!RegisteredProps.IsValidIndex(EntryIndex))
	{
		return false;
	}

	FVehicleBreakablePropEntry& Entry = RegisteredProps[EntryIndex];
	if (Entry.bBroken || !Entry.StaticMesh.IsValid() || (!Entry.Component.IsValid() && !Entry.ProxyComponent.IsValid()))
	{
		return false;
	}

	const bool bGeneratedProxyEntry = Entry.ProxyComponent.IsValid();
	const FTransform SourceTransform = Entry.WorldTransform;
	UStaticMesh* const StaticMesh = Entry.StaticMesh.Get();
	AStaticMeshActor* const DebrisActor = SpawnDebrisActor(StaticMesh, SourceTransform, VehicleVelocity);
	if (!IsValid(DebrisActor))
	{
		return false;
	}

	if (Entry.bInstanced)
	{
		UInstancedStaticMeshComponent* const InstancedComponent = Cast<UInstancedStaticMeshComponent>(Entry.Component.Get());
		if (IsValid(InstancedComponent) && InstancedComponent->RemoveInstance(Entry.InstanceIndex))
		{
			for (FVehicleBreakablePropProxyRecord& Record : GeneratedProxyRecords)
			{
				if (Record.SourceComponent.Get() == InstancedComponent && Record.SourceInstanceIndex > Entry.InstanceIndex)
				{
					--Record.SourceInstanceIndex;
				}
			}

			for (FVehicleBreakablePropEntry& OtherEntry : RegisteredProps)
			{
				if (OtherEntry.Component.Get() == InstancedComponent && OtherEntry.InstanceIndex > Entry.InstanceIndex)
				{
					--OtherEntry.InstanceIndex;
				}
			}
		}
		else if (!bGeneratedProxyEntry)
		{
			DebrisActor->Destroy();
			return false;
		}
	}
	else
	{
		if (UPrimitiveComponent* const Component = Entry.Component.Get())
		{
			if (Component != Entry.ProxyComponent.Get())
			{
				Component->ComponentTags.AddUnique(VehicleBreakablePropManager::BrokenComponentTag);
				Component->SetVisibility(false, true);
				Component->SetHiddenInGame(true, true);
				Component->SetGenerateOverlapEvents(false);
				Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			}
		}
	}

	if (UPrimitiveComponent* const ProxyComponent = Entry.ProxyComponent.Get())
	{
		ProxyComponent->ComponentTags.AddUnique(VehicleBreakablePropManager::BrokenComponentTag);
		ProxyComponent->SetVisibility(false, true);
		ProxyComponent->SetHiddenInGame(true, true);
		ProxyComponent->SetGenerateOverlapEvents(false);
		ProxyComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	Entry.bBroken = true;
	for (FVehicleBreakablePropProxyRecord& Record : GeneratedProxyRecords)
	{
		if (Record.ProxyComponent.Get() == Entry.ProxyComponent.Get())
		{
			Record.bBroken = true;
			break;
		}
	}

	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("VehicleBreakablePropManager broke prop manager=%s vehicle=%s mesh=%s instanced=%d speed=%.1f location=%s"),
			*GetName(),
			*VehicleInteractionDebug::GetObjectName(Vehicle),
			*VehicleInteractionDebug::GetObjectName(StaticMesh),
			Entry.bInstanced ? 1 : 0,
			VehicleBreakablePropManager::FlattenVector(VehicleVelocity).Size(),
			*VehicleInteractionDebug::GetVectorString(SourceTransform.GetLocation())));

	return true;
}

AStaticMeshActor* AVehicleBreakablePropManagerActor::SpawnDebrisActor(UStaticMesh* StaticMesh, const FTransform& SourceTransform, const FVector& VehicleVelocity)
{
	if (!IsValid(StaticMesh))
	{
		return nullptr;
	}

	UWorld* const World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AStaticMeshActor* const DebrisActor = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), SourceTransform, SpawnParameters);
	if (!IsValid(DebrisActor))
	{
		return nullptr;
	}

	DebrisActor->SetMobility(EComponentMobility::Movable);
	DebrisActor->SetLifeSpan(DebrisLifetime);

	UStaticMeshComponent* const DebrisComponent = DebrisActor->GetStaticMeshComponent();
	if (!IsValid(DebrisComponent))
	{
		DebrisActor->Destroy();
		return nullptr;
	}

	DebrisComponent->SetMobility(EComponentMobility::Movable);
	DebrisComponent->SetStaticMesh(StaticMesh);
	DebrisComponent->SetWorldTransform(SourceTransform);
	DebrisComponent->SetCollisionProfileName(UCollisionProfile::PhysicsActor_ProfileName);
	DebrisComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	DebrisComponent->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Ignore);
	DebrisComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	DebrisComponent->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	DebrisComponent->SetSimulatePhysics(true);
	DebrisComponent->SetEnableGravity(true);
	DebrisComponent->WakeAllRigidBodies();

	const FVector FlatVehicleVelocity = VehicleBreakablePropManager::FlattenVector(VehicleVelocity);
	FVector ImpulseVelocity = FlatVehicleVelocity * LinearImpulseScale;
	if (!ImpulseVelocity.IsNearlyZero())
	{
		ImpulseVelocity = ImpulseVelocity.GetClampedToSize(MinLinearVelocityChange, MaxLinearVelocityChange);
	}
	ImpulseVelocity.Z = FMath::Clamp(FlatVehicleVelocity.Size() * UpwardVelocityChangeScale, 0.0f, MaxUpwardVelocityChange);

	DebrisComponent->AddImpulse(ImpulseVelocity, NAME_None, true);
	const FVector AngularVelocity(
		FMath::FRandRange(-AngularVelocityChange, AngularVelocityChange),
		FMath::FRandRange(-AngularVelocityChange, AngularVelocityChange),
		FMath::FRandRange(-AngularVelocityChange, AngularVelocityChange));
	DebrisComponent->SetPhysicsAngularVelocityInDegrees(AngularVelocity);

	return DebrisActor;
}

float AVehicleBreakablePropManagerActor::ProjectExtentOntoAxis(const FVector& Axis, const FVector& BoxExtent) const
{
	const FVector AbsAxis = VehicleBreakablePropManager::GetAbsVector(Axis);
	return FVector::DotProduct(AbsAxis, BoxExtent);
}
