#include "MyGame/BaseBuilding/Actors/BaseBuildingPieceActor.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "MyGame/BaseBuilding/Data/BuildingPieceDefinition.h"
#include "MyGame/BaseBuilding/Runtime/BaseBuildingSubsystem.h"
#include "MyGame/BaseBuilding/UI/BaseBuildingConstructionStatusWidget.h"

ABaseBuildingPieceActor::ABaseBuildingPieceActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	SceneRootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRootComponent);

	PieceMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PieceMesh"));
	PieceMeshComponent->SetupAttachment(SceneRootComponent);
	PieceMeshComponent->SetCollisionProfileName(TEXT("BlockAll"));

	ConstructionStatusWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("ConstructionStatusWidget"));
	ConstructionStatusWidgetComponent->SetupAttachment(SceneRootComponent);
	ConstructionStatusWidgetComponent->SetWidgetSpace(EWidgetSpace::Screen);
	ConstructionStatusWidgetComponent->SetDrawSize(FVector2D(320.0f, 160.0f));
	ConstructionStatusWidgetComponent->SetPivot(FVector2D(0.5f, 1.0f));
	ConstructionStatusWidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ConstructionStatusWidgetComponent->SetGenerateOverlapEvents(false);
	ConstructionStatusWidgetComponent->SetHiddenInGame(true);
	ConstructionStatusWidgetComponent->SetVisibility(false);
}

void ABaseBuildingPieceActor::BeginPlay()
{
	Super::BeginPlay();

	CurrentHealth = GetMaxHealth();
	if (!HologramOverlayMaterial)
	{
		ResolveHologramOverlayMaterial();
	}

	ResolveConstructionStatusWidgetClass();
	UpdateConstructionStatusWidgetLocation();
	UpdateConstructionStatusWidgetVisibility();

	if (IsConstructionStateActive())
	{
		if (PieceState == EBaseBuildingState::UnderConstruction)
		{
			SetActorTickEnabled(true);
		}
		else
		{
			ApplyConstructionVisual(WaitingForResourcesColor);
		}
	}
}

void ABaseBuildingPieceActor::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (PieceState != EBaseBuildingState::UnderConstruction)
	{
		return;
	}

	const float BuildDuration = PieceDefinition ? FMath::Max(0.01f, PieceDefinition->BuildDurationSeconds) : 0.01f;
	ConstructionProgressSeconds += FMath::Max(0.0f, DeltaSeconds);
	if (ConstructionProgressSeconds >= BuildDuration)
	{
		CompleteConstruction();
	}
}

float ABaseBuildingPieceActor::TakeDamage(
	const float DamageAmount,
	FDamageEvent const& DamageEvent,
	AController* EventInstigator,
	AActor* DamageCauser)
{
	const float AppliedDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	const float EffectiveDamage = AppliedDamage > 0.0f ? AppliedDamage : DamageAmount;
	if (EffectiveDamage <= 0.0f || PieceState == EBaseBuildingState::Destroyed)
	{
		return AppliedDamage;
	}

	CurrentHealth = FMath::Clamp(CurrentHealth - EffectiveDamage, 0.0f, GetMaxHealth());
	if (CurrentHealth <= 0.0f)
	{
		SetPieceState(EBaseBuildingState::Destroyed);
		SetActorEnableCollision(false);
	}

	return AppliedDamage;
}

