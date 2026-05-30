#include "MyGame/BaseBuilding/Actors/BaseBuildingActor.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/World.h"
#include "Game/CitySampleInteractionComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "MyGame/BaseBuilding/Components/BaseStorageComponent.h"
#include "MyGame/BaseBuilding/Data/BuildingDefinition.h"
#include "MyGame/BaseBuilding/Data/ProductionStationDefinition.h"
#include "MyGame/BaseBuilding/Data/ProductionRecipeDefinition.h"
#include "MyGame/BaseBuilding/Runtime/BaseBuildingSubsystem.h"
#include "MyGame/BaseBuilding/UI/BaseBuildingConstructionStatusWidget.h"

ABaseBuildingActor::ABaseBuildingActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	SceneRootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRootComponent);

	BuildingMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BuildingMesh"));
	BuildingMeshComponent->SetupAttachment(SceneRootComponent);
	BuildingMeshComponent->SetCollisionProfileName(TEXT("BlockAll"));

	InteractionComponent = CreateDefaultSubobject<UCitySampleInteractionComponent>(TEXT("Interaction"));
	InteractionComponent->SetupAttachment(SceneRootComponent);
	InteractionComponent->SetInteractable(false);
	InteractionComponent->bHasVisiblePrompt = false;

	ConstructionStatusWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("ConstructionStatusWidget"));
	ConstructionStatusWidgetComponent->SetupAttachment(SceneRootComponent);
	ConstructionStatusWidgetComponent->SetWidgetSpace(EWidgetSpace::Screen);
	ConstructionStatusWidgetComponent->SetDrawSize(FVector2D(320.0f, 160.0f));
	ConstructionStatusWidgetComponent->SetPivot(FVector2D(0.5f, 1.0f));
	ConstructionStatusWidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ConstructionStatusWidgetComponent->SetGenerateOverlapEvents(false);
	ConstructionStatusWidgetComponent->SetHiddenInGame(true);
	ConstructionStatusWidgetComponent->SetVisibility(false);

	BaseStorageComponent = CreateDefaultSubobject<UBaseStorageComponent>(TEXT("BaseStorage"));
}

void ABaseBuildingActor::BeginPlay()
{
	Super::BeginPlay();

	CurrentHealth = GetMaxHealth();
	ConfigureStorageFromDefinition();

	if (!HologramOverlayMaterial)
	{
		ResolveHologramOverlayMaterial();
	}
	ResolveConstructionStatusWidgetClass();
	UpdateConstructionStatusWidgetLocation();
	UpdateConstructionStatusWidgetVisibility();

	if (IsConstructionStateActive())
	{
		if (BuildingState == EBaseBuildingState::UnderConstruction)
		{
			SetActorTickEnabled(true);
		}
		else
		{
			ApplyConstructionVisual(WaitingForResourcesColor);
		}
		return;
	}

	if (bRegisterOnBeginPlay)
	{
		RegisterWithBaseBuildingSubsystem();
	}

	const bool bDefinitionAllowsAutoStart =
		!BuildingDefinition || BuildingDefinition->bAutoStartDefaultRecipe || DefaultRecipeOverride != nullptr;
	if (bStartDefaultProductionOnBeginPlay && bDefinitionAllowsAutoStart)
	{
		StartDefaultProduction();
	}
}

void ABaseBuildingActor::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (BuildingState != EBaseBuildingState::UnderConstruction)
	{
		return;
	}

	const float BuildDuration = BuildingDefinition ? FMath::Max(0.01f, BuildingDefinition->BuildDurationSeconds) : 0.01f;
	ConstructionProgressSeconds += FMath::Max(0.0f, DeltaSeconds);
	if (ConstructionProgressSeconds >= BuildDuration)
	{
		CompleteConstruction();
	}
}

void ABaseBuildingActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnregisterFromBaseBuildingSubsystem();
	Super::EndPlay(EndPlayReason);
}

float ABaseBuildingActor::TakeDamage(
	const float DamageAmount,
	FDamageEvent const& DamageEvent,
	AController* EventInstigator,
	AActor* DamageCauser)
{
	const float AppliedDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	ApplyBuildingDamage(AppliedDamage > 0.0f ? AppliedDamage : DamageAmount, DamageCauser);
	return AppliedDamage;
}

void ABaseBuildingActor::InitializeBaseBuilding(
	UBuildingDefinition* InBuildingDefinition,
	UProductionRecipeDefinition* InDefaultRecipeOverride,
	const bool bStartProduction)
{
	BuildingDefinition = InBuildingDefinition;
	DefaultRecipeOverride = InDefaultRecipeOverride;
	CurrentHealth = GetMaxHealth();
	ConfigureStorageFromDefinition();

	if (HasActorBegunPlay())
	{
		RegisterWithBaseBuildingSubsystem();

		if (bStartProduction)
		{
			StartDefaultProduction();
		}
	}
}

void ABaseBuildingActor::InitializeAsConstruction(UBuildingDefinition* InBuildingDefinition)
{
	BuildingDefinition = InBuildingDefinition;
	DefaultRecipeOverride = nullptr;
	CurrentHealth = GetMaxHealth();
	ConfigureStorageFromDefinition();
	ConstructionProgressSeconds = 0.0f;
	SuppliedConstructionResources.Reset();
	OriginalBuildingMaterials.Reset();
	RuntimeHologramMaterials.Reset();
	bOriginalForceDisableNanite = false;
	bOriginalForceDisableNaniteCached = false;

	bRegisterOnBeginPlay = false;
	bStartDefaultProductionOnBeginPlay = false;

	if (BuildingDefinition && BuildingDefinition->PreviewMesh.IsValid())
	{
		BuildingMeshComponent->SetStaticMesh(BuildingDefinition->PreviewMesh.Get());
	}
	else if (BuildingDefinition && BuildingDefinition->PreviewMesh.ToSoftObjectPath().IsValid())
	{
		BuildingMeshComponent->SetStaticMesh(BuildingDefinition->PreviewMesh.LoadSynchronous());
	}

	CacheOriginalBuildingMaterials();
	UpdateConstructionStatusWidgetLocation();
	SetBuildingState(EBaseBuildingState::WaitingForResources);
	ApplyConstructionVisual(WaitingForResourcesColor);
	UpdateConstructionStatusWidgetVisibility();

	if (AreConstructionResourcesComplete())
	{
		BeginConstructionTimer();
	}
}

int32 ABaseBuildingActor::DepositConstructionResourcesFromSubsystem()
{
	if (!IsConstructionStateActive() || BuildingState == EBaseBuildingState::UnderConstruction)
	{
		return 0;
	}

	UWorld* OwningWorld = GetWorld();
	UBaseBuildingSubsystem* BaseSubsystem = OwningWorld ? OwningWorld->GetSubsystem<UBaseBuildingSubsystem>() : nullptr;
	if (!BaseSubsystem || !BuildingDefinition)
	{
		return 0;
	}

	int32 DepositedTotal = 0;
	for (const FBaseResourceAmount& RequiredResource : BuildingDefinition->BuildCost)
	{
		const FName ResourceId = RequiredResource.GetResourceId();
		const int32 RequiredAmount = FMath::Max(0, RequiredResource.Amount);
		if (ResourceId.IsNone() || RequiredAmount <= 0)
		{
			continue;
		}

		const int32 CurrentSupplied = GetSuppliedConstructionAmount(ResourceId);
		const int32 MissingAmount = FMath::Max(0, RequiredAmount - CurrentSupplied);
		if (MissingAmount <= 0)
		{
			continue;
		}

		const int32 AvailableAmount = BaseSubsystem->GetResourceAmountById(ResourceId);
		const int32 DepositAmount = FMath::Min(MissingAmount, AvailableAmount);
		if (DepositAmount <= 0 || !BaseSubsystem->ConsumeResourceById(ResourceId, DepositAmount))
		{
			continue;
		}

		SetSuppliedConstructionAmount(ResourceId, CurrentSupplied + DepositAmount);
		DepositedTotal += DepositAmount;
	}

	if (DepositedTotal > 0)
	{
		UE_LOG(
			LogBaseBuilding,
			Log,
			TEXT("InsaKaynagiAktarildi actor=%s miktar=%d tamam=%d"),
			*GetNameSafe(this),
			DepositedTotal,
			AreConstructionResourcesComplete() ? 1 : 0);
		K2_OnConstructionResourcesDeposited();
		UpdateConstructionStatusWidgetVisibility();
	}

	if (AreConstructionResourcesComplete())
	{
		BeginConstructionTimer();
	}

	return DepositedTotal;
}