void ABaseBuildingPieceActor::InitializePiece(UBuildingPieceDefinition* InPieceDefinition)
{
	PieceDefinition = InPieceDefinition;
	CurrentHealth = GetMaxHealth();
	if (!PieceDefinition ||
		(PieceDefinition->Category != EBaseBuildingPieceCategory::Foundation &&
		PieceDefinition->Category != EBaseBuildingPieceCategory::Stairs))
	{
		ClearGridCell();
	}
	if (!PieceDefinition || PieceDefinition->Category != EBaseBuildingPieceCategory::Stairs)
	{
		ClearStairExitGridAnchor();
	}
	SetPieceState(EBaseBuildingState::Operational);

	if (PieceDefinition && PieceDefinition->PreviewMesh.IsValid())
	{
		PieceMeshComponent->SetStaticMesh(PieceDefinition->PreviewMesh.Get());
	}
	else if (PieceDefinition && PieceDefinition->PreviewMesh.ToSoftObjectPath().IsValid())
	{
		PieceMeshComponent->SetStaticMesh(PieceDefinition->PreviewMesh.LoadSynchronous());
	}

	UpdateConstructionStatusWidgetLocation();
	UpdateConstructionStatusWidgetVisibility();
}

void ABaseBuildingPieceActor::InitializeAsConstruction(UBuildingPieceDefinition* InPieceDefinition)
{
	PieceDefinition = InPieceDefinition;
	CurrentHealth = GetMaxHealth();
	if (!PieceDefinition ||
		(PieceDefinition->Category != EBaseBuildingPieceCategory::Foundation &&
		PieceDefinition->Category != EBaseBuildingPieceCategory::Stairs))
	{
		ClearGridCell();
	}
	if (!PieceDefinition || PieceDefinition->Category != EBaseBuildingPieceCategory::Stairs)
	{
		ClearStairExitGridAnchor();
	}
	ConstructionProgressSeconds = 0.0f;
	SuppliedConstructionResources.Reset();
	OriginalPieceMaterials.Reset();
	RuntimeHologramMaterials.Reset();
	bOriginalForceDisableNanite = false;
	bOriginalForceDisableNaniteCached = false;

	if (PieceDefinition && PieceDefinition->PreviewMesh.IsValid())
	{
		PieceMeshComponent->SetStaticMesh(PieceDefinition->PreviewMesh.Get());
	}
	else if (PieceDefinition && PieceDefinition->PreviewMesh.ToSoftObjectPath().IsValid())
	{
		PieceMeshComponent->SetStaticMesh(PieceDefinition->PreviewMesh.LoadSynchronous());
	}

	CacheOriginalPieceMaterials();
	UpdateConstructionStatusWidgetLocation();
	SetPieceState(EBaseBuildingState::WaitingForResources);
	ApplyConstructionVisual(WaitingForResourcesColor);
	UpdateConstructionStatusWidgetVisibility();

	if (AreConstructionResourcesComplete())
	{
		BeginConstructionTimer();
	}
}