bool ABaseBuildingActor::AreConstructionResourcesComplete() const
{
	if (!BuildingDefinition)
	{
		return false;
	}

	bool bHasValidCost = false;
	for (const FBaseResourceAmount& RequiredResource : BuildingDefinition->BuildCost)
	{
		const FName ResourceId = RequiredResource.GetResourceId();
		const int32 RequiredAmount = FMath::Max(0, RequiredResource.Amount);
		if (ResourceId.IsNone() || RequiredAmount <= 0)
		{
			continue;
		}

		bHasValidCost = true;
		if (GetSuppliedConstructionAmount(ResourceId) < RequiredAmount)
		{
			return false;
		}
	}

	return bHasValidCost;
}

bool ABaseBuildingActor::IsConstructionStateActive() const
{
	return BuildingState == EBaseBuildingState::WaitingForResources ||
		BuildingState == EBaseBuildingState::UnderConstruction;
}

bool ABaseBuildingActor::IsWaitingForConstructionResources() const
{
	return BuildingState == EBaseBuildingState::WaitingForResources;
}

float ABaseBuildingActor::GetConstructionProgress01() const
{
	if (BuildingState != EBaseBuildingState::UnderConstruction || !BuildingDefinition)
	{
		return 0.0f;
	}

	return FMath::Clamp(
		ConstructionProgressSeconds / FMath::Max(0.01f, BuildingDefinition->BuildDurationSeconds),
		0.0f,
		1.0f);
}

void ABaseBuildingActor::GetConstructionResourceStatus(TArray<FBaseBuildingConstructionResourceStatus>& OutStatuses) const
{
	OutStatuses.Reset();
	if (!BuildingDefinition)
	{
		return;
	}

	for (const FBaseResourceAmount& RequiredResource : BuildingDefinition->BuildCost)
	{
		const FName ResourceId = RequiredResource.GetResourceId();
		const int32 RequiredAmount = FMath::Max(0, RequiredResource.Amount);
		if (ResourceId.IsNone() || RequiredAmount <= 0)
		{
			continue;
		}

		FBaseBuildingConstructionResourceStatus& Status = OutStatuses.AddDefaulted_GetRef();
		Status.ResourceId = ResourceId;
		Status.RequiredAmount = RequiredAmount;
		Status.SuppliedAmount = GetSuppliedConstructionAmount(ResourceId);
		Status.RemainingAmount = FMath::Max(0, RequiredAmount - Status.SuppliedAmount);
	}
}

bool ABaseBuildingActor::RegisterWithBaseBuildingSubsystem()
{
	if (bRegisteredWithSubsystem || BuildingState == EBaseBuildingState::Destroyed || IsConstructionStateActive())
	{
		return bRegisteredWithSubsystem;
	}

	UWorld* OwningWorld = GetWorld();
	UBaseBuildingSubsystem* BaseSubsystem = OwningWorld ? OwningWorld->GetSubsystem<UBaseBuildingSubsystem>() : nullptr;
	if (!BaseSubsystem || !BaseSubsystem->RegisterBuilding(this))
	{
		SetBuildingState(EBaseBuildingState::Disabled);
		return false;
	}

	bRegisteredWithSubsystem = true;
	SetBuildingState(EBaseBuildingState::Operational);
	return true;
}

void ABaseBuildingActor::UnregisterFromBaseBuildingSubsystem()
{
	if (!bRegisteredWithSubsystem)
	{
		return;
	}

	UWorld* OwningWorld = GetWorld();
	if (UBaseBuildingSubsystem* BaseSubsystem = OwningWorld ? OwningWorld->GetSubsystem<UBaseBuildingSubsystem>() : nullptr)
	{
		BaseSubsystem->UnregisterBuilding(this);
	}

	bRegisteredWithSubsystem = false;
	if (BuildingState != EBaseBuildingState::Destroyed)
	{
		SetBuildingState(EBaseBuildingState::Unregistered);
	}
}

bool ABaseBuildingActor::StartDefaultProduction()
{
	if (BuildingState == EBaseBuildingState::Destroyed || IsConstructionStateActive())
	{
		return false;
	}

	UProductionRecipeDefinition* RecipeDefinition = GetDefaultProductionRecipe();
	if (!RecipeDefinition)
	{
		return false;
	}

	UWorld* OwningWorld = GetWorld();
	UBaseBuildingSubsystem* BaseSubsystem = OwningWorld ? OwningWorld->GetSubsystem<UBaseBuildingSubsystem>() : nullptr;
	return BaseSubsystem ? BaseSubsystem->StartProduction(this, RecipeDefinition, RecipeDefinition->bLoopByDefault) : false;
}

void ABaseBuildingActor::StopProduction()
{
	UWorld* OwningWorld = GetWorld();
	if (UBaseBuildingSubsystem* BaseSubsystem = OwningWorld ? OwningWorld->GetSubsystem<UBaseBuildingSubsystem>() : nullptr)
	{
		BaseSubsystem->StopProduction(this, TEXT("AktordenDurduruldu"));
	}
}

UProductionRecipeDefinition* ABaseBuildingActor::GetDefaultProductionRecipe() const
{
	if (DefaultRecipeOverride)
	{
		return DefaultRecipeOverride;
	}

	return BuildingDefinition ? BuildingDefinition->DefaultRecipe : nullptr;
}

float ABaseBuildingActor::GetMaxHealth() const
{
	return BuildingDefinition ? FMath::Max(1.0f, BuildingDefinition->MaxHealth) : 100.0f;
}

void ABaseBuildingActor::ApplyBuildingDamage(const float DamageAmount, AActor* /*DamageCauser*/)
{
	if (DamageAmount <= 0.0f || BuildingState == EBaseBuildingState::Destroyed)
	{
		return;
	}

	CurrentHealth = FMath::Clamp(CurrentHealth - DamageAmount, 0.0f, GetMaxHealth());
	if (CurrentHealth > 0.0f)
	{
		return;
	}

	StopProduction();
	UnregisterFromBaseBuildingSubsystem();
	SetBuildingState(EBaseBuildingState::Destroyed);
	SetActorEnableCollision(false);
}

void ABaseBuildingActor::NotifyProductionStarted(const UProductionRecipeDefinition* RecipeDefinition)
{
	K2_OnProductionStarted(RecipeDefinition);
}

void ABaseBuildingActor::NotifyProductionCompleted(const UProductionRecipeDefinition* RecipeDefinition)
{
	K2_OnProductionCompleted(RecipeDefinition);
}

void ABaseBuildingActor::NotifyProductionStopped(
	const UProductionRecipeDefinition* RecipeDefinition,
	const FName StopReason)
{
	K2_OnProductionStopped(RecipeDefinition, StopReason);
}

void ABaseBuildingActor::SetBuildingState(const EBaseBuildingState NewState)
{
	if (BuildingState == NewState)
	{
		return;
	}

	BuildingState = NewState;
	K2_OnBuildingStateChanged(NewState);
	UpdateConstructionStatusWidgetVisibility();
}

void ABaseBuildingActor::BeginConstructionTimer()
{
	if (BuildingState == EBaseBuildingState::UnderConstruction)
	{
		return;
	}

	ConstructionProgressSeconds = 0.0f;
	SetBuildingState(EBaseBuildingState::UnderConstruction);
	ApplyConstructionVisual(UnderConstructionColor);
	SetActorTickEnabled(true);
	K2_OnConstructionStarted();

	UE_LOG(
		LogBaseBuilding,
		Log,
		TEXT("InsaBasladi actor=%s bina=%s sure=%.2f"),
		*GetNameSafe(this),
		BuildingDefinition ? *BuildingDefinition->GetBuildingId().ToString() : TEXT("None"),
		BuildingDefinition ? BuildingDefinition->BuildDurationSeconds : 0.0f);
}

void ABaseBuildingActor::CompleteConstruction()
{
	SetActorTickEnabled(false);
	ConstructionProgressSeconds = 0.0f;
	ClearConstructionVisual();

	SetBuildingState(EBaseBuildingState::Unregistered);
	bRegisterOnBeginPlay = true;
	bStartDefaultProductionOnBeginPlay = true;

	ConfigureStorageFromDefinition();
	RegisterWithBaseBuildingSubsystem();
	StartDefaultProduction();
	K2_OnConstructionCompleted();

	UE_LOG(
		LogBaseBuilding,
		Log,
		TEXT("InsaTamamlandi actor=%s bina=%s"),
		*GetNameSafe(this),
		BuildingDefinition ? *BuildingDefinition->GetBuildingId().ToString() : TEXT("None"));
}