int32 ABaseBuildingPieceActor::DepositConstructionResourcesFromSubsystem()
{
	if (!IsConstructionStateActive() || PieceState == EBaseBuildingState::UnderConstruction)
	{
		return 0;
	}

	UWorld* OwningWorld = GetWorld();
	UBaseBuildingSubsystem* BaseSubsystem = OwningWorld ? OwningWorld->GetSubsystem<UBaseBuildingSubsystem>() : nullptr;
	if (!BaseSubsystem || !PieceDefinition)
	{
		return 0;
	}

	int32 DepositedTotal = 0;
	for (const FBaseResourceAmount& RequiredResource : PieceDefinition->BuildCost)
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
			TEXT("YapiParcasiInsaKaynagiAktarildi actor=%s miktar=%d tamam=%d"),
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

bool ABaseBuildingPieceActor::AreConstructionResourcesComplete() const
{
	if (!PieceDefinition)
	{
		return false;
	}

	bool bHasValidCost = false;
	for (const FBaseResourceAmount& RequiredResource : PieceDefinition->BuildCost)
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

bool ABaseBuildingPieceActor::IsConstructionStateActive() const
{
	return PieceState == EBaseBuildingState::WaitingForResources ||
		PieceState == EBaseBuildingState::UnderConstruction;
}

bool ABaseBuildingPieceActor::IsWaitingForConstructionResources() const
{
	return PieceState == EBaseBuildingState::WaitingForResources;
}

float ABaseBuildingPieceActor::GetConstructionProgress01() const
{
	if (PieceState != EBaseBuildingState::UnderConstruction || !PieceDefinition)
	{
		return 0.0f;
	}

	return FMath::Clamp(
		ConstructionProgressSeconds / FMath::Max(0.01f, PieceDefinition->BuildDurationSeconds),
		0.0f,
		1.0f);
}

void ABaseBuildingPieceActor::GetConstructionResourceStatus(TArray<FBaseBuildingConstructionResourceStatus>& OutStatuses) const
{
	OutStatuses.Reset();
	if (!PieceDefinition)
	{
		return;
	}

	for (const FBaseResourceAmount& RequiredResource : PieceDefinition->BuildCost)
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

float ABaseBuildingPieceActor::GetMaxHealth() const
{
	return PieceDefinition ? FMath::Max(1.0f, PieceDefinition->MaxHealth) : 80.0f;
}

EBaseBuildingPieceCategory ABaseBuildingPieceActor::GetPieceCategory() const
{
	return PieceDefinition ? PieceDefinition->Category : EBaseBuildingPieceCategory::Foundation;
}

void ABaseBuildingPieceActor::SetGridCell(
	const FVector& InGridOriginLocation,
	const int32 InGridX,
	const int32 InGridY,
	const float InGridYawDegrees,
	const float InGridSize,
	const int32 InGridLevel,
	const float InGridLevelHeight)
{
	bHasGridCell = true;
	GridOriginLocation = InGridOriginLocation;
	GridX = InGridX;
	GridY = InGridY;
	GridYawDegrees = FRotator::ClampAxis(InGridYawDegrees);
	GridSize = FMath::Max(25.0f, InGridSize);
	GridLevel = FMath::Max(0, InGridLevel);
	GridLevelHeight = FMath::Max(50.0f, InGridLevelHeight);
}

void ABaseBuildingPieceActor::ClearGridCell()
{
	bHasGridCell = false;
	GridOriginLocation = FVector::ZeroVector;
	GridX = 0;
	GridY = 0;
	GridYawDegrees = 0.0f;
	GridSize = 400.0f;
	GridLevel = 0;
	GridLevelHeight = 240.0f;
}

void ABaseBuildingPieceActor::SetStairExitGridAnchor(
	const FVector& InGridOriginLocation,
	const int32 InGridX,
	const int32 InGridY,
	const int32 InGridLevel,
	const float InGridYawDegrees,
	const float InGridSize,
	const float InGridLevelHeight)
{
	bHasStairExitGridAnchor = true;
	StairExitGridOriginLocation = InGridOriginLocation;
	StairExitGridX = InGridX;
	StairExitGridY = InGridY;
	StairExitGridLevel = FMath::Max(0, InGridLevel);
	StairExitGridYawDegrees = FRotator::ClampAxis(InGridYawDegrees);
	StairExitGridSize = FMath::Max(25.0f, InGridSize);
	StairExitGridLevelHeight = FMath::Max(50.0f, InGridLevelHeight);
}

void ABaseBuildingPieceActor::ClearStairExitGridAnchor()
{
	bHasStairExitGridAnchor = false;
	StairExitGridOriginLocation = FVector::ZeroVector;
	StairExitGridX = 0;
	StairExitGridY = 0;
	StairExitGridLevel = 1;
	StairExitGridYawDegrees = 0.0f;
	StairExitGridSize = 400.0f;
	StairExitGridLevelHeight = 240.0f;
}

void ABaseBuildingPieceActor::SetPieceState(const EBaseBuildingState NewState)
{
	if (PieceState == NewState)
	{
		return;
	}

	PieceState = NewState;
	K2_OnPieceStateChanged(NewState);
	UpdateConstructionStatusWidgetVisibility();
}

void ABaseBuildingPieceActor::BeginConstructionTimer()
{
	if (PieceState == EBaseBuildingState::UnderConstruction)
	{
		return;
	}

	ConstructionProgressSeconds = 0.0f;
	SetPieceState(EBaseBuildingState::UnderConstruction);
	ApplyConstructionVisual(UnderConstructionColor);
	SetActorTickEnabled(true);
	K2_OnConstructionStarted();

	UE_LOG(
		LogBaseBuilding,
		Log,
		TEXT("YapiParcasiInsaBasladi actor=%s parca=%s sure=%.2f"),
		*GetNameSafe(this),
		PieceDefinition ? *PieceDefinition->GetPieceId().ToString() : TEXT("None"),
		PieceDefinition ? PieceDefinition->BuildDurationSeconds : 0.0f);
}

void ABaseBuildingPieceActor::CompleteConstruction()
{
	SetActorTickEnabled(false);
	ConstructionProgressSeconds = 0.0f;
	ClearConstructionVisual();
	SetPieceState(EBaseBuildingState::Operational);
	K2_OnConstructionCompleted();

	UE_LOG(
		LogBaseBuilding,
		Log,
		TEXT("YapiParcasiInsaTamamlandi actor=%s parca=%s"),
		*GetNameSafe(this),
		PieceDefinition ? *PieceDefinition->GetPieceId().ToString() : TEXT("None"));
}

void ABaseBuildingPieceActor::ApplyConstructionVisual(const FLinearColor& Color)
{
	if (!PieceMeshComponent)
	{
		return;
	}

	if (!HologramOverlayMaterial)
	{
		ResolveHologramOverlayMaterial();
	}

	if (HologramOverlayMaterial)
	{
		PieceMeshComponent->SetForceDisableNanite(true);
		const int32 MaterialCount = PieceMeshComponent->GetNumMaterials();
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

	PieceMeshComponent->SetOverlayMaterial(nullptr);
	PieceMeshComponent->SetVectorParameterValueOnMaterials(TEXT("HologramColor"), FVector(Color.R, Color.G, Color.B));
	PieceMeshComponent->SetVectorParameterValueOnMaterials(TEXT("BaseColor"), FVector(Color.R, Color.G, Color.B));
	PieceMeshComponent->SetScalarParameterValueOnMaterials(TEXT("Opacity"), FMath::Clamp(Color.A, 0.05f, 1.0f));
}

void ABaseBuildingPieceActor::ClearConstructionVisual()
{
	if (PieceMeshComponent)
	{
		PieceMeshComponent->SetOverlayMaterial(nullptr);
		if (OriginalPieceMaterials.Num() > 0)
		{
			for (int32 MaterialIndex = 0; MaterialIndex < OriginalPieceMaterials.Num(); ++MaterialIndex)
			{
				PieceMeshComponent->SetMaterial(MaterialIndex, OriginalPieceMaterials[MaterialIndex]);
			}
		}
		else
		{
			PieceMeshComponent->EmptyOverrideMaterials();
		}

		if (bOriginalForceDisableNaniteCached)
		{
			PieceMeshComponent->SetForceDisableNanite(bOriginalForceDisableNanite);
		}
	}

	RuntimeHologramMaterials.Reset();
	OriginalPieceMaterials.Reset();
	bOriginalForceDisableNanite = false;
	bOriginalForceDisableNaniteCached = false;
}

void ABaseBuildingPieceActor::ResolveHologramOverlayMaterial()
{
	if (!HologramOverlayMaterial)
	{
		HologramOverlayMaterial = LoadObject<UMaterialInterface>(
			nullptr,
			TEXT("/Game/GAME/BaseBuilding/Materials/M_BaseBuildingHologram.M_BaseBuildingHologram"));
	}
}

void ABaseBuildingPieceActor::ResolveConstructionStatusWidgetClass()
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

void ABaseBuildingPieceActor::BindConstructionStatusWidget()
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
		StatusWidget->SetObservedPiece(this);
	}
}

void ABaseBuildingPieceActor::UpdateConstructionStatusWidgetLocation()
{
	if (!ConstructionStatusWidgetComponent)
	{
		return;
	}

	float HeightOffset = 180.0f;
	if (PieceMeshComponent && PieceMeshComponent->GetStaticMesh())
	{
		const FBoxSphereBounds MeshBounds = PieceMeshComponent->GetStaticMesh()->GetBounds();
		const FVector EffectiveScale = PieceDefinition ? PieceDefinition->PieceScale.GetAbs() : FVector::OneVector;
		HeightOffset = (MeshBounds.Origin.Z + MeshBounds.BoxExtent.Z) * EffectiveScale.Z + 80.0f;
		HeightOffset = FMath::Clamp(HeightOffset, 120.0f, 520.0f);
	}

	ConstructionStatusWidgetComponent->SetRelativeLocation(FVector(0.0f, 0.0f, HeightOffset));
}

void ABaseBuildingPieceActor::UpdateConstructionStatusWidgetVisibility()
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

void ABaseBuildingPieceActor::CacheOriginalPieceMaterials()
{
	if (!PieceMeshComponent || OriginalPieceMaterials.Num() > 0)
	{
		return;
	}

	bOriginalForceDisableNanite = PieceMeshComponent->IsForceDisableNanite();
	bOriginalForceDisableNaniteCached = true;

	const int32 MaterialCount = PieceMeshComponent->GetNumMaterials();
	OriginalPieceMaterials.Reserve(MaterialCount);
	for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
	{
		OriginalPieceMaterials.Add(PieceMeshComponent->GetMaterial(MaterialIndex));
	}
}

void ABaseBuildingPieceActor::RebuildConstructionMaterials(const FLinearColor& Color)
{
	if (!PieceMeshComponent || !HologramOverlayMaterial)
	{
		return;
	}

	CacheOriginalPieceMaterials();
	RuntimeHologramMaterials.Reset();

	const int32 MaterialCount = PieceMeshComponent->GetNumMaterials();
	for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
	{
		UMaterialInstanceDynamic* RuntimeMaterial = UMaterialInstanceDynamic::Create(HologramOverlayMaterial, this);
		if (!RuntimeMaterial)
		{
			continue;
		}

		RuntimeHologramMaterials.Add(RuntimeMaterial);
		PieceMeshComponent->SetMaterial(MaterialIndex, RuntimeMaterial);
	}

	ApplyConstructionColorToRuntimeMaterials(Color);
}

void ABaseBuildingPieceActor::ApplyConstructionColorToRuntimeMaterials(const FLinearColor& Color)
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

int32 ABaseBuildingPieceActor::GetSuppliedConstructionAmount(const FName ResourceId) const
{
	const int32* SuppliedAmount = SuppliedConstructionResources.Find(ResourceId);
	return SuppliedAmount ? *SuppliedAmount : 0;
}

int32 ABaseBuildingPieceActor::GetRequiredConstructionAmount(const FName ResourceId) const
{
	if (!PieceDefinition || ResourceId.IsNone())
	{
		return 0;
	}

	for (const FBaseResourceAmount& RequiredResource : PieceDefinition->BuildCost)
	{
		if (RequiredResource.GetResourceId() == ResourceId)
		{
			return FMath::Max(0, RequiredResource.Amount);
		}
	}

	return 0;
}

void ABaseBuildingPieceActor::SetSuppliedConstructionAmount(const FName ResourceId, const int32 NewAmount)
{
	if (ResourceId.IsNone())
	{
		return;
	}

	const int32 RequiredAmount = GetRequiredConstructionAmount(ResourceId);
	SuppliedConstructionResources.FindOrAdd(ResourceId) = FMath::Clamp(NewAmount, 0, RequiredAmount);
}