void ABaseBuildingActor::ApplyConstructionVisual(const FLinearColor& Color)
{
	if (!BuildingMeshComponent)
	{
		return;
	}

	if (!HologramOverlayMaterial)
	{
		ResolveHologramOverlayMaterial();
	}

	if (HologramOverlayMaterial)
	{
		BuildingMeshComponent->SetForceDisableNanite(true);
		const int32 MaterialCount = BuildingMeshComponent->GetNumMaterials();
		if (RuntimeHologramMaterials.Num() != MaterialCount)
		{
			RebuildConstructionMaterials(Color);
		}

		if (RuntimeHologramMaterials.Num() > 0)
		{
			ApplyConstructionColorToRuntimeMaterials(Color);
			return;
		}
	}

	BuildingMeshComponent->SetOverlayMaterial(nullptr);
	BuildingMeshComponent->SetVectorParameterValueOnMaterials(TEXT("HologramColor"), FVector(Color.R, Color.G, Color.B));
	BuildingMeshComponent->SetVectorParameterValueOnMaterials(TEXT("BaseColor"), FVector(Color.R, Color.G, Color.B));
	BuildingMeshComponent->SetScalarParameterValueOnMaterials(TEXT("Opacity"), FMath::Clamp(Color.A, 0.05f, 1.0f));
}

void ABaseBuildingActor::ClearConstructionVisual()
{
	if (BuildingMeshComponent)
	{
		BuildingMeshComponent->SetOverlayMaterial(nullptr);
		if (OriginalBuildingMaterials.Num() > 0)
		{
			for (int32 MaterialIndex = 0; MaterialIndex < OriginalBuildingMaterials.Num(); ++MaterialIndex)
			{
				BuildingMeshComponent->SetMaterial(MaterialIndex, OriginalBuildingMaterials[MaterialIndex]);
			}
		}
		else
		{
			BuildingMeshComponent->EmptyOverrideMaterials();
		}

		if (bOriginalForceDisableNaniteCached)
		{
			BuildingMeshComponent->SetForceDisableNanite(bOriginalForceDisableNanite);
		}
	}

	RuntimeHologramMaterials.Reset();
	OriginalBuildingMaterials.Reset();
	bOriginalForceDisableNanite = false;
	bOriginalForceDisableNaniteCached = false;
}

void ABaseBuildingActor::ResolveHologramOverlayMaterial()
{
	if (!HologramOverlayMaterial)
	{
		HologramOverlayMaterial = LoadObject<UMaterialInterface>(
			nullptr,
			TEXT("/Game/GAME/BaseBuilding/Materials/M_BaseBuildingHologram.M_BaseBuildingHologram"));
	}
}

void ABaseBuildingActor::ResolveConstructionStatusWidgetClass()
{
	if (!ConstructionStatusWidgetClass)
	{
		ConstructionStatusWidgetClass = LoadClass<UBaseBuildingConstructionStatusWidget>(
			nullptr,
			TEXT("/Game/GAME/BaseBuilding/UI/WBP_BinaInsaDurumu.WBP_BinaInsaDurumu_C"));
	}

	if (!ConstructionStatusWidgetClass)
	{
		ConstructionStatusWidgetClass = UBaseBuildingConstructionStatusWidget::StaticClass();
	}

	if (ConstructionStatusWidgetComponent &&
		ConstructionStatusWidgetComponent->GetWidgetClass() != ConstructionStatusWidgetClass)
	{
		ConstructionStatusWidgetComponent->SetWidgetClass(ConstructionStatusWidgetClass);
	}
}

void ABaseBuildingActor::BindConstructionStatusWidget()
{
	if (!ConstructionStatusWidgetComponent)
	{
		return;
	}

	ResolveConstructionStatusWidgetClass();
	ConstructionStatusWidgetComponent->InitWidget();
	if (UBaseBuildingConstructionStatusWidget* StatusWidget =
		Cast<UBaseBuildingConstructionStatusWidget>(ConstructionStatusWidgetComponent->GetUserWidgetObject()))
	{
		StatusWidget->SetObservedBuilding(this);
	}
}

void ABaseBuildingActor::UpdateConstructionStatusWidgetLocation()
{
	if (!ConstructionStatusWidgetComponent)
	{
		return;
	}

	float HeightOffset = 220.0f;
	if (BuildingMeshComponent && BuildingMeshComponent->GetStaticMesh())
	{
		const FBoxSphereBounds MeshBounds = BuildingMeshComponent->GetStaticMesh()->GetBounds();
		HeightOffset = MeshBounds.Origin.Z + MeshBounds.BoxExtent.Z + 95.0f;
		HeightOffset = FMath::Clamp(HeightOffset, 160.0f, 650.0f);
	}

	ConstructionStatusWidgetComponent->SetRelativeLocation(FVector(0.0f, 0.0f, HeightOffset));
}

void ABaseBuildingActor::UpdateConstructionStatusWidgetVisibility()
{
	if (!ConstructionStatusWidgetComponent)
	{
		return;
	}

	const bool bShouldShow = IsConstructionStateActive();
	if (bShouldShow)
	{
		BindConstructionStatusWidget();
	}

	ConstructionStatusWidgetComponent->SetHiddenInGame(!bShouldShow);
	ConstructionStatusWidgetComponent->SetVisibility(bShouldShow, true);
	ConstructionStatusWidgetComponent->SetComponentTickEnabled(bShouldShow);
}

void ABaseBuildingActor::ConfigureStorageFromDefinition()
{
	if (!BaseStorageComponent)
	{
		return;
	}

	int32 ResolvedCapacity = 0;
	if (BuildingDefinition)
	{
		ResolvedCapacity = FMath::Max(0, BuildingDefinition->StorageCapacity);
		if (const UProductionStationDefinition* StationDefinition = BuildingDefinition->ProductionStation.Get())
		{
			ResolvedCapacity = FMath::Max(ResolvedCapacity, StationDefinition->StorageCapacity);
		}
	}

	BaseStorageComponent->ConfigureStorage(ResolvedCapacity);
}

void ABaseBuildingActor::CacheOriginalBuildingMaterials()
{
	if (!BuildingMeshComponent || OriginalBuildingMaterials.Num() > 0)
	{
		return;
	}

	bOriginalForceDisableNanite = BuildingMeshComponent->IsForceDisableNanite();
	bOriginalForceDisableNaniteCached = true;

	const int32 MaterialCount = BuildingMeshComponent->GetNumMaterials();
	OriginalBuildingMaterials.Reserve(MaterialCount);
	for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
	{
		OriginalBuildingMaterials.Add(BuildingMeshComponent->GetMaterial(MaterialIndex));
	}
}

void ABaseBuildingActor::RebuildConstructionMaterials(const FLinearColor& Color)
{
	if (!BuildingMeshComponent || !HologramOverlayMaterial)
	{
		return;
	}

	CacheOriginalBuildingMaterials();
	RuntimeHologramMaterials.Reset();

	const int32 MaterialCount = BuildingMeshComponent->GetNumMaterials();
	for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
	{
		UMaterialInstanceDynamic* RuntimeMaterial = UMaterialInstanceDynamic::Create(HologramOverlayMaterial, this);
		if (!RuntimeMaterial)
		{
			continue;
		}

		RuntimeHologramMaterials.Add(RuntimeMaterial);
		BuildingMeshComponent->SetMaterial(MaterialIndex, RuntimeMaterial);
	}

	ApplyConstructionColorToRuntimeMaterials(Color);
}

void ABaseBuildingActor::ApplyConstructionColorToRuntimeMaterials(const FLinearColor& Color)
{
	const float Opacity = FMath::Clamp(Color.A, 0.05f, 1.0f);
	for (UMaterialInstanceDynamic* RuntimeMaterial : RuntimeHologramMaterials)
	{
		if (!RuntimeMaterial)
		{
			continue;
		}

		RuntimeMaterial->SetVectorParameterValue(TEXT("HologramColor"), Color);
		RuntimeMaterial->SetScalarParameterValue(TEXT("Opacity"), Opacity);
	}
}

int32 ABaseBuildingActor::GetSuppliedConstructionAmount(const FName ResourceId) const
{
	const int32* SuppliedAmount = SuppliedConstructionResources.Find(ResourceId);
	return SuppliedAmount ? *SuppliedAmount : 0;
}

int32 ABaseBuildingActor::GetRequiredConstructionAmount(const FName ResourceId) const
{
	if (!BuildingDefinition || ResourceId.IsNone())
	{
		return 0;
	}

	for (const FBaseResourceAmount& RequiredResource : BuildingDefinition->BuildCost)
	{
		if (RequiredResource.GetResourceId() == ResourceId)
		{
			return FMath::Max(0, RequiredResource.Amount);
		}
	}

	return 0;
}

void ABaseBuildingActor::SetSuppliedConstructionAmount(const FName ResourceId, const int32 NewAmount)
{
	if (ResourceId.IsNone())
	{
		return;
	}

	const int32 RequiredAmount = GetRequiredConstructionAmount(ResourceId);
	SuppliedConstructionResources.FindOrAdd(ResourceId) = FMath::Clamp(NewAmount, 0, RequiredAmount);
}
