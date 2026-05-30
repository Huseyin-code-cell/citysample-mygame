#include "MyGame/Npc/MassGASPNPCCharacter.h"

#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/AnimInstance.h"
#include "Animation/GASPAnimInstance.h"
#include "Animation/PoseSnapshot.h"
#include "ChooserFunctionLibrary.h"
#include "Components/AudioComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Crowd/CrowdBlueprintLibrary.h"
#include "Crowd/CrowdCharacterDataAsset.h"
#include "Crowd/CrowdCharacterEnums.h"
#include "Crowd/CrowdVisualizationFragment.h"
#include "Engine/DamageEvents.h"
#include "Engine/CollisionProfile.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "GroomComponent.h"
#include "MassActorSpawnerSubsystem.h"
#include "MassActorSubsystem.h"
#include "MassAgentComponent.h"
#include "MassCommonFragments.h"
#include "MassCrowdSpawnerSubsystem.h"
#include "MassEntityManager.h"
#include "MassEntitySubsystem.h"
#include "MassEntityView.h"
#include "MassMovementFragments.h"
#include "MassNavigationFragments.h"
#include "MassSignalSubsystem.h"
#include "MassSpawnerSubsystem.h"
#include "MassStateTreeFragments.h"
#include "MassStateTreeTypes.h"
#include "MassZoneGraphNavigationFragments.h"
#include "MassZoneGraphNavigationUtils.h"
#include "MyGame/Actor/MoneyDropActor.h"
#include "MyGame/Crime/CrimeSettings.h"
#include "MyGame/Crime/CrimeSubsystem.h"
#include "MyGame/Crowd/CrowdReactionTrait.h"
#include "MyGame/Npc/NPCBehaviorProfileDataAsset.h"
#include "MyGame/Npc/NPCOutfitComponent.h"
#include "MyGame/Npc/NPCOutfitSetDataAsset.h"
#include "MyGame/Npc/NPCModularAppearanceDataAsset.h"
#include "MyGame/Npc/NPCVisualProfileDataAsset.h"
#include "MyGame/Npc/NPCVisualSpawnSetDataAsset.h"
#include "MyGame/Npc/Combat/CombatNPCCharacter.h"
#include "MyGame/Npc/MassGASPCrowdHeadAnimInstance.h"
#include "MyGame/Npc/MassGASPCrowdRetargetAnimInstance.h"
#include "MyGame/Npc/Mass/NPCMassBehaviorTypes.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraTypes.h"
#include "NiagaraUserRedirectionParameterStore.h"
#include "NiagaraSystem.h"
#include "Physics/PhysicsInterfaceCore.h"
#include "PhysicsEngine/BodyInstance.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#include "ReferenceSkeleton.h"
#include "Retargeter/IKRetargeter.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "Utils/GASPLinkedAnimInstanceSet.h"
#include "Vehicles/CitySampleVehicleBase.h"
#include "ZoneGraphSubsystem.h"

namespace
{
constexpr uint32 CrowdZoneGraphTagMaskValue = 1u << 3;
constexpr float CombatReturnDefaultMassLaneSearchRadius = 6000.0f;

namespace MassGASPNPCPaths
{
	static constexpr TCHAR DefaultOverlayTable[] = TEXT("/GASP/GASP/Blueprints/Instances/CHT_OverlayData.CHT_OverlayData");
	static constexpr TCHAR DefaultPoseTable[] = TEXT("/GASP/GASP/Blueprints/Instances/CHT_PoseData.CHT_PoseData");
	static constexpr TCHAR DefaultMainAnimClass[] = TEXT("/Game/GAME/Anims/ABP_GASP_Character_Custom.ABP_GASP_Character_Custom_C");
	static constexpr TCHAR LegacyMainAnimClass[] = TEXT("/GASP/GASP/Blueprints/ABP_GASP_Character.ABP_GASP_Character_C");
	static constexpr TCHAR DefaultPostProcessAnimClass[] =
		TEXT("/GASP/GASP/Characters/UEFN_Mannequin/Rigs/ABP_UEFN_Mannequin_PostProcess.ABP_UEFN_Mannequin_PostProcess_C");
	static constexpr TCHAR DefaultPhysicsAsset[] =
		TEXT("/GASP/GASP/Characters/UEFN_Mannequin/Rigs/PA_UEFN_Mannequin.PA_UEFN_Mannequin");
	static constexpr TCHAR DefaultUEFNSkeletalMesh[] =
		TEXT("/GASP/GASP/Characters/UEFN_Mannequin/Meshes/SKM_UEFN_Mannequin.SKM_UEFN_Mannequin");
	static constexpr TCHAR DefaultCrowdCharacterData[] =
		TEXT("/Game/Crowd/Character/Shared/Data/CrowdCharacterDataAsset1.CrowdCharacterDataAsset1");
	static constexpr TCHAR DefaultCrowdWardrobeRetargeter[] =
		TEXT("/GASPALS/MetaHumans/Common/Common/Rigs/RTG_UEFN_to_Metahuman_nrw.RTG_UEFN_to_Metahuman_nrw");
	static constexpr TCHAR DefaultNPCSurfaceDissolveVFX[] =
		TEXT("/Game/GAME/NPC/VFX/NS_NPC_CharacterDissolve.NS_NPC_CharacterDissolve");
	static constexpr TCHAR DefaultInjuredBloodVFX[] =
		TEXT("/Game/RealisticBlood/Dynamic/NS_Dripping_Dynamic.NS_Dripping_Dynamic");
	static constexpr TCHAR DefaultHeadshotBleedVFX[] =
		TEXT("/Game/RealisticBlood/Amputated/Niagara/NS_AmputatedHead.NS_AmputatedHead");
	static constexpr TCHAR DefaultHeadshotGroundVFX[] =
		TEXT("/Game/RealisticBlood/BrainBurst/Niagara/NS_SphericalDecalSplatter_Extreme.NS_SphericalDecalSplatter_Extreme");
	static constexpr TCHAR DefaultHeadshotSound[] =
		TEXT("/Game/MuzzleFlash/Demo/FPWeapon/Cue/SC_NPC_HeadShotSound.SC_NPC_HeadShotSound");
	static constexpr TCHAR DefaultGetUpBackMontage[] =
		TEXT("/GASPALS/Characters/UEFN_Mannequin/Animations/GetUp/M_Neutral_GetUp_Back_Montage_Default.M_Neutral_GetUp_Back_Montage_Default");
	static constexpr TCHAR DefaultGetUpFrontMontage[] =
		TEXT("/GASPALS/Characters/UEFN_Mannequin/Animations/GetUp/M_Neutral_GetUp_Front_Montage_Default.M_Neutral_GetUp_Front_Montage_Default");
	static constexpr TCHAR OverlayDefaultAnimClass[] =
		TEXT("/GASP/GASP/Blueprints/Instances/ABP_Overlay_Default.ABP_Overlay_Default_C");
	static constexpr TCHAR OverlayInjuredAnimClass[] =
		TEXT("/GASP/GASP/Blueprints/Instances/Stances/ABP_Overlay_Injured.ABP_Overlay_Injured_C");
	static constexpr TCHAR OverlayHandsTiedAnimClass[] =
		TEXT("/GASP/GASP/Blueprints/Instances/Stances/ABP_Overlay_HandsTied.ABP_Overlay_HandsTied_C");
	static constexpr TCHAR OverlayRifleAnimClass[] =
		TEXT("/GASP/GASP/Blueprints/Instances/Rifle/ABP_Overlay_Rifle.ABP_Overlay_Rifle_C");
	static constexpr TCHAR OverlayPistol1HAnimClass[] =
		TEXT("/GASP/GASP/Blueprints/Instances/Pistol1H/ABP_Overlay_Pistol1H.ABP_Overlay_Pistol1H_C");
	static constexpr TCHAR OverlayPistol2HAnimClass[] =
		TEXT("/GASP/GASP/Blueprints/Instances/Pistol2H/ABP_Overlay_Pistol2H.ABP_Overlay_Pistol2H_C");
	static constexpr TCHAR OverlayBowAnimClass[] =
		TEXT("/GASP/GASP/Blueprints/Instances/Bow/ABP_Overlay_Bow.ABP_Overlay_Bow_C");
	static constexpr TCHAR OverlayTorchAnimClass[] =
		TEXT("/GASP/GASP/Blueprints/Instances/Torch/ABP_Overlay_Torch.ABP_Overlay_Torch_C");
	static constexpr TCHAR OverlayBinocularAnimClass[] =
		TEXT("/GASP/GASP/Blueprints/Instances/Binoculars/ABP_Overlay_Binocular.ABP_Overlay_Binocular_C");
	static constexpr TCHAR OverlayBoxAnimClass[] =
		TEXT("/GASP/GASP/Blueprints/Instances/Box/ABP_Overlay_Box.ABP_Overlay_Box_C");
	static constexpr TCHAR OverlayBarrelAnimClass[] =
		TEXT("/GASP/GASP/Blueprints/Instances/Barrel/ABP_Overlay_Barrel.ABP_Overlay_Barrel_C");
	static constexpr TCHAR PoseDefaultAnimClass[] =
		TEXT("/GASP/GASP/Blueprints/Instances/Poses/ABP_Pose_Default.ABP_Pose_Default_C");
	static constexpr TCHAR PoseNormalAnimClass[] =
		TEXT("/GASP/GASP/Blueprints/Instances/Poses/ABP_Pose_Normal.ABP_Pose_Normal_C");
	static constexpr TCHAR PoseMasculineAnimClass[] =
		TEXT("/GASP/GASP/Blueprints/Instances/Poses/ABP_Pose_Masculine.ABP_Pose_Masculine_C");
	static constexpr TCHAR PoseFeminineAnimClass[] =
		TEXT("/GASP/GASP/Blueprints/Instances/Poses/ABP_Pose_Femine.ABP_Pose_Femine_C");
}

static const FName NAME_Pelvis(TEXT("pelvis"));
static const FName NAME_Hips(TEXT("hips"));
static const FName NAME_Root(TEXT("root"));
static const FName NAME_Head(TEXT("head"));
static const FName NAME_Spine03(TEXT("spine_03"));
static const FName NAME_RagdollProfile(TEXT("Ragdoll"));
static const FName NAME_CharacterMeshProfile(TEXT("CharacterMesh"));
static const FName NAME_NiagaraBoundingBoxCenter(TEXT("BoundingBoxCenter"));
static const FName NAME_NiagaraBoundingBoxExtents(TEXT("BoundingBoxExtents"));
static const FName NAME_NiagaraImpactLocation(TEXT("ImpactLocation"));
static const FName NAME_NiagaraReferenceImpactPosition(TEXT("ReferenceImpactPosition"));
static const FName NAME_NiagaraImpactNormal(TEXT("ImpactNormal"));
static const FName NAME_NiagaraVelocity(TEXT("Velocity"));
static const FName NAME_NiagaraHideMesh(TEXT("HideMesh"));
static const FName NAME_NiagaraNPCDissolveMesh(TEXT("NPCDissolveMesh"));
static const FName NAME_NiagaraTargetMesh(TEXT("TargetMesh"));
static const FName NAME_NiagaraTargetCustomStencilId(TEXT("Target Custom Stencil ID"));
static const FName NAME_NiagaraTimeToMeshHide(TEXT("BP_TimeToMeshHide"));
static const FName NAME_NiagaraKillTimeLength(TEXT("KillTimeLength"));
static const FName NAME_ModularAppearanceHidden(TEXT("NPC.ModularAppearance.Hidden"));
static constexpr float DefaultSurfaceDissolveMeshHideDelaySeconds = 0.6f;
static const FString NiagaraNPCDissolveMeshParameter(TEXT("User.NPCDissolveMesh"));
static const FString NiagaraTargetMeshParameter(TEXT("User.TargetMesh"));

bool IsPlayerControlledThreatSource(const UObject* WorldContextObject, const AActor* SourceActor)
{
	if (!IsValid(SourceActor))
	{
		return false;
	}

	if (const APawn* SourcePawn = Cast<APawn>(SourceActor))
	{
		if (SourcePawn->IsPlayerControlled())
		{
			return true;
		}
	}

	if (const APawn* InstigatorPawn = SourceActor->GetInstigator())
	{
		if (InstigatorPawn->IsPlayerControlled())
		{
			return true;
		}
	}

	if (const APawn* OwnerPawn = Cast<APawn>(SourceActor->GetOwner()))
	{
		if (OwnerPawn->IsPlayerControlled())
		{
			return true;
		}
	}

	const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(WorldContextObject, 0);
	return IsValid(PlayerPawn) &&
		(SourceActor == PlayerPawn ||
		 SourceActor->GetInstigator() == PlayerPawn ||
		 SourceActor->GetOwner() == PlayerPawn);
}

bool IsPlayerControlledVehicleCrimeOwner(const AActor* SourceActor)
{
	const ACitySampleVehicleBase* SourceVehicle = Cast<ACitySampleVehicleBase>(SourceActor);
	return SourceVehicle && SourceVehicle->IsPossessedByPlayer();
}

void SetModularAppearanceSlotVisible(UPrimitiveComponent* Component, const bool bVisible)
{
	if (!Component)
	{
		return;
	}

	if (bVisible)
	{
		Component->ComponentTags.Remove(NAME_ModularAppearanceHidden);
		return;
	}

	if (!Component->ComponentTags.Contains(NAME_ModularAppearanceHidden))
	{
		Component->ComponentTags.Add(NAME_ModularAppearanceHidden);
	}
}

bool ShouldShowModularAppearanceSlot(const UPrimitiveComponent* Component)
{
	return Component && !Component->ComponentTags.Contains(NAME_ModularAppearanceHidden);
}

void ApplyOneShotSoundAttenuation(UAudioComponent* AudioComponent, const float InnerRadius, const float OuterRadius)
{
	if (!AudioComponent)
	{
		return;
	}

	FSoundAttenuationSettings AttenuationSettings = AudioComponent->AttenuationOverrides;
	AttenuationSettings.bAttenuate = true;
	AttenuationSettings.bSpatialize = true;
	AttenuationSettings.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound;
	AttenuationSettings.AttenuationShape = EAttenuationShape::Sphere;
	AttenuationSettings.AttenuationShapeExtents = FVector(FMath::Max(0.0f, InnerRadius), 0.0f, 0.0f);
	AttenuationSettings.FalloffDistance = FMath::Max(0.0f, OuterRadius - InnerRadius);

	AudioComponent->SetOverrideAttenuation(true);
	AudioComponent->bAllowSpatialization = true;
	AudioComponent->AdjustAttenuation(AttenuationSettings);
}

bool NameLooksLikeHeadRegion(const FName Name)
{
	if (Name.IsNone())
	{
		return false;
	}

	const FString LowerName = Name.ToString().ToLower();
	return LowerName.Contains(TEXT("head")) ||
		LowerName.Contains(TEXT("neck")) ||
		LowerName.Contains(TEXT("face")) ||
		LowerName.Contains(TEXT("jaw")) ||
		LowerName.Contains(TEXT("eye")) ||
		LowerName.Contains(TEXT("brow")) ||
		LowerName.Contains(TEXT("nose")) ||
		LowerName.Contains(TEXT("mouth")) ||
		LowerName.Contains(TEXT("lip")) ||
		LowerName.Contains(TEXT("ear")) ||
		LowerName.Contains(TEXT("cheek"));
}

bool NameLooksLikeFatalHeadshotRegion(const FName Name)
{
	if (Name.IsNone())
	{
		return false;
	}

	const FString LowerName = Name.ToString().ToLower();
	return LowerName.Contains(TEXT("head")) ||
		LowerName.Contains(TEXT("face")) ||
		LowerName.Contains(TEXT("jaw")) ||
		LowerName.Contains(TEXT("eye")) ||
		LowerName.Contains(TEXT("brow")) ||
		LowerName.Contains(TEXT("nose")) ||
		LowerName.Contains(TEXT("mouth")) ||
		LowerName.Contains(TEXT("lip")) ||
		LowerName.Contains(TEXT("ear")) ||
		LowerName.Contains(TEXT("cheek"));
}

bool TryReadPhysicsBodyState(
	USkeletalMeshComponent* MeshComponent,
	const FName BoneName,
	FVector& OutLocation,
	FVector& OutVelocity)
{
	FBodyInstance* BodyInstance = MeshComponent ? MeshComponent->GetBodyInstance(BoneName) : nullptr;
	if (!BodyInstance)
	{
		return false;
	}

	bool bSuccess = false;
	FPhysicsCommand::ExecuteRead(
		BodyInstance->ActorHandle,
		[&OutLocation, &OutVelocity, &bSuccess](const FPhysicsActorHandle& ActorHandle)
		{
			if (!FPhysicsInterface::IsRigidBody(ActorHandle))
			{
				return;
			}

			OutLocation = FPhysicsInterface::GetTransform_AssumesLocked(ActorHandle, true).GetLocation();
			OutVelocity = FPhysicsInterface::GetLinearVelocity_AssumesLocked(ActorHandle);
			bSuccess = true;
		});

	return bSuccess;
}

FName ResolveDeathRagdollBodyName(const USkeletalMeshComponent* MeshComponent)
{
	const UPhysicsAsset* PhysicsAsset = MeshComponent ? MeshComponent->GetPhysicsAsset() : nullptr;
	if (!PhysicsAsset)
	{
		return NAME_None;
	}

	const FName PreferredBodies[] = {NAME_Pelvis, NAME_Hips, NAME_Root, NAME_Spine03};
	for (const FName CandidateBodyName : PreferredBodies)
	{
		if (PhysicsAsset->FindBodyIndex(CandidateBodyName) != INDEX_NONE)
		{
			return CandidateBodyName;
		}
	}

	for (const TObjectPtr<USkeletalBodySetup>& BodySetup : PhysicsAsset->SkeletalBodySetups)
	{
		if (BodySetup && !BodySetup->BoneName.IsNone())
		{
			return BodySetup->BoneName;
		}
	}

	return NAME_None;
}

bool EnsureDeathRagdollPhysicsState(USkeletalMeshComponent* MeshComponent)
{
	if (!MeshComponent)
	{
		return false;
	}

	MeshComponent->SetEnableGravity(true);
	MeshComponent->SetCollisionProfileName(NAME_RagdollProfile);
	MeshComponent->BodyInstance.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics, false);
	MeshComponent->SetCollisionObjectType(ECC_PhysicsBody);
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	MeshComponent->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	MeshComponent->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	MeshComponent->RecreatePhysicsState();

	return MeshComponent->GetCollisionEnabled() == ECollisionEnabled::QueryAndPhysics;
}

bool HasNiagaraUserParameterNamed(const UNiagaraSystem* NiagaraSystem, const FName ParameterName)
{
	if (!NiagaraSystem)
	{
		return false;
	}

	TArray<FNiagaraVariable> UserParameters;
	NiagaraSystem->GetExposedParameters().GetUserParameters(UserParameters);

	const FString ShortName = ParameterName.ToString();
	const FString NamespacedName = FString::Printf(TEXT("User.%s"), *ShortName);
	for (const FNiagaraVariable& Variable : UserParameters)
	{
		const FString VariableName = Variable.GetName().ToString();
		if (VariableName == ShortName || VariableName == NamespacedName)
		{
			return true;
		}
	}

	return false;
}

bool TryGetNiagaraUserFloatDefault(const UNiagaraSystem* NiagaraSystem, const FName ParameterName, float& OutValue)
{
	if (!NiagaraSystem)
	{
		return false;
	}

	const FNiagaraUserRedirectionParameterStore& ExposedParameters = NiagaraSystem->GetExposedParameters();

	FNiagaraVariable Variable(FNiagaraTypeDefinition::GetFloatDef(), ParameterName);
	if (const TOptional<float> Value = ExposedParameters.GetParameterOptionalValue<float>(Variable))
	{
		OutValue = Value.GetValue();
		return true;
	}

	FNiagaraVariable UserVariable(FNiagaraTypeDefinition::GetFloatDef(), ParameterName);
	FNiagaraUserRedirectionParameterStore::MakeUserVariable(UserVariable);
	if (const TOptional<float> Value = ExposedParameters.GetParameterOptionalValue<float>(UserVariable))
	{
		OutValue = Value.GetValue();
		return true;
	}

	return false;
}

bool IsDissolveNiagaraSystem(const UNiagaraSystem* NiagaraSystem)
{
	return NiagaraSystem &&
		HasNiagaraUserParameterNamed(NiagaraSystem, NAME_NiagaraBoundingBoxCenter) &&
		HasNiagaraUserParameterNamed(NiagaraSystem, NAME_NiagaraBoundingBoxExtents) &&
		HasNiagaraUserParameterNamed(NiagaraSystem, NAME_NiagaraTargetCustomStencilId);
}

TSubclassOf<UAnimInstance> LoadLinkedAnimLayerClass(const TCHAR* ClassPath)
{
	return LoadClass<UAnimInstance>(nullptr, ClassPath);
}

void AddReactionAnimationIfAvailable(TArray<TObjectPtr<UAnimSequenceBase>>& TargetArray, const TCHAR* AssetPath)
{
	if (UAnimSequenceBase* AnimationAsset = LoadObject<UAnimSequenceBase>(nullptr, AssetPath))
	{
		TargetArray.Add(AnimationAsset);
	}
}

bool TagNameContains(const FGameplayTag& Tag, const TCHAR* Token)
{
	return Tag.IsValid() && Tag.ToString().Contains(Token, ESearchCase::IgnoreCase);
}

TSubclassOf<UAnimInstance> ResolveOverlayLinkedAnimLayerClass(const FGameplayTag& OverlayTag)
{
	if (OverlayTag == OverlayModeTags::Injured || TagNameContains(OverlayTag, TEXT("Injured")))
	{
		return LoadLinkedAnimLayerClass(MassGASPNPCPaths::OverlayInjuredAnimClass);
	}

	if (OverlayTag == OverlayModeTags::HandsTied || TagNameContains(OverlayTag, TEXT("HandsTied")))
	{
		return LoadLinkedAnimLayerClass(MassGASPNPCPaths::OverlayHandsTiedAnimClass);
	}

	if (OverlayTag == OverlayModeTags::Rifle || TagNameContains(OverlayTag, TEXT("Rifle")))
	{
		return LoadLinkedAnimLayerClass(MassGASPNPCPaths::OverlayRifleAnimClass);
	}

	if (OverlayTag == OverlayModeTags::PistolOneHanded || TagNameContains(OverlayTag, TEXT("Pistol")))
	{
		if (OverlayTag == OverlayModeTags::PistolTwoHanded || TagNameContains(OverlayTag, TEXT("2H")) ||
			TagNameContains(OverlayTag, TEXT("TwoHand")))
		{
			return LoadLinkedAnimLayerClass(MassGASPNPCPaths::OverlayPistol2HAnimClass);
		}

		return LoadLinkedAnimLayerClass(MassGASPNPCPaths::OverlayPistol1HAnimClass);
	}

	if (TagNameContains(OverlayTag, TEXT("Bow")))
	{
		return LoadLinkedAnimLayerClass(MassGASPNPCPaths::OverlayBowAnimClass);
	}

	if (TagNameContains(OverlayTag, TEXT("Torch")))
	{
		return LoadLinkedAnimLayerClass(MassGASPNPCPaths::OverlayTorchAnimClass);
	}

	if (TagNameContains(OverlayTag, TEXT("Binocular")))
	{
		return LoadLinkedAnimLayerClass(MassGASPNPCPaths::OverlayBinocularAnimClass);
	}

	if (TagNameContains(OverlayTag, TEXT("Box")))
	{
		return LoadLinkedAnimLayerClass(MassGASPNPCPaths::OverlayBoxAnimClass);
	}

	if (TagNameContains(OverlayTag, TEXT("Barrel")))
	{
		return LoadLinkedAnimLayerClass(MassGASPNPCPaths::OverlayBarrelAnimClass);
	}

	return LoadLinkedAnimLayerClass(MassGASPNPCPaths::OverlayDefaultAnimClass);
}

TSubclassOf<UAnimInstance> ResolvePoseLinkedAnimLayerClass(const FGameplayTag& PoseTag)
{
	if (PoseTag == PoseModeTags::Masculine || TagNameContains(PoseTag, TEXT("Masculine")))
	{
		return LoadLinkedAnimLayerClass(MassGASPNPCPaths::PoseMasculineAnimClass);
	}

	if (PoseTag == PoseModeTags::Feminine || TagNameContains(PoseTag, TEXT("Feminine")) || TagNameContains(PoseTag, TEXT("Femine")))
	{
		return LoadLinkedAnimLayerClass(MassGASPNPCPaths::PoseFeminineAnimClass);
	}

	if (TagNameContains(PoseTag, TEXT("Normal")))
	{
		return LoadLinkedAnimLayerClass(MassGASPNPCPaths::PoseNormalAnimClass);
	}

	return LoadLinkedAnimLayerClass(MassGASPNPCPaths::PoseDefaultAnimClass);
}

AActor* ResolveDamageSourceActor(AController* EventInstigator, AActor* DamageCauser)
{
	if (IsValid(DamageCauser))
	{
		return DamageCauser;
	}

	return IsValid(EventInstigator) ? EventInstigator->GetPawn() : nullptr;
}

FVector ResolveThreatLocationFromDamageEvent(
	const AMassGASPNPCCharacter& NPC,
	const FDamageEvent& DamageEvent,
	const AActor* DamageSourceActor)
{
	if (DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		const FPointDamageEvent* PointDamage = static_cast<const FPointDamageEvent*>(&DamageEvent);
		if (PointDamage && !PointDamage->HitInfo.ImpactPoint.IsNearlyZero())
		{
			return PointDamage->HitInfo.ImpactPoint;
		}
	}
	else if (DamageEvent.IsOfType(FRadialDamageEvent::ClassID))
	{
		const FRadialDamageEvent* RadialDamage = static_cast<const FRadialDamageEvent*>(&DamageEvent);
		if (RadialDamage)
		{
			return RadialDamage->Origin;
		}
	}

	return IsValid(DamageSourceActor) ? DamageSourceActor->GetActorLocation() : NPC.GetActorLocation();
}

bool SignalStateTreeDecisionTick(
	AMassGASPNPCCharacter& NPC,
	FMassEntityManager& EntityManager,
	const FMassEntityHandle Entity,
	const TCHAR* Reason)
{
	UWorld* World = NPC.GetWorld();
	if (!World)
	{
		return false;
	}

	if (EntityManager.GetFragmentDataPtr<FMassStateTreeInstanceFragment>(Entity) == nullptr)
	{
		return false;
	}

	UMassSignalSubsystem* SignalSubsystem = World->GetSubsystem<UMassSignalSubsystem>();
	if (!SignalSubsystem)
	{
		return false;
	}

	SignalSubsystem->SignalEntity(UE::Mass::Signals::NewStateTreeTaskRequired, Entity);
	
	return true;
}

ENPCMassDecisionReason GetDecisionReasonFromStimulus(const ENPCThreatStimulusType StimulusType)
{
	switch (StimulusType)
	{
	case ENPCThreatStimulusType::WeaponDrawn:
		return ENPCMassDecisionReason::WeaponDrawn;

	case ENPCThreatStimulusType::Gunshot:
		return ENPCMassDecisionReason::Gunshot;

	case ENPCThreatStimulusType::DamageTaken:
		return ENPCMassDecisionReason::DamageTaken;

	case ENPCThreatStimulusType::DirectThreat:
		return ENPCMassDecisionReason::PoliceCommand;

	default:
		return ENPCMassDecisionReason::None;
	}
}

float GetFearImpulseForStimulus(
	const FNPCMassBehaviorParameters& BehaviorParameters,
	const ENPCThreatStimulusType StimulusType,
	const float StimulusStrength)
{
	const float SafeStrength = FMath::Max(0.0f, StimulusStrength);

	switch (StimulusType)
	{
	case ENPCThreatStimulusType::WeaponDrawn:
		return BehaviorParameters.WeaponDrawnFearImpulse * SafeStrength;

	case ENPCThreatStimulusType::Gunshot:
		return BehaviorParameters.GunshotFearImpulse * SafeStrength;

	case ENPCThreatStimulusType::DamageTaken:
		return BehaviorParameters.DamageTakenFearImpulse * SafeStrength;

	case ENPCThreatStimulusType::DirectThreat:
		return BehaviorParameters.DamageTakenFearImpulse * SafeStrength;

	default:
		return SafeStrength;
	}
}

void ResetCrowdReactionRequestState(FCrowdReactionFragment& Reaction)
{
	Reaction.bShouldAlert = false;
	Reaction.bShouldFlee = false;
	Reaction.bShouldSurrender = false;
	Reaction.ReactionState = ECrowdReactionState::Idle;
	Reaction.DesiredReaction = ECrowdResolvedReaction::None;
	Reaction.AlertEndTime = 0.0f;
	Reaction.FleeEndTime = 0.0f;
	Reaction.SurrenderEndTime = 0.0f;
	Reaction.ThreatLocation = FVector::ZeroVector;
	Reaction.FleeTargetLocation = FVector::ZeroVector;
	Reaction.bHasFleeTarget = false;
	Reaction.bRuntimeFleeRequested = false;
	Reaction.RuntimeFleeEndTime = 0.0f;
	Reaction.RuntimeFleeLastRequestTime = -1000.0f;
	Reaction.RuntimeFleeLastProgressTime = -1000.0f;
	Reaction.RuntimeFleeThreatLocation = FVector::ZeroVector;
	Reaction.RuntimeFleeTargetLocation = FVector::ZeroVector;
	Reaction.RuntimeFleeLastProgressLocation = FVector::ZeroVector;
	Reaction.bHasRuntimeFleeTarget = false;
}
}

AMassGASPNPCCharacter::AMassGASPNPCCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;

	AIControllerClass = nullptr;
	AutoPossessAI = EAutoPossessAI::Disabled;
	bUseControllerRotationYaw = false;

	if (UCapsuleComponent* CapsuleComp = GetCapsuleComponent())
	{
		CapsuleComp->SetCapsuleHalfHeight(88.0f);
		CapsuleComp->SetCapsuleRadius(34.0f);
	}

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->bOrientRotationToMovement = true;
		MoveComp->bUseControllerDesiredRotation = false;
		MoveComp->MaxWalkSpeed = HealthyMaxWalkSpeed;
		MoveComp->MaxAcceleration = HealthyMaxAcceleration;
		MoveComp->bEnablePhysicsInteraction = false;
		MoveComp->InitialPushForceFactor = 0.0f;
		MoveComp->PushForceFactor = 0.0f;
		MoveComp->TouchForceFactor = 0.0f;
		MoveComp->MinTouchForce = 0.0f;
		MoveComp->MaxTouchForce = 0.0f;
		MoveComp->RepulsionForce = 0.0f;
	}

	MassAgentComponent = CreateDefaultSubobject<UMassAgentComponent>(TEXT("MassAgent"));

	HeldObjectMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("HeldObjectMesh"));
	HeldObjectMesh->SetupAttachment(GetMesh());
	HeldObjectMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HeldObjectMesh->SetHiddenInGame(true, true);
	HeldObjectMesh->SetVisibility(false, true);

	CrowdBaseMeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("CrowdWardrobe_Base"));
	CrowdBaseMeshComponent->SetupAttachment(GetMesh());
	CrowdBaseMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CrowdBaseMeshComponent->SetHiddenInGame(true, true);
	CrowdBaseMeshComponent->SetVisibility(false, true);
	CrowdBaseMeshComponent->bUseAttachParentBound = true;

	const uint8 NumberOfAdditionalCrowdMeshes = static_cast<uint8>(ECrowdMeshSlots::MAX) - 1;
	CrowdWardrobeMeshes.SetNum(NumberOfAdditionalCrowdMeshes);

	UEnum* CrowdMeshSlotsEnum = StaticEnum<ECrowdMeshSlots>();
	check(CrowdMeshSlotsEnum);

	for (uint8 MeshIdx = 0; MeshIdx < NumberOfAdditionalCrowdMeshes; ++MeshIdx)
	{
		const uint8 SlotIdx = MeshIdx + 1;
		const ECrowdMeshSlots MeshSlot = static_cast<ECrowdMeshSlots>(SlotIdx);
		const FString MeshName = FString::Printf(TEXT("CrowdWardrobe_%s"), *CrowdMeshSlotsEnum->GetNameStringByValue(SlotIdx));

		USkeletalMeshComponent* MeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(*MeshName);
		CrowdWardrobeMeshes[MeshIdx] = MeshComponent;

		if (MeshComponent)
		{
			MeshComponent->SetupAttachment(GetCrowdWardrobeMeshComponentForSlot(GetParentMeshSlot(MeshSlot)));
			MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			MeshComponent->SetHiddenInGame(true, true);
			MeshComponent->SetVisibility(false, true);
			MeshComponent->bUseAttachParentBound = true;
		}
	}

	const uint8 NumberOfCrowdGroomSlots = static_cast<uint8>(ECrowdHairSlots::MAX);
	CrowdWardrobeGroomComponents.SetNum(NumberOfCrowdGroomSlots);

	UEnum* CrowdHairSlotsEnum = StaticEnum<ECrowdHairSlots>();
	check(CrowdHairSlotsEnum);

	for (uint8 GroomIdx = 0; GroomIdx < NumberOfCrowdGroomSlots; ++GroomIdx)
	{
		const FString GroomName =
			FString::Printf(TEXT("CrowdWardrobe_%s"), *CrowdHairSlotsEnum->GetNameStringByValue(GroomIdx));

		UGroomComponent* GroomComponent = CreateDefaultSubobject<UGroomComponent>(*GroomName);
		CrowdWardrobeGroomComponents[GroomIdx] = GroomComponent;

		if (GroomComponent)
		{
			GroomComponent->SetupAttachment(GetCrowdWardrobeMeshComponentForSlot(ECrowdMeshSlots::Head));
			GroomComponent->AttachmentName = TEXT("head");
			GroomComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			GroomComponent->SetHiddenInGame(true, true);
			GroomComponent->SetVisibility(false, true);
			GroomComponent->bUseAttachParentBound = true;
		}
	}

	CrowdAccessoryMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CrowdWardrobe_Accessory"));
	CrowdAccessoryMeshComponent->SetupAttachment(CrowdBaseMeshComponent);
	CrowdAccessoryMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CrowdAccessoryMeshComponent->SetHiddenInGame(true, true);
	CrowdAccessoryMeshComponent->SetVisibility(false, true);
	CrowdAccessoryMeshComponent->bUseAttachParentBound = true;

	OutfitComponent = CreateDefaultSubobject<UNPCOutfitComponent>(TEXT("OutfitComponent"));

	ModularBaseMeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("ModularAppearance_Base"));
	ModularBaseMeshComponent->SetupAttachment(GetMesh());
	ModularBaseMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ModularBaseMeshComponent->SetHiddenInGame(true, true);
	ModularBaseMeshComponent->SetVisibility(false, true);
	ModularBaseMeshComponent->bUseAttachParentBound = true;

	ModularHeadMeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("ModularAppearance_Head"));
	ModularHeadMeshComponent->SetupAttachment(ModularBaseMeshComponent);
	ModularHeadMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ModularHeadMeshComponent->SetHiddenInGame(true, true);
	ModularHeadMeshComponent->SetVisibility(false, true);
	ModularHeadMeshComponent->bUseAttachParentBound = true;

	ModularTopMeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("ModularAppearance_Top"));
	ModularTopMeshComponent->SetupAttachment(ModularBaseMeshComponent);
	ModularTopMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ModularTopMeshComponent->SetHiddenInGame(true, true);
	ModularTopMeshComponent->SetVisibility(false, true);
	ModularTopMeshComponent->bUseAttachParentBound = true;

	ModularBottomMeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("ModularAppearance_Bottom"));
	ModularBottomMeshComponent->SetupAttachment(ModularBaseMeshComponent);
	ModularBottomMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ModularBottomMeshComponent->SetHiddenInGame(true, true);
	ModularBottomMeshComponent->SetVisibility(false, true);
	ModularBottomMeshComponent->bUseAttachParentBound = true;

	ModularShoesMeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("ModularAppearance_Shoes"));
	ModularShoesMeshComponent->SetupAttachment(ModularBaseMeshComponent);
	ModularShoesMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ModularShoesMeshComponent->SetHiddenInGame(true, true);
	ModularShoesMeshComponent->SetVisibility(false, true);
	ModularShoesMeshComponent->bUseAttachParentBound = true;

	ModularGlovesMeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("ModularAppearance_Gloves"));
	ModularGlovesMeshComponent->SetupAttachment(ModularBaseMeshComponent);
	ModularGlovesMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ModularGlovesMeshComponent->SetHiddenInGame(true, true);
	ModularGlovesMeshComponent->SetVisibility(false, true);
	ModularGlovesMeshComponent->bUseAttachParentBound = true;

	ModularChestMeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("ModularAppearance_Chest"));
	ModularChestMeshComponent->SetupAttachment(ModularBaseMeshComponent);
	ModularChestMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ModularChestMeshComponent->SetHiddenInGame(true, true);
	ModularChestMeshComponent->SetVisibility(false, true);
	ModularChestMeshComponent->bUseAttachParentBound = true;

	ModularHeadAccessoryComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ModularAppearance_HeadAccessory"));
	ModularHeadAccessoryComponent->SetupAttachment(ModularBaseMeshComponent);
	ModularHeadAccessoryComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ModularHeadAccessoryComponent->SetHiddenInGame(true, true);
	ModularHeadAccessoryComponent->SetVisibility(false, true);
	ModularHeadAccessoryComponent->bUseAttachParentBound = true;

	ModularFaceAccessoryComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ModularAppearance_FaceAccessory"));
	ModularFaceAccessoryComponent->SetupAttachment(ModularBaseMeshComponent);
	ModularFaceAccessoryComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ModularFaceAccessoryComponent->SetHiddenInGame(true, true);
	ModularFaceAccessoryComponent->SetVisibility(false, true);
	ModularFaceAccessoryComponent->bUseAttachParentBound = true;

	ModularBackAccessoryComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ModularAppearance_BackAccessory"));
	ModularBackAccessoryComponent->SetupAttachment(ModularBaseMeshComponent);
	ModularBackAccessoryComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ModularBackAccessoryComponent->SetHiddenInGame(true, true);
	ModularBackAccessoryComponent->SetVisibility(false, true);
	ModularBackAccessoryComponent->bUseAttachParentBound = true;

	ModularRightHandAccessoryComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ModularAppearance_RightHandAccessory"));
	ModularRightHandAccessoryComponent->SetupAttachment(ModularBaseMeshComponent);
	ModularRightHandAccessoryComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ModularRightHandAccessoryComponent->SetHiddenInGame(true, true);
	ModularRightHandAccessoryComponent->SetVisibility(false, true);
	ModularRightHandAccessoryComponent->bUseAttachParentBound = true;

	ApplyCrowdWardrobePerformanceDefaults();
	ApplyInjuredMovementState();
	ApplyCrowdWardrobeRelativeTransform();
	UpdateCrowdWardrobeVisibilityState();
}

void AMassGASPNPCCharacter::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bDeathRagdollActive)
	{
		ResetCrowdPassReactState();
		RefreshDeathRagdoll(DeltaSeconds);
		return;
	}

	UpdatePendingBackAwayThreatFacing(DeltaSeconds);
	RefreshGASPAnimationDrivingState(DeltaSeconds);
	RefreshCrowdPassReactState(DeltaSeconds);
	ApplyInjuredMovementState();
	RefreshInjuredBloodVFX();
	RefreshCrowdWardrobePerformanceBudget();
}

void AMassGASPNPCCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		MeshComponent->AddTickPrerequisiteActor(this);
	}

	if (CrowdBaseMeshComponent)
	{
		CrowdBaseMeshComponent->AddTickPrerequisiteComponent(GetMesh());
	}

	if (USkeletalMeshComponent* HeadMeshComponent = GetCrowdWardrobeMeshComponentForSlot(ECrowdMeshSlots::Head))
	{
		if (CrowdBaseMeshComponent)
		{
			HeadMeshComponent->AddTickPrerequisiteComponent(CrowdBaseMeshComponent);
		}
	}

	if (ModularBaseMeshComponent)
	{
		ModularBaseMeshComponent->AddTickPrerequisiteComponent(GetMesh());
	}

	if (ModularHeadMeshComponent && ModularBaseMeshComponent)
	{
		ModularHeadMeshComponent->AddTickPrerequisiteComponent(ModularBaseMeshComponent);
	}
}

void AMassGASPNPCCharacter::BeginPlay()
{
	Super::BeginPlay();

	LoadGASPDefaultAssets();
	LoadCrowdWardrobeDefaultAssets();
	if (!DeathDespawnSurfaceVFX)
	{
		DeathDespawnSurfaceVFX = LoadObject<UNiagaraSystem>(nullptr, MassGASPNPCPaths::DefaultNPCSurfaceDissolveVFX);
	}
	if (!InjuredBloodVFX)
	{
		InjuredBloodVFX = LoadObject<UNiagaraSystem>(nullptr, MassGASPNPCPaths::DefaultInjuredBloodVFX);
	}
	if (!HeadshotBleedVFX)
	{
		HeadshotBleedVFX = LoadObject<UNiagaraSystem>(nullptr, MassGASPNPCPaths::DefaultHeadshotBleedVFX);
	}
	if (!HeadshotGroundVFX)
	{
		HeadshotGroundVFX = LoadObject<UNiagaraSystem>(nullptr, MassGASPNPCPaths::DefaultHeadshotGroundVFX);
	}
	if (!HeadshotSound)
	{
		HeadshotSound = LoadObject<USoundBase>(nullptr, MassGASPNPCPaths::DefaultHeadshotSound);
	}
	LoadDefaultReactionAnimations();
	StopActiveReactionAnimation(0.0f);
	UnlockMovementAfterReaction();
	CachedMassBehaviorState = ENPCMassBehaviorState::Idle;
	CachedMassDesiredReaction = ECrowdResolvedReaction::None;
	CachedMassThreatLocation = FVector::ZeroVector;
	bHasCachedMassThreatLocation = false;
	ResetCrowdPassReactState();
	ClearPendingBackAwayThreatFacing();
	LastReactionAnimationTimeSeconds = -1000.0f;
	CurrentHealth = MaxHealth;
	ResetFatalHeadshotPresentation();
	bHasSpawnedDeathDrop = false;
	DeathRagdollTargetLocation = FVector::ZeroVector;
	ResetDeathDespawnImpactData();
	SetCanBeDamaged(true);
	ConfigureDamageCollision();
	ApplyGASPPresentationDefaults();
	ApplyInjuredMovementState();
	RefreshGASPAnimationDrivingState(0.0f);
	RefreshInjuredBloodVFX();
	RefreshGASPLinkedLayers(true);
	ApplySpawnProfileSelection(false);
	BuildCrowdWardrobe();
}

void AMassGASPNPCCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopActiveReactionAnimation(0.0f);
	UnlockMovementAfterReaction();
	StopHeadshotBleedVFX(true);
	StopInjuredBloodVFX(true);
	ClearLifecycleTimers();
	ResetDeathRagdoll();
	MassEntityHandle.Reset();
	SpawnedCombatReplacement = nullptr;
	bCombatReplacementSpawned = false;
	bCachedMassStateFlee = false;
	bCachedMassStateDead = false;
	bCachedMassStateSurrender = false;
	CachedMassBehaviorState = ENPCMassBehaviorState::Idle;
	CachedMassDesiredReaction = ECrowdResolvedReaction::None;
	CachedMassThreatLocation = FVector::ZeroVector;
	bHasCachedMassThreatLocation = false;
	ResetCrowdPassReactState();
	ClearPendingBackAwayThreatFacing();
	LastReactionAnimationTimeSeconds = -1000.0f;
	ResetDeathDespawnImpactData();
	Super::EndPlay(EndPlayReason);
}

void AMassGASPNPCCharacter::OnGetOrSpawn(FMassEntityManager* EntityManager, const FMassEntityHandle MassAgent)
{
	MassEntityHandle = MassAgent;
	SpawnedCombatReplacement = nullptr;
	bCombatReplacementSpawned = false;
	StopActiveReactionAnimation(0.0f);
	UnlockMovementAfterReaction();
	CachedMassBehaviorState = ENPCMassBehaviorState::Idle;
	CachedMassDesiredReaction = ECrowdResolvedReaction::None;
	CachedMassThreatLocation = FVector::ZeroVector;
	bHasCachedMassThreatLocation = false;
	ResetCrowdPassReactState();
	ClearPendingBackAwayThreatFacing();
	LastReactionAnimationTimeSeconds = -1000.0f;
	bHasCachedGASPDrivingState = false;
	bHasCachedGASPFacingRotation = false;
	SetActorTickEnabled(true);
	ResetFatalHeadshotPresentation();
	ApplyInjuredMovementState();
	RefreshGASPAnimationDrivingState(0.0f);
	RefreshInjuredBloodVFX();
	ApplyGASPPresentationDefaults();
	RefreshGASPLinkedLayers(true);
	ApplySpawnProfileSelection(false);

	const bool bAppliedWardrobeFromVisualization =
		EntityManager && EntityManager->IsEntityActive(MassAgent) && TryBuildCrowdWardrobeFromMassVisualization();

	if (!bAppliedWardrobeFromVisualization && (bRebuildCrowdWardrobeOnSpawn || !bCrowdWardrobeBuilt))
	{
		BuildCrowdWardrobe();
	}
	else if (!bAppliedWardrobeFromVisualization)
	{
		UpdateCrowdWardrobeVisibilityState();
	}

	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		MeshComponent->InitAnim(true);
	}
}

void AMassGASPNPCCharacter::ResolveSpawnProfileSelection()
{
	ActiveVisualSpawnEntryName = NAME_None;
	ActiveVisualMode = ENPCVisualMode::CrowdRandom;
	ActiveOutfitSetAsset = nullptr;
	ActiveVisualProfileAsset = nullptr;
	ActiveOutfitSeed = GetCrowdWardrobeRandomSeed();

	const FNPCVisualSpawnSetEntry* ResolvedEntry = nullptr;
	if (ForcedOutfitSetAsset)
	{
		ActiveVisualMode = ENPCVisualMode::OutfitSet;
		ActiveOutfitSetAsset = ForcedOutfitSetAsset;
	}
	else
	{
		ActiveVisualProfileAsset = ForcedVisualProfileAsset;
		ResolvedEntry = ActiveVisualProfileAsset ? nullptr : ResolveVisualSpawnSetEntry();
	}

	if (!ForcedOutfitSetAsset && !ForcedVisualProfileAsset && ResolvedEntry)
	{
		ActiveVisualMode = ResolvedEntry->VisualMode;
		ActiveOutfitSetAsset = ResolvedEntry->OutfitSet;
		ActiveVisualProfileAsset = ResolvedEntry->VisualProfile;
		ActiveVisualSpawnEntryName = ResolvedEntry->EntryName;
	}

	if (ActiveVisualMode == ENPCVisualMode::OutfitSet && !ActiveOutfitSetAsset)
	{
		ActiveVisualMode = ENPCVisualMode::CrowdRandom;
	}

	if (ForcedBehaviorProfileAsset)
	{
		ActiveBehaviorProfileAsset = ForcedBehaviorProfileAsset;
	}
	else if (ResolvedEntry && ResolvedEntry->BehaviorProfileOverride)
	{
		ActiveBehaviorProfileAsset = ResolvedEntry->BehaviorProfileOverride;
	}
	else
	{
		ActiveBehaviorProfileAsset = DefaultBehaviorProfileAsset;
	}

	const UNPCBehaviorProfileDataAsset* BehaviorProfile = GetResolvedBehaviorProfile();
	bIsLawEnforcement = BehaviorProfile ? BehaviorProfile->bIsLawEnforcement : false;
	bCanUseWeapons = BehaviorProfile ? BehaviorProfile->bCanUseWeapons : false;
}

void AMassGASPNPCCharacter::ApplySpawnProfileSelection(const bool bRebuildCrowdWardrobe)
{
	ResolveSpawnProfileSelection();
	RefreshCrowdWardrobeOptionsFromProfile();
	ApplyBehaviorProfile(true);

	if (bRebuildCrowdWardrobe)
	{
		BuildCrowdWardrobe();
	}
}

bool AMassGASPNPCCharacter::BuildCombatVisualHandoff(
	FCombatNPCVisualHandoffData& OutHandoffData,
	const bool bHideSourceAfterApply) const
{
	if (HasOutfitSetAppearanceConfigured())
	{
		OutHandoffData = FCombatNPCVisualHandoffData();
		OutHandoffData.SourceActor = const_cast<AMassGASPNPCCharacter*>(this);
		OutHandoffData.WorldTransform = GetActorTransform();
		OutHandoffData.SourceVelocity = GetVelocity();
		OutHandoffData.bHideSourceActorAfterApply = bHideSourceAfterApply;
		OutHandoffData.VisualMode = ENPCVisualMode::OutfitSet;
		OutHandoffData.OutfitSet = ActiveOutfitSetAsset;
		OutHandoffData.AppearanceSeed = ActiveOutfitSeed != 0 ? ActiveOutfitSeed : GetCrowdWardrobeRandomSeed();

		if (OutfitComponent && OutfitComponent->IsOutfitApplied())
		{
			OutHandoffData.ResolvedOutfit = OutfitComponent->GetLastResolvedOutfit();
			OutHandoffData.bHasResolvedOutfit = OutHandoffData.ResolvedOutfit.HasAnyAppearance();
		}

		if (!OutHandoffData.bHasResolvedOutfit && ActiveOutfitSetAsset)
		{
			OutHandoffData.bHasResolvedOutfit =
				ActiveOutfitSetAsset->ResolveOutfit(OutHandoffData.AppearanceSeed, OutHandoffData.ResolvedOutfit);
		}

		OutHandoffData.bOutfitPreservedByIdentity = OutHandoffData.bHasResolvedOutfit;
		UNPCOutfitComponent::AppendAuditLog(
			this,
			FString::Printf(
				TEXT("mode=OutfitSet context=CombatHandoff outfitSet=%s outfitEntry=%s seed=%d combatHandoffPreserved=%s result=%s"),
				ActiveOutfitSetAsset ? *ActiveOutfitSetAsset->GetPathName() : TEXT("None"),
				*OutHandoffData.ResolvedOutfit.EntryName.ToString(),
				OutHandoffData.AppearanceSeed,
				OutHandoffData.bOutfitPreservedByIdentity ? TEXT("yes") : TEXT("no"),
				OutHandoffData.bHasResolvedOutfit ? TEXT("ready") : TEXT("failed")));

		return OutHandoffData.bHasResolvedOutfit;
	}

	if (!ACombatNPCCharacter::BuildVisualHandoffFromActor(
		const_cast<AMassGASPNPCCharacter*>(this),
		OutHandoffData,
		bHideSourceAfterApply,
		false))
	{
		return false;
	}

	OutHandoffData.VisualMode = ENPCVisualMode::CrowdRandom;
	OutHandoffData.VisualProfile = ActiveVisualProfileAsset;
	OutHandoffData.CrowdCharacterData = CrowdCharacterData;
	OutHandoffData.AppearanceSeed = GetCrowdWardrobeRandomSeed();
	OutHandoffData.CrowdWardrobeOptions = CrowdWardrobeOptions;
	OutHandoffData.bHasCrowdWardrobeOptions = CrowdCharacterData.Get() != nullptr;

	if (bCrowdWardrobeBuilt)
	{
		OutHandoffData.CrowdWardrobeDefinition = CurrentCrowdWardrobeDefinition;
		OutHandoffData.bHasCrowdWardrobeDefinition = true;
	}

	return true;
}

ACombatNPCCharacter* AMassGASPNPCCharacter::SpawnCombatReplacement(
	TSubclassOf<ACombatNPCCharacter> CombatNPCClass,
	AActor* InitialCombatTarget,
	const bool bHideSourceAfterSpawn,
	const bool bRetireMassAfterSpawn,
	const bool bStartAsWeaponDrawnWarning,
	const float WarningStandDownSeconds)
{
	const UNPCBehaviorProfileDataAsset* BehaviorProfile = GetResolvedBehaviorProfile();
	if (!BehaviorProfile || !BehaviorProfile->bCanUseWeapons)
	{
		return nullptr;
	}

	TSubclassOf<ACombatNPCCharacter> ResolvedCombatNPCClass = CombatNPCClass;
	if (!ResolvedCombatNPCClass)
	{
		ResolvedCombatNPCClass = BehaviorProfile->CombatReplacementClass;
	}

	if (!ResolvedCombatNPCClass)
	{
		return nullptr;
	}

	if (!bRetireMassAfterSpawn)
	{
		StopActiveReactionAnimation(0.05f);
		ClearPendingBackAwayThreatFacing();
		UnlockMovementAfterReaction();
		FreezeMassMovementForReaction();
	}

	ApplyCrowdWardrobeShadowState(true);

	FCombatNPCVisualHandoffData HandoffData;
	if (!BuildCombatVisualHandoff(HandoffData, bHideSourceAfterSpawn))
	{
		if (!bRetireMassAfterSpawn)
		{
			ReleaseMassMovementAfterReaction();
		}
		return nullptr;
	}

	bCombatReplacementSpawned = true;
	ACombatNPCCharacter* CombatReplacement = ACombatNPCCharacter::SpawnFromVisualHandoff(
		this,
		ResolvedCombatNPCClass,
		HandoffData,
		InitialCombatTarget,
		BehaviorProfile->CombatRoleProfileOverride);
	if (CombatReplacement)
	{
		SpawnedCombatReplacement = CombatReplacement;
		bCombatReplacementSpawned = true;
		if (bStartAsWeaponDrawnWarning)
		{
			CombatReplacement->BeginWeaponDrawnWarning(
				InitialCombatTarget,
				FMath::Max(0.0f, WarningStandDownSeconds),
				!bRetireMassAfterSpawn);
		}
		if (bRetireMassAfterSpawn)
		{
			RetireMassEntityAfterCombatReplacement();
		}
	}
	else
	{
		bCombatReplacementSpawned = false;
		if (!bRetireMassAfterSpawn)
		{
			ReleaseMassMovementAfterReaction();
		}
	}

	return CombatReplacement;
}

ACombatNPCCharacter* AMassGASPNPCCharacter::SpawnConfiguredCombatReplacement(
	AActor* InitialCombatTarget,
	const bool bHideSourceAfterSpawn,
	const bool bRetireMassAfterSpawn,
	const bool bStartAsWeaponDrawnWarning,
	const float WarningStandDownSeconds)
{
	return SpawnCombatReplacement(
		nullptr,
		InitialCombatTarget,
		bHideSourceAfterSpawn,
		bRetireMassAfterSpawn,
		bStartAsWeaponDrawnWarning,
		WarningStandDownSeconds);
}

bool AMassGASPNPCCharacter::ResumeFromCombatWarningStandDown(const FTransform& ResumeTransform)
{
	return ResumeFromCombatWarningStandDownWithVisualState(ResumeTransform, FCombatNPCVisualHandoffData());
}

bool AMassGASPNPCCharacter::FindCombatReturnMassLocation(
	const FVector& SearchLocation,
	const float SearchRadius,
	FVector& OutReturnLocation) const
{
	OutReturnLocation = FVector::ZeroVector;

	UWorld* World = GetWorld();
	UZoneGraphSubsystem* ZoneSubsystem = World ? World->GetSubsystem<UZoneGraphSubsystem>() : nullptr;
	if (!ZoneSubsystem)
	{
		return false;
	}

	FMassEntityManager* EntityManager = nullptr;
	if (!TryGetMassEntityManager(EntityManager) ||
		!EntityManager ||
		!MassEntityHandle.IsSet() ||
		!EntityManager->IsEntityValid(MassEntityHandle))
	{
		return false;
	}

	FZoneGraphTagFilter LaneFilter;
	LaneFilter.AnyTags = FZoneGraphTagMask(CrowdZoneGraphTagMaskValue);
	{
		const FMassEntityView EntityView(*EntityManager, MassEntityHandle);
		if (const FMassZoneGraphNavigationParameters* NavigationParams =
			EntityView.GetConstSharedFragmentDataPtr<FMassZoneGraphNavigationParameters>())
		{
			const FZoneGraphTagFilter& NavigationLaneFilter = NavigationParams->LaneFilter;
			if (NavigationLaneFilter.AnyTags != FZoneGraphTagMask::None ||
				NavigationLaneFilter.AllTags != FZoneGraphTagMask::None ||
				NavigationLaneFilter.NotTags != FZoneGraphTagMask::None)
			{
				LaneFilter = NavigationLaneFilter;
			}
		}
	}

	const float ClampedSearchRadius = FMath::Max(100.0f, SearchRadius);
	const FBox QueryBounds = FBox::BuildAABB(
		SearchLocation,
		FVector(ClampedSearchRadius, ClampedSearchRadius, ClampedSearchRadius));

	FZoneGraphLaneLocation LaneLocation;
	float DistanceSqr = 0.0f;
	float LaneLength = 0.0f;
	if (!ZoneSubsystem->FindNearestLane(QueryBounds, LaneFilter, LaneLocation, DistanceSqr) ||
		!LaneLocation.IsValid() ||
		!ZoneSubsystem->GetLaneLength(LaneLocation.LaneHandle, LaneLength))
	{
		return false;
	}

	OutReturnLocation = LaneLocation.Position;
	return true;
}

void AMassGASPNPCCharacter::RetireSourceAfterCombatReplacementEnded()
{
	RetireMassEntityAfterCombatReplacement();
}

bool AMassGASPNPCCharacter::ResumeFromCombatWarningStandDownWithVisualState(
	const FTransform& ResumeTransform,
	const FCombatNPCVisualHandoffData& SourceVisualHandoff)
{
	if (bIsDead)
	{
		return false;
	}

	UWorld* World = GetWorld();
	FMassEntityManager* EntityManager = nullptr;
	if (TryGetMassEntityManager(EntityManager) && EntityManager && EntityManager->IsProcessing())
	{
		return false;
	}

	if ((!EntityManager && !TryGetMassEntityManager(EntityManager)) ||
		!EntityManager ||
		!MassEntityHandle.IsSet() ||
		!EntityManager->IsEntityValid(MassEntityHandle))
	{
		return false;
	}

	UZoneGraphSubsystem* ZoneSubsystem = World ? World->GetSubsystem<UZoneGraphSubsystem>() : nullptr;
	if (!ZoneSubsystem)
	{
		return false;
	}

	FZoneGraphTagFilter LaneFilter;
	LaneFilter.AnyTags = FZoneGraphTagMask(CrowdZoneGraphTagMaskValue);
	{
		const FMassEntityView EntityView(*EntityManager, MassEntityHandle);
		if (const FMassZoneGraphNavigationParameters* NavigationParams =
			EntityView.GetConstSharedFragmentDataPtr<FMassZoneGraphNavigationParameters>())
		{
			const FZoneGraphTagFilter& NavigationLaneFilter = NavigationParams->LaneFilter;
			if (NavigationLaneFilter.AnyTags != FZoneGraphTagMask::None ||
				NavigationLaneFilter.AllTags != FZoneGraphTagMask::None ||
				NavigationLaneFilter.NotTags != FZoneGraphTagMask::None)
			{
				LaneFilter = NavigationLaneFilter;
			}
		}
	}

	const FBox ReturnLaneQueryBounds = FBox::BuildAABB(
		ResumeTransform.GetLocation(),
		FVector(CombatReturnDefaultMassLaneSearchRadius));
	FZoneGraphLaneLocation ReturnLaneLocation;
	float ReturnLaneDistanceSqr = 0.0f;
	float ReturnLaneLength = 0.0f;
	if (!ZoneSubsystem->FindNearestLane(ReturnLaneQueryBounds, LaneFilter, ReturnLaneLocation, ReturnLaneDistanceSqr) ||
		!ReturnLaneLocation.IsValid() ||
		!ZoneSubsystem->GetLaneLength(ReturnLaneLocation.LaneHandle, ReturnLaneLength))
	{
		return false;
	}

	FTransform MassResumeTransform = ResumeTransform;
	MassResumeTransform.SetLocation(ReturnLaneLocation.Position);
	const FVector LaneForward = ReturnLaneLocation.Tangent.GetSafeNormal2D();
	if (!LaneForward.IsNearlyZero())
	{
		MassResumeTransform.SetRotation(FRotator(0.0f, LaneForward.Rotation().Yaw, 0.0f).Quaternion());
	}

	StopActiveReactionAnimation(0.05f);
	ClearPendingBackAwayThreatFacing();
	UnlockMovementAfterReaction();
	ReleaseMassMovementAfterReaction();
	bCombatReplacementSpawned = false;
	SpawnedCombatReplacement = nullptr;
	bCachedMassStateFlee = false;
	bCachedMassStateDead = false;
	bCachedMassStateSurrender = false;
	CachedMassBehaviorState = ENPCMassBehaviorState::Idle;
	CachedMassDesiredReaction = ECrowdResolvedReaction::None;
	CachedMassThreatLocation = FVector::ZeroVector;
	bHasCachedMassThreatLocation = false;
	LastReactionAnimationTimeSeconds = -1000.0f;
	ResetCrowdPassReactState();

	SetActorTransform(MassResumeTransform, false, nullptr, ETeleportType::TeleportPhysics);
	SetCanBeDamaged(true);
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
	SetActorTickEnabled(true);
	SetHeldObjectVisible(false);
	ConfigureDamageCollision();

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->StopMovementImmediately();
		MoveComp->SetMovementMode(MOVE_Walking);
	}

	RestoreCombatWarningVisualState(SourceVisualHandoff);
	ApplyInjuredMovementState();
	UpdateCrowdWardrobeVisibilityState();
	ApplyCrowdWardrobeShadowState(true);
	RefreshGASPLinkedLayers(true);
	RefreshGASPAnimationDrivingState(0.0f);
	RefreshCrowdWardrobePerformanceBudget(true);

	if (!EntityManager)
	{
		TryGetMassEntityManager(EntityManager);
	}

	if (EntityManager && MassEntityHandle.IsSet() && EntityManager->IsEntityValid(MassEntityHandle))
	{
		const float Now = World ? World->GetTimeSeconds() : 0.0f;
		const FMassEntityView EntityView(*EntityManager, MassEntityHandle);
		const FNPCMassBehaviorParameters* CoreParams = EntityView.GetConstSharedFragmentDataPtr<FNPCMassBehaviorParameters>();

		FMassZoneGraphLaneLocationFragment* LaneLocation =
			EntityManager->GetFragmentDataPtr<FMassZoneGraphLaneLocationFragment>(MassEntityHandle);
		FMassZoneGraphShortPathFragment* ShortPath =
			EntityManager->GetFragmentDataPtr<FMassZoneGraphShortPathFragment>(MassEntityHandle);
		FMassZoneGraphCachedLaneFragment* CachedLane =
			EntityManager->GetFragmentDataPtr<FMassZoneGraphCachedLaneFragment>(MassEntityHandle);
		FMassMoveTargetFragment* MoveTarget =
			EntityManager->GetFragmentDataPtr<FMassMoveTargetFragment>(MassEntityHandle);

		if (LaneLocation)
		{
			LaneLocation->LaneHandle = ReturnLaneLocation.LaneHandle;
			LaneLocation->DistanceAlongLane = ReturnLaneLocation.DistanceAlongLane;
			LaneLocation->LaneLength = ReturnLaneLength;
		}

		if (FTransformFragment* TransformFragment = EntityManager->GetFragmentDataPtr<FTransformFragment>(MassEntityHandle))
		{
			TransformFragment->SetTransform(MassResumeTransform);
		}

		if (FNPCMassStateFragment* CoreState = EntityManager->GetFragmentDataPtr<FNPCMassStateFragment>(MassEntityHandle))
		{
			CoreState->PreviousState = CoreState->CurrentState;
			CoreState->CurrentState = ENPCMassBehaviorState::Idle;
			CoreState->LastReason = ENPCMassDecisionReason::ManualReset;
			CoreState->StateEnteredTime = Now;
			CoreState->LastTransitionTime = Now;
			CoreState->bTransitionLocked = false;
			CoreState->TransitionLockEndTime = 0.0f;
		}

		if (FNPCMassIntentFragment* Intent = EntityManager->GetFragmentDataPtr<FNPCMassIntentFragment>(MassEntityHandle))
		{
			Intent->PreviousIntent = Intent->CurrentIntent;
			Intent->CurrentIntent = ENPCMassBehaviorIntent::Route;
			Intent->MoveTarget = FVector::ZeroVector;
			Intent->bHasMoveTarget = false;
			Intent->LastIntentChangeTime = Now;
			Intent->IntentCooldownEndTime = Now;
			Intent->PostFleeAvoidLocation = FVector::ZeroVector;
			Intent->PostFleeAvoidUntilTime = 0.0f;
			Intent->bHasPostFleeAvoidLocation = false;
		}

		if (FNPCMassThreatFragment* CoreThreat = EntityManager->GetFragmentDataPtr<FNPCMassThreatFragment>(MassEntityHandle))
		{
			CoreThreat->ActiveStimulus = ENPCThreatStimulusType::None;
			CoreThreat->SourceActor.Reset();
			CoreThreat->LastKnownThreatLocation = MassResumeTransform.GetLocation();
			CoreThreat->StimulusStrength = 0.0f;
			CoreThreat->CurrentFear = CoreParams ? CoreParams->MinimumFear : 0.0f;
			CoreThreat->PendingFear = 0.0f;
			CoreThreat->LastStimulusTime = -1.0f;
			CoreThreat->LastFearUpdateTime = Now;
			CoreThreat->bThreatActive = false;
			CoreThreat->AlertHandledDecisionSerial = 0;
		}

		if (FNPCMassDecisionFragment* CoreDecision = EntityManager->GetFragmentDataPtr<FNPCMassDecisionFragment>(MassEntityHandle))
		{
			CoreDecision->SerialNumber += 1;
			CoreDecision->NextDecisionAllowedTime = Now;
			CoreDecision->LastDecisionTime = Now;
		}

		if (FCrowdReactionFragment* Reaction = EntityManager->GetFragmentDataPtr<FCrowdReactionFragment>(MassEntityHandle))
		{
			ResetCrowdReactionRequestState(*Reaction);
		}

		if (MoveTarget)
		{
			MoveTarget->CreateNewAction(EMassMovementAction::Stand, *World);
			if (LaneLocation && ShortPath && CachedLane && ZoneSubsystem->GetZoneGraphStorage(ReturnLaneLocation.LaneHandle.DataHandle))
			{
				UE::MassNavigation::ActivateActionStand(
					*World,
					this,
					MassEntityHandle,
					*ZoneSubsystem,
					*LaneLocation,
					0.0f,
					*MoveTarget,
					*ShortPath,
					*CachedLane);
			}
			MoveTarget->Center = MassResumeTransform.GetLocation();
			MoveTarget->Forward = MassResumeTransform.GetRotation().GetForwardVector();
			MoveTarget->DistanceToGoal = 0.0f;
			MoveTarget->EntityDistanceToGoal = 0.0f;
			MoveTarget->DesiredSpeed.Set(0.0f);
			MoveTarget->IntentAtGoal = EMassMovementAction::Stand;
		}

		if (FMassVelocityFragment* MassVelocity = EntityManager->GetFragmentDataPtr<FMassVelocityFragment>(MassEntityHandle))
		{
			MassVelocity->Value = FVector::ZeroVector;
		}

		if (FMassDesiredMovementFragment* DesiredMovement = EntityManager->GetFragmentDataPtr<FMassDesiredMovementFragment>(MassEntityHandle))
		{
			DesiredMovement->DesiredVelocity = FVector::ZeroVector;
			DesiredMovement->DesiredFacing = MassResumeTransform.GetRotation();
			DesiredMovement->DesiredMaxSpeedOverride = FLT_MAX;
		}

		if (FMassForceFragment* Force = EntityManager->GetFragmentDataPtr<FMassForceFragment>(MassEntityHandle))
		{
			Force->Value = FVector::ZeroVector;
		}

		SignalStateTreeDecisionTick(*this, *EntityManager, MassEntityHandle, TEXT("CombatWarningStandDown"));
	}

	return true;
}

void AMassGASPNPCCharacter::ResumeFromCombatWarningStandDownDeferred(
	FTransform ResumeTransform,
	FCombatNPCVisualHandoffData SourceVisualHandoff)
{
	ResumeFromCombatWarningStandDownWithVisualState(ResumeTransform, SourceVisualHandoff);
}

void AMassGASPNPCCharacter::RestoreCombatWarningVisualState(const FCombatNPCVisualHandoffData& SourceVisualHandoff)
{
	if (SourceVisualHandoff.VisualMode == ENPCVisualMode::OutfitSet && SourceVisualHandoff.OutfitSet)
	{
		ActiveVisualMode = ENPCVisualMode::OutfitSet;
		ActiveOutfitSetAsset = SourceVisualHandoff.OutfitSet;
		ActiveOutfitSeed = SourceVisualHandoff.AppearanceSeed;
		ClearCrowdWardrobeAppearance();
		ClearModularAppearance();
		if (OutfitComponent)
		{
			if (SourceVisualHandoff.bHasResolvedOutfit)
			{
				OutfitComponent->ApplyResolvedOutfit(
					SourceVisualHandoff.OutfitSet,
					SourceVisualHandoff.ResolvedOutfit,
					SourceVisualHandoff.AppearanceSeed,
					GetMesh(),
					GetMesh(),
					TEXT("MassReturn"));
			}
			else
			{
				OutfitComponent->ApplyOutfitSet(
					SourceVisualHandoff.OutfitSet,
					SourceVisualHandoff.AppearanceSeed,
					GetMesh(),
					GetMesh(),
					TEXT("MassReturn"));
			}
		}
		UpdateCrowdWardrobeVisibilityState();
		return;
	}

	if (SourceVisualHandoff.CrowdCharacterData)
	{
		CrowdCharacterData = SourceVisualHandoff.CrowdCharacterData;
	}

	ClearOutfitSetAppearance();
	ActiveVisualMode = ENPCVisualMode::CrowdRandom;

	if (SourceVisualHandoff.VisualProfile)
	{
		ActiveVisualProfileAsset = SourceVisualHandoff.VisualProfile;
	}

	if (SourceVisualHandoff.bHasCrowdWardrobeOptions)
	{
		CrowdWardrobeOptions = SourceVisualHandoff.CrowdWardrobeOptions;
	}

	if (SourceVisualHandoff.bHasCrowdWardrobeDefinition)
	{
		BuildCrowdWardrobeFromDefinition(SourceVisualHandoff.CrowdWardrobeDefinition);
		return;
	}

	if (SourceVisualHandoff.bHasCrowdWardrobeOptions && CrowdCharacterData)
	{
		FCrowdCharacterDefinition CharacterDefinition;
		CrowdWardrobeOptions.GenerateCharacterDefinition(CrowdCharacterData, CharacterDefinition);
		BuildCrowdWardrobeFromDefinition(CharacterDefinition);
		return;
	}

	ApplyGASPPresentationDefaults();
}

void AMassGASPNPCCharacter::CommitCombatWarningEscalation(ACombatNPCCharacter* CombatReplacement)
{
	if (!IsValid(CombatReplacement) || bIsDead)
	{
		return;
	}

	SpawnedCombatReplacement = CombatReplacement;
	bCombatReplacementSpawned = true;
	RetireMassEntityAfterCombatReplacement();
}

void AMassGASPNPCCharacter::RetireMassEntityAfterCombatReplacement()
{
	bCombatReplacementSpawned = true;
	SetHeldObjectVisible(false);
	SetCrowdWardrobeVisible(false);
	SetOutfitSetAppearanceVisible(false);
	SetModularAppearanceVisible(false);
	SetActorHiddenInGame(true);
	SetCanBeDamaged(false);
	SetActorEnableCollision(false);
	SetActorTickEnabled(false);

	FMassEntityManager* EntityManager = nullptr;
	if (TryGetMassEntityManager(EntityManager) && EntityManager && EntityManager->IsProcessing())
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimerForNextTick(
				FTimerDelegate::CreateUObject(this, &AMassGASPNPCCharacter::RetireMassEntityAfterCombatReplacement));
		}
		return;
	}

	UMassAgentComponent* AgentComp = MassAgentComponent.Get()
		? MassAgentComponent.Get()
		: FindComponentByClass<UMassAgentComponent>();
	if (!AgentComp)
	{
		MassEntityHandle.Reset();
		return;
	}

	const FMassEntityHandle EntityToRetire = AgentComp->GetEntityHandle();
	if (!EntityToRetire.IsSet())
	{
		MassEntityHandle.Reset();
		return;
	}

	MassEntityHandle.Reset();
	AgentComp->KillEntity(true);
}

void AMassGASPNPCCharacter::SetAdditionalMeshOffset(const float Offset)
{
	AdditionalMeshOffset = Offset;
	ApplyGASPMeshRelativeTransform();
	ApplyCrowdWardrobeRelativeTransform();
}

bool AMassGASPNPCCharacter::CanBePooled_Implementation()
{
	return true;
}

void AMassGASPNPCCharacter::PrepareForPooling_Implementation()
{
	StopActiveReactionAnimation(0.0f);
	UnlockMovementAfterReaction();
	StopInjuredBloodVFX(true);
	bIsInjured = false;
	ApplyInjuredMovementState();
	ResetFatalHeadshotPresentation();
	ClearLifecycleTimers();
	ResetDeathDespawnDissolveState();
	ClearThreatStimulus(ENPCThreatStimulusType::None, nullptr, GetActorLocation());
	ResetDeathRagdoll();
	MassEntityHandle.Reset();
	AdditionalMeshOffset = 0.0f;
	CurrentHealth = MaxHealth;
	bIsDead = false;
	bIsInjured = false;
	bCachedMassStateFlee = false;
	bCachedMassStateDead = false;
	bCachedMassStateSurrender = false;
	CachedMassBehaviorState = ENPCMassBehaviorState::Idle;
	CachedMassDesiredReaction = ECrowdResolvedReaction::None;
	CachedMassThreatLocation = FVector::ZeroVector;
	bHasCachedMassThreatLocation = false;
	ResetCrowdPassReactState();
	ClearPendingBackAwayThreatFacing();
	LastReactionAnimationTimeSeconds = -1000.0f;
	bHasSpawnedDeathDrop = false;
	DeathRagdollTargetLocation = FVector::ZeroVector;
	ResetDeathDespawnImpactData();
	LocomotionAction = FGameplayTag::EmptyTag;
	ActiveVisualProfileAsset = nullptr;
	ActiveVisualMode = ENPCVisualMode::CrowdRandom;
	ActiveOutfitSetAsset = nullptr;
	ActiveOutfitSeed = 0;
	ActiveBehaviorProfileAsset = nullptr;
	ActiveVisualSpawnEntryName = NAME_None;
	bIsLawEnforcement = false;
	bCanUseWeapons = false;
	SpawnedCombatReplacement = nullptr;
	bCombatReplacementSpawned = false;
	bHasCachedGASPDrivingState = false;
	bHasCachedGASPFacingRotation = false;
	CachedGASPVelocity = FVector::ZeroVector;
	CachedGASPAcceleration = FVector::ZeroVector;
	CachedGASPActorTransform = FTransform::Identity;

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->StopMovementImmediately();
	}

	SetHeldObjectVisible(false);
	SetCrowdWardrobeVisible(false);
	SetOutfitSetAppearanceVisible(false);
	SetModularAppearanceVisible(false);
	ClearOutfitSetAppearance();
	SetActorHiddenInGame(true);
	SetCanBeDamaged(false);
	SetActorEnableCollision(false);
	SetActorTickEnabled(false);
}

void AMassGASPNPCCharacter::PrepareForGame_Implementation()
{
	StopActiveReactionAnimation(0.0f);
	UnlockMovementAfterReaction();
	ClearLifecycleTimers();
	ResetDeathRagdoll();
	CurrentHealth = MaxHealth;
	bIsDead = false;
	bIsInjured = false;
	ResetFatalHeadshotPresentation();
	bCachedMassStateFlee = false;
	bCachedMassStateDead = false;
	bCachedMassStateSurrender = false;
	CachedMassBehaviorState = ENPCMassBehaviorState::Idle;
	CachedMassDesiredReaction = ECrowdResolvedReaction::None;
	CachedMassThreatLocation = FVector::ZeroVector;
	bHasCachedMassThreatLocation = false;
	ResetCrowdPassReactState();
	ClearPendingBackAwayThreatFacing();
	LastReactionAnimationTimeSeconds = -1000.0f;
	bHasSpawnedDeathDrop = false;
	ResetDeathDespawnDissolveState();
	DeathRagdollTargetLocation = FVector::ZeroVector;
	ResetDeathDespawnImpactData();
	LocomotionAction = FGameplayTag::EmptyTag;
	ActiveVisualProfileAsset = nullptr;
	ActiveVisualMode = ENPCVisualMode::CrowdRandom;
	ActiveOutfitSetAsset = nullptr;
	ActiveOutfitSeed = 0;
	ActiveBehaviorProfileAsset = nullptr;
	ActiveVisualSpawnEntryName = NAME_None;
	bIsLawEnforcement = false;
	bCanUseWeapons = false;
	SpawnedCombatReplacement = nullptr;
	bCombatReplacementSpawned = false;
	bHasCachedGASPDrivingState = false;
	bHasCachedGASPFacingRotation = false;

	SetCanBeDamaged(true);
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
	SetActorTickEnabled(true);
	SetHeldObjectVisible(false);
	ConfigureDamageCollision();

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->StopMovementImmediately();
		MoveComp->SetMovementMode(MOVE_Walking);
	}

	ApplyInjuredMovementState();
	RefreshInjuredBloodVFX();

	RefreshGASPAnimationDrivingState(0.0f);
	ApplyGASPPresentationDefaults();
	RefreshGASPLinkedLayers(true);
	ApplySpawnProfileSelection(false);
	BuildCrowdWardrobe();
}

FGASPAnimationStateData AMassGASPNPCCharacter::GetGASPAnimationState_Implementation() const
{
	FGASPAnimationStateData StateData;

	FVector SampleVelocity = CachedGASPVelocity;
	FVector SampleAcceleration = CachedGASPAcceleration;
	FTransform AnimationActorTransform = CachedGASPActorTransform;
	if (!bHasCachedGASPDrivingState)
	{
		AnimationActorTransform = GetActorTransform();
		if (bOverrideGASPActorTransformFromMovement && SampleVelocity.Size2D() > AnimationFacingMinSpeed)
		{
			FRotator FacingRotation = SampleVelocity.ToOrientationRotator();
			FacingRotation.Pitch = 0.0f;
			FacingRotation.Roll = 0.0f;
			AnimationActorTransform.SetRotation(FacingRotation.Quaternion());
		}

		if (bProjectVelocityToGASPFacing && SampleVelocity.Size2D() > AnimationFacingMinSpeed)
		{
			FVector FacingForward = AnimationActorTransform.GetRotation().GetForwardVector();
			FacingForward.Z = 0.0f;
			FacingForward.Normalize();

			if (!FacingForward.IsNearlyZero())
			{
				const float Speed2D = SampleVelocity.Size2D();
				const float VelocityZ = SampleVelocity.Z;
				SampleVelocity = FacingForward * Speed2D;
				SampleVelocity.Z = VelocityZ;
			}
		}
	}

	const float Speed2D = SampleVelocity.Size2D();
	const UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	const bool bDeadFromMass = bCachedMassStateDead;
	const bool bDead = bIsDead || bDeadFromMass;

	StateData.Velocity = SampleVelocity;
	StateData.ReplicatedAcceleration = SampleAcceleration;
	StateData.MovementMode = (MoveComp && MoveComp->IsFalling()) ? MovementModeTags::InAir : MovementModeTags::Grounded;
	StateData.MovementState = Speed2D > IdleSpeedThreshold ? MovementStateTags::Moving : MovementStateTags::Idle;
	StateData.Gait = ResolveGASPGait(Speed2D);
	StateData.RotationMode = ResolveGASPRotationMode();
	StateData.StanceMode = StanceMode;
	StateData.OverlayMode = ResolveGASPOverlayMode();
	StateData.PoseMode = ResolveGASPPoseMode();
	StateData.LocomotionAction = bDead ? LocomotionActionTags::Ragdoll : LocomotionAction;
	StateData.bOverrideActorTransform = bOverrideGASPActorTransformFromMovement;
	StateData.ActorTransform = AnimationActorTransform;
	StateData.bOverrideTrajectory = bOverrideGASPTrajectoryFromMovement;
	StateData.RagdollingState = RagdollingState;

	return StateData;
}

UMeshComponent* AMassGASPNPCCharacter::GetHeldObject_Implementation()
{
	return HeldObjectMesh && HeldObjectMesh->IsVisible() && HeldObjectMesh->GetSkeletalMeshAsset()
		? HeldObjectMesh
		: nullptr;
}

float AMassGASPNPCCharacter::GetHealthPercent() const
{
	if (MaxHealth <= 0.0f)
	{
		return 0.0f;
	}

	return CurrentHealth / MaxHealth;
}

float AMassGASPNPCCharacter::TakeDamage(
	float DamageAmount,
	const FDamageEvent& DamageEvent,
	AController* EventInstigator,
	AActor* DamageCauser)
{
	if (bIsDead)
	{
		return 0.0f;
	}

	const bool bIsHeadshot = IsHeadshotDamageEvent(DamageEvent);
	const float RequestedDamage = bIsHeadshot
		? DamageAmount * FMath::Max(0.0f, HeadshotDamageMultiplier)
		: DamageAmount;
	const float AppliedDamage = Super::TakeDamage(RequestedDamage, DamageEvent, EventInstigator, DamageCauser);
	if (AppliedDamage <= 0.0f)
	{
		return 0.0f;
	}

	SpawnBloodEffectsFromDamageEvent(DamageEvent);
	const bool bFatalHeadshot = bEnableFatalHeadshotHide &&
		!bFatalHeadshotVisualActive &&
		bIsHeadshot &&
		(CurrentHealth - AppliedDamage <= 0.0f);

	CurrentHealth = FMath::Clamp(CurrentHealth - AppliedDamage, 0.0f, MaxHealth);
	const bool bWasInjured = bIsInjured;
	const bool bShouldBeInjured = CurrentHealth > 0.0f && CurrentHealth < InjuredHealthThreshold;
	SetGASPInjured(bShouldBeInjured);
	AActor* DamageSourceActor = ResolveDamageSourceActor(EventInstigator, DamageCauser);
	const FVector ThreatLocation = ResolveThreatLocationFromDamageEvent(*this, DamageEvent, DamageSourceActor);

	

	if (CurrentHealth > 0.0f)
	{
		ReportThreatStimulus(ENPCThreatStimulusType::DamageTaken, ThreatLocation, DamageSourceActor, 1.0f);
	}

	if (UWorld* World = GetWorld())
	{
		if (UCrimeSubsystem* CrimeSubsystem = World->GetSubsystem<UCrimeSubsystem>())
		{
			if (DamageSourceActor &&
				DamageSourceActor != this &&
				IsPlayerControlledThreatSource(this, DamageSourceActor) &&
				!IsPlayerControlledVehicleCrimeOwner(DamageSourceActor))
			{
				const bool bFatalCrime = CurrentHealth <= 0.0f;
				FCrimeEvent CrimeEvent;
				CrimeEvent.Type = IsLawEnforcement()
					? (bFatalCrime ? ECrimeEventType::PoliceKilled : ECrimeEventType::PoliceHit)
					: (bFatalCrime ? ECrimeEventType::CivilianKilled : ECrimeEventType::CivilianHit);
				CrimeEvent.InstigatorActor = DamageSourceActor;
				CrimeEvent.VictimActor = this;
				CrimeEvent.Location = ThreatLocation;
				CrimeEvent.Severity = bFatalCrime ? 18.0f : 12.0f;
				CrimeEvent.TimeSeconds = World->GetTimeSeconds();
				CrimeSubsystem->SubmitCrimeEvent(CrimeEvent);
			}
		}
	}

	if (CurrentHealth <= 0.0f)
	{
		if (bFatalHeadshot)
		{
			ApplyFatalHeadshotPresentation(DamageEvent);
		}

		Die(&DamageEvent, AppliedDamage);
	}
	else if (bWasInjured != bIsInjured)
	{
		RefreshGASPLinkedLayers(true);
	}

	return AppliedDamage;
}

bool AMassGASPNPCCharacter::ApplyVehicleImpactDamage(
	const float DamageAmount,
	const FHitResult& ImpactHit,
	const FVector& ImpactVelocityChange,
	AController* EventInstigator,
	AActor* DamageCauser,
	const bool bForceRagdoll,
	const bool bForceFatal,
	const float RagdollRecoveryDelaySeconds)
{
	if (bIsDead)
	{
		return false;
	}

	FPointDamageEvent PointDamageEvent;
	PointDamageEvent.Damage = bForceFatal
		? FMath::Max(DamageAmount, CurrentHealth + 1.0f)
		: FMath::Min(DamageAmount, FMath::Max(0.0f, CurrentHealth - 1.0f));
	PointDamageEvent.HitInfo = ImpactHit;
	PointDamageEvent.ShotDirection = ImpactVelocityChange.GetSafeNormal();

	const bool bShouldApplyDamage = PointDamageEvent.Damage > 0.0f;
	const bool bPreviousPendingVehicleImpactDeathRagdoll = bPendingVehicleImpactDeathRagdoll;
	bPendingVehicleImpactDeathRagdoll = bForceRagdoll || bForceFatal || !ImpactVelocityChange.IsNearlyZero();
	if (bForceRagdoll && !bDeathRagdollActive)
	{
		StopActiveReactionAnimation(0.0f);
		UnlockMovementAfterReaction();
		FreezeMassMovementForReaction();
		bVehicleImpactRagdollActive = true;
		if (!StartDeathRagdoll(&PointDamageEvent, 1.0f))
		{
			bVehicleImpactRagdollActive = false;
			ApplyCrowdWardrobePerformanceDefaults();
			UpdateCrowdWardrobeVisibilityState();
			ReleaseMassMovementAfterReaction();
		}
	}

	const float AppliedDamage = bShouldApplyDamage
		? TakeDamage(PointDamageEvent.Damage, PointDamageEvent, EventInstigator, DamageCauser)
		: 0.0f;
	bPendingVehicleImpactDeathRagdoll = bPreviousPendingVehicleImpactDeathRagdoll;

	if (bIsDead)
	{
		ApplyVehicleImpactVelocityChange(ImpactVelocityChange);
		return true;
	}

	if (!bForceRagdoll)
	{
		return AppliedDamage > 0.0f;
	}

	if (!bDeathRagdollActive)
	{
		StopActiveReactionAnimation(0.05f);
		UnlockMovementAfterReaction();
		FreezeMassMovementForReaction();
		bVehicleImpactRagdollActive = true;
		if (!StartDeathRagdoll(&PointDamageEvent, FMath::Max(1.0f, AppliedDamage)))
		{
			bVehicleImpactRagdollActive = false;
			ApplyCrowdWardrobePerformanceDefaults();
			UpdateCrowdWardrobeVisibilityState();
			ReleaseMassMovementAfterReaction();
			return AppliedDamage > 0.0f;
		}
	}
	else
	{
		bVehicleImpactRagdollActive = true;
		UpdateCrowdWardrobeVisibilityState();
	}
	ApplyVehicleImpactVelocityChange(ImpactVelocityChange);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(VehicleImpactRagdollRecoveryTimerHandle);
		if (RagdollRecoveryDelaySeconds > KINDA_SMALL_NUMBER)
		{
			World->GetTimerManager().SetTimer(
				VehicleImpactRagdollRecoveryTimerHandle,
				this,
				&ThisClass::RecoverFromVehicleImpactRagdoll,
				RagdollRecoveryDelaySeconds,
				false);
		}
	}

	return true;
}

void AMassGASPNPCCharacter::SetGASPOverlayMode(const FGameplayTag NewOverlayMode, const bool bForceLinkedLayers)
{
	if (!NewOverlayMode.IsValid())
	{
		return;
	}

	const FGameplayTag OldOverlayMode = OverlayMode;
	OverlayMode = NewOverlayMode;

	if (bForceLinkedLayers || OldOverlayMode != OverlayMode)
	{
		LinkGASPAnimInstance(OverlayTable, OldOverlayMode, OverlayMode);
	}
}

void AMassGASPNPCCharacter::SetGASPPoseMode(const FGameplayTag NewPoseMode, const bool bForceLinkedLayers)
{
	if (!NewPoseMode.IsValid())
	{
		return;
	}

	const FGameplayTag OldPoseMode = PoseMode;
	PoseMode = NewPoseMode;

	if (bForceLinkedLayers || OldPoseMode != PoseMode)
	{
		LinkGASPAnimInstance(PosesTable, OldPoseMode, PoseMode);
	}
}

void AMassGASPNPCCharacter::SetGASPLocomotionAction(const FGameplayTag NewLocomotionAction)
{
	LocomotionAction = NewLocomotionAction;
}

void AMassGASPNPCCharacter::SetGASPInjured(const bool bNewInjured)
{
	if (bIsInjured == bNewInjured)
	{
		ApplyInjuredMovementState();
		RefreshInjuredBloodVFX();
		return;
	}

	bIsInjured = bNewInjured;
	ApplyInjuredMovementState();
	RefreshInjuredBloodVFX();
}

void AMassGASPNPCCharacter::SetGASPDead(const bool bNewDead)
{
	bIsDead = bNewDead;
	bCachedMassStateDead = bNewDead;
	if (bNewDead)
	{
		bCachedMassStateFlee = false;
		bCachedMassStateSurrender = false;
		StopInjuredBloodVFX(true);
		ResetCrowdPassReactState();
	}
	LocomotionAction = bIsDead ? LocomotionActionTags::Ragdoll : FGameplayTag::EmptyTag;
}

void AMassGASPNPCCharacter::SetHeldObjectVisible(const bool bNewVisible)
{
	if (!HeldObjectMesh)
	{
		return;
	}

	HeldObjectMesh->SetVisibility(bNewVisible, true);
	HeldObjectMesh->SetHiddenInGame(!bNewVisible, true);
}

void AMassGASPNPCCharacter::LoadGASPDefaultAssets()
{
	if (!OverlayTable)
	{
		OverlayTable = LoadObject<UChooserTable>(nullptr, MassGASPNPCPaths::DefaultOverlayTable);
	}

	if (!PosesTable)
	{
		PosesTable = LoadObject<UChooserTable>(nullptr, MassGASPNPCPaths::DefaultPoseTable);
	}

	if (!GASPAnimClass)
	{
		GASPAnimClass = LoadClass<UAnimInstance>(nullptr, MassGASPNPCPaths::DefaultMainAnimClass);
	}
	else if (GASPAnimClass->GetPathName().Contains(TEXT("/GASP/GASP/Blueprints/ABP_GASP_Character.")))
	{
		GASPAnimClass = LoadClass<UAnimInstance>(nullptr, MassGASPNPCPaths::DefaultMainAnimClass);
	}

	if (!GASPAnimClass)
	{
		GASPAnimClass = LoadClass<UAnimInstance>(nullptr, MassGASPNPCPaths::LegacyMainAnimClass);
	}

	if (!GASPPostProcessAnimClass)
	{
		GASPPostProcessAnimClass = LoadClass<UAnimInstance>(nullptr, MassGASPNPCPaths::DefaultPostProcessAnimClass);
	}

	if (!GASPSkeletalMesh)
	{
		GASPSkeletalMesh = LoadObject<USkeletalMesh>(nullptr, MassGASPNPCPaths::DefaultUEFNSkeletalMesh);
	}

	if (!GASPPhysicsAsset)
	{
		GASPPhysicsAsset = LoadObject<UPhysicsAsset>(nullptr, MassGASPNPCPaths::DefaultPhysicsAsset);
	}
}

void AMassGASPNPCCharacter::ApplyGASPPresentationDefaults()
{
	USkeletalMeshComponent* MeshComponent = GetMesh();
	if (!MeshComponent)
	{
		return;
	}

	LoadGASPDefaultAssets();

	if (bUseDefaultGASPMesh && GASPSkeletalMesh)
	{
		MeshComponent->SetSkeletalMesh(GASPSkeletalMesh, false);
	}

	ApplyGASPMeshRelativeTransform();

	if (GASPAnimClass && MeshComponent->GetAnimClass() != GASPAnimClass)
	{
		MeshComponent->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		MeshComponent->SetAnimInstanceClass(GASPAnimClass);
	}

	if (GASPPostProcessAnimClass)
	{
		MeshComponent->SetOverridePostProcessAnimBP(GASPPostProcessAnimClass.Get(), true);
	}

	if (bOverridePhysicsAssetWithGASP && GASPPhysicsAsset)
	{
		MeshComponent->SetPhysicsAsset(GASPPhysicsAsset, true);
	}

	if (bAlwaysTickHiddenGASPDriver)
	{
		MeshComponent->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	}
}

void AMassGASPNPCCharacter::ApplyGASPMeshRelativeTransform()
{
	USkeletalMeshComponent* MeshComponent = GetMesh();
	if (!MeshComponent || !bApplyGASPCharacterMeshOffset)
	{
		return;
	}

	MeshComponent->SetRelativeRotation_Direct(FRotator(0.0f, -90.0f, 0.0f));
	MeshComponent->SetRelativeLocation_Direct(FVector(0.0f, 0.0f, -90.0f + AdditionalMeshOffset));
}

void AMassGASPNPCCharacter::LoadCrowdWardrobeDefaultAssets()
{
	if (!CrowdCharacterData)
	{
		CrowdCharacterData = LoadObject<UCrowdCharacterDataAsset>(nullptr, MassGASPNPCPaths::DefaultCrowdCharacterData);
	}

	if (!CrowdWardrobeIKRetargeter)
	{
		CrowdWardrobeIKRetargeter = LoadObject<UIKRetargeter>(nullptr, MassGASPNPCPaths::DefaultCrowdWardrobeRetargeter);
	}

	if (!CrowdWardrobeAnimClass ||
		CrowdWardrobeAnimClass->GetPathName().Contains(TEXT("/Game/GAME/NPC/Animation/BP_GASP_CrowdRetargetAnim")))
	{
		CrowdWardrobeAnimClass = UMassGASPCrowdRetargetAnimInstance::StaticClass();
	}

	if (!CrowdWardrobeHeadAnimClass)
	{
		CrowdWardrobeHeadAnimClass = UMassGASPCrowdHeadAnimInstance::StaticClass();
	}
}

void AMassGASPNPCCharacter::BuildCrowdWardrobe()
{
	LoadCrowdWardrobeDefaultAssets();
	ResolveSpawnProfileSelection();
	RefreshCrowdWardrobeOptionsFromProfile();

	if (HasOutfitSetAppearanceConfigured())
	{
		BuildOutfitSetAppearance();
		return;
	}

	ClearOutfitSetAppearance();

	if (HasModularAppearanceConfigured())
	{
		BuildModularAppearance();
		return;
	}

	ClearModularAppearance();

	if (!bUseCrowdWardrobe || !CrowdCharacterData)
	{
		bCrowdWardrobeBuilt = false;
		SetCrowdWardrobeVisible(false);
		UpdateCrowdWardrobeVisibilityState();
		return;
	}

	if (TryBuildCrowdWardrobeFromMassVisualization())
	{
		return;
	}

	if (ShouldRandomizeCrowdWardrobeBuild())
	{
		FRandomStream RandomStream(GetCrowdWardrobeRandomSeed());
		CrowdWardrobeOptions.Randomize(*CrowdCharacterData, RandomStream);
	}

	FCrowdCharacterDefinition CharacterDefinition;
	CrowdWardrobeOptions.GenerateCharacterDefinition(CrowdCharacterData, CharacterDefinition);
	BuildCrowdWardrobeFromDefinition(CharacterDefinition);
}

bool AMassGASPNPCCharacter::TryBuildCrowdWardrobeFromMassVisualization()
{
	if (HasOutfitSetAppearanceConfigured())
	{
		return false;
	}

	if (!bUseCrowdWardrobe || !CrowdCharacterData || !MassEntityHandle.IsSet() || ShouldUseVisualProfileCrowdAppearance())
	{
		return false;
	}

	FMassEntityManager* EntityManager = nullptr;
	if (!TryGetMassEntityManager(EntityManager) || !EntityManager || !EntityManager->IsEntityActive(MassEntityHandle))
	{
		return false;
	}

	const FCitySampleCrowdVisualizationFragment* VisualizationFragment =
		EntityManager->GetFragmentDataPtr<FCitySampleCrowdVisualizationFragment>(MassEntityHandle);
	if (!VisualizationFragment)
	{
		return false;
	}

	CrowdWardrobeOptions = VisualizationFragment->VisualizationID.ToCharacterOptions();

	FCrowdCharacterDefinition CharacterDefinition;
	CrowdWardrobeOptions.GenerateCharacterDefinition(CrowdCharacterData, CharacterDefinition);
	BuildCrowdWardrobeFromDefinition(CharacterDefinition);
	return true;
}

void AMassGASPNPCCharacter::BuildOutfitSetAppearance()
{
	ClearCrowdWardrobeAppearance();
	ClearModularAppearance();

	UNPCOutfitSetDataAsset* OutfitSet = GetResolvedOutfitSet();
	if (!OutfitComponent || !OutfitSet)
	{
		UpdateCrowdWardrobeVisibilityState();
		return;
	}

	const int32 Seed = ActiveOutfitSeed != 0 ? ActiveOutfitSeed : GetCrowdWardrobeRandomSeed();
	const bool bApplied = OutfitComponent->ApplyOutfitSet(
		OutfitSet,
		Seed,
		GetMesh(),
		GetMesh(),
		TEXT("CrowdNPC"));
	if (bApplied)
	{
		OutfitComponent->ApplySkeletalPerformanceDefaults(
			bUseCrowdWardrobeUpdateRateOptimization,
			bUseRenderedOnlyCrowdWardrobeAnimTicks);
	}

	RefreshGASPLinkedLayers(true);
	UpdateCrowdWardrobeVisibilityState();
}

void AMassGASPNPCCharacter::BuildModularAppearance()
{
	ClearCrowdWardrobeAppearance();
	ClearOutfitSetAppearance();
	ClearModularAppearance();

	const UNPCModularAppearanceDataAsset* ModularAppearanceData = GetModularAppearanceData();
	if (!ModularAppearanceData)
	{
		UpdateCrowdWardrobeVisibilityState();
		return;
	}

	FNPCResolvedModularAppearance ResolvedAppearance;
	ModularAppearanceData->ResolveAppearance(GetCrowdWardrobeRandomSeed(), ResolvedAppearance);

	if (!ResolvedAppearance.BaseMesh.HasMesh())
	{
		
		UpdateCrowdWardrobeVisibilityState();
		return;
	}

	ApplyModularSkeletalMeshSlot(ModularBaseMeshComponent, ResolvedAppearance.BaseMesh, GetMesh());
	ApplyModularSkeletalMeshSlot(ModularHeadMeshComponent, ResolvedAppearance.HeadMesh, ModularBaseMeshComponent);
	ApplyModularSkeletalMeshSlot(ModularTopMeshComponent, ResolvedAppearance.TopMesh, ModularBaseMeshComponent);
	ApplyModularSkeletalMeshSlot(ModularBottomMeshComponent, ResolvedAppearance.BottomMesh, ModularBaseMeshComponent);
	ApplyModularSkeletalMeshSlot(ModularShoesMeshComponent, ResolvedAppearance.ShoesMesh, ModularBaseMeshComponent);
	ApplyModularSkeletalMeshSlot(ModularGlovesMeshComponent, ResolvedAppearance.GlovesMesh, ModularBaseMeshComponent);
	ApplyModularSkeletalMeshSlot(ModularChestMeshComponent, ResolvedAppearance.ChestMesh, ModularBaseMeshComponent);
	ApplyModularStaticMeshSlot(ModularHeadAccessoryComponent, ResolvedAppearance.HeadAccessory, ModularBaseMeshComponent);
	ApplyModularStaticMeshSlot(ModularFaceAccessoryComponent, ResolvedAppearance.FaceAccessory, ModularBaseMeshComponent);
	ApplyModularStaticMeshSlot(ModularBackAccessoryComponent, ResolvedAppearance.BackAccessory, ModularBaseMeshComponent);
	ApplyModularStaticMeshSlot(
		ModularRightHandAccessoryComponent,
		ResolvedAppearance.RightHandAccessory,
		ModularBaseMeshComponent);

	UpdateModularAppearanceAnimationMode();
	ApplyCrowdWardrobePerformanceDefaults();
	bModularAppearanceBuilt = ModularBaseMeshComponent && ModularBaseMeshComponent->GetSkeletalMeshAsset() != nullptr;
	RefreshGASPLinkedLayers(true);
	UpdateCrowdWardrobeVisibilityState();
}

void AMassGASPNPCCharacter::ClearOutfitSetAppearance()
{
	if (OutfitComponent)
	{
		OutfitComponent->ClearOutfit();
	}
}

void AMassGASPNPCCharacter::ClearModularAppearance()
{
	auto ResetSkeletalComponent = [](USkeletalMeshComponent* MeshComponent)
	{
		if (!MeshComponent)
		{
			return;
		}

		MeshComponent->SetLeaderPoseComponent(nullptr);
		MeshComponent->SetAnimInstanceClass(nullptr);
		MeshComponent->SetSkeletalMesh(nullptr);
		MeshComponent->ComponentTags.Remove(NAME_ModularAppearanceHidden);
		MeshComponent->SetVisibility(false, true);
		MeshComponent->SetHiddenInGame(true, true);
	};

	auto ResetStaticComponent = [](UStaticMeshComponent* MeshComponent)
	{
		if (!MeshComponent)
		{
			return;
		}

		MeshComponent->SetStaticMesh(nullptr);
		MeshComponent->SetVisibility(false, true);
		MeshComponent->SetHiddenInGame(true, true);
	};

	ResetSkeletalComponent(ModularBaseMeshComponent);
	ResetSkeletalComponent(ModularHeadMeshComponent);
	ResetSkeletalComponent(ModularTopMeshComponent);
	ResetSkeletalComponent(ModularBottomMeshComponent);
	ResetSkeletalComponent(ModularShoesMeshComponent);
	ResetSkeletalComponent(ModularGlovesMeshComponent);
	ResetSkeletalComponent(ModularChestMeshComponent);
	ResetStaticComponent(ModularHeadAccessoryComponent);
	ResetStaticComponent(ModularFaceAccessoryComponent);
	ResetStaticComponent(ModularBackAccessoryComponent);
	ResetStaticComponent(ModularRightHandAccessoryComponent);
	bModularAppearanceBuilt = false;
}

void AMassGASPNPCCharacter::ClearCrowdWardrobeAppearance()
{
	auto ResetSkeletalComponent = [](USkeletalMeshComponent* MeshComponent)
	{
		if (!MeshComponent)
		{
			return;
		}

		MeshComponent->SetLeaderPoseComponent(nullptr);
		MeshComponent->SetAnimInstanceClass(nullptr);
		MeshComponent->SetSkeletalMesh(nullptr);
		MeshComponent->EmptyOverrideMaterials();
		MeshComponent->SetVisibility(false, true);
		MeshComponent->SetHiddenInGame(true, true);
	};

	ResetSkeletalComponent(CrowdBaseMeshComponent);

	for (USkeletalMeshComponent* MeshComponent : CrowdWardrobeMeshes)
	{
		ResetSkeletalComponent(MeshComponent);
	}

	for (UGroomComponent* GroomComponent : CrowdWardrobeGroomComponents)
	{
		if (!GroomComponent)
		{
			continue;
		}

		GroomComponent->SetGroomAsset(nullptr, nullptr);
		GroomComponent->PhysicsAsset = nullptr;
		GroomComponent->SetVisibility(false, true);
		GroomComponent->SetHiddenInGame(true, true);
	}

	if (CrowdAccessoryMeshComponent)
	{
		CrowdAccessoryMeshComponent->SetStaticMesh(nullptr);
		CrowdAccessoryMeshComponent->EmptyOverrideMaterials();
		CrowdAccessoryMeshComponent->SetVisibility(false, true);
		CrowdAccessoryMeshComponent->SetHiddenInGame(true, true);
	}

	CurrentCrowdWardrobeDefinition = FCrowdCharacterDefinition();
	bCrowdWardrobeBuilt = false;
}

void AMassGASPNPCCharacter::RefreshCrowdWardrobeOptionsFromProfile()
{
	const UNPCVisualProfileDataAsset* VisualProfile = GetResolvedVisualProfile();
	if (!VisualProfile)
	{
		return;
	}

	FCrowdCharacterOptions ResolvedOptions;
	if (VisualProfile->TryResolveCrowdWardrobeOptions(GetCrowdWardrobeRandomSeed(), ResolvedOptions))
	{
		CrowdWardrobeOptions = ResolvedOptions;
	}
}

void AMassGASPNPCCharacter::ApplyBehaviorProfile(const bool bSignalStateTree)
{
	const UNPCBehaviorProfileDataAsset* BehaviorProfile = GetResolvedBehaviorProfile();
	if (!BehaviorProfile || !BehaviorProfile->bOverrideReactionProfile)
	{
		return;
	}

	FMassEntityManager* EntityManager = nullptr;
	if (!TryGetMassEntityManager(EntityManager) || !EntityManager || !MassEntityHandle.IsSet() || !EntityManager->IsEntityActive(MassEntityHandle))
	{
		return;
	}

	FCrowdReactionFragment* Reaction = EntityManager->GetFragmentDataPtr<FCrowdReactionFragment>(MassEntityHandle);
	if (!Reaction)
	{
		return;
	}

	const ECrowdReactionProfile NewProfile = BehaviorProfile->ReactionProfile;
	const bool bProfileChanged =
		Reaction->ReactionProfile != NewProfile ||
		Reaction->ConfigDefaultProfile != NewProfile ||
		Reaction->bWantsRandomProfile ||
		!Reaction->bProfileInitialized;

	Reaction->ReactionProfile = NewProfile;
	Reaction->ConfigDefaultProfile = NewProfile;
	Reaction->bProfileInitialized = true;
	Reaction->bWantsRandomProfile = false;
	ResetCrowdReactionRequestState(*Reaction);

	if (!bSignalStateTree || !bProfileChanged)
	{
		return;
	}

	SignalStateTreeDecisionTick(*this, *EntityManager, MassEntityHandle, TEXT("BehaviorProfileApplied"));
}

void AMassGASPNPCCharacter::LoadDefaultReactionAnimations()
{
	if (AlertReactionAnimations.IsEmpty())
	{
		AddReactionAnimationIfAvailable(
			AlertReactionAnimations,
			TEXT("/Game/GAME/NPC/Animation/ReactionAnims/AS_Alertness.AS_Alertness"));
		AddReactionAnimationIfAvailable(
			AlertReactionAnimations,
			TEXT("/Game/GAME/NPC/Animation/ReactionAnims/AS_StealthilyAfraid.AS_StealthilyAfraid"));
	}

	if (BackAwayReactionAnimations.IsEmpty())
	{
		AddReactionAnimationIfAvailable(
			BackAwayReactionAnimations,
			TEXT("/Game/GAME/NPC/Animation/ReactionAnims/RM/AS_PleaseStopRM.AS_PleaseStopRM"));

		if (BackAwayReactionAnimations.IsEmpty())
		{
			AddReactionAnimationIfAvailable(
				BackAwayReactionAnimations,
				TEXT("/Game/GAME/NPC/Animation/ReactionAnims/AS_Alertness.AS_Alertness"));
			AddReactionAnimationIfAvailable(
				BackAwayReactionAnimations,
				TEXT("/Game/GAME/NPC/Animation/ReactionAnims/AS_StealthilyAfraid.AS_StealthilyAfraid"));
		}
	}

	if (FleeReactionAnimations.IsEmpty())
	{
		AddReactionAnimationIfAvailable(
			FleeReactionAnimations,
			TEXT("/Game/GAME/NPC/Animation/ReactionAnims/AS_ExplosionNearby.AS_ExplosionNearby"));
	}

	if (SurrenderReactionAnimations.IsEmpty())
	{
		AddReactionAnimationIfAvailable(
			SurrenderReactionAnimations,
			TEXT("/Game/GAME/NPC/Animation/ReactionAnims/AS_DontDoThis.AS_DontDoThis"));
		AddReactionAnimationIfAvailable(
			SurrenderReactionAnimations,
			TEXT("/Game/GAME/NPC/Animation/ReactionAnims/AS_PleaseStop.AS_PleaseStop"));
		AddReactionAnimationIfAvailable(
			SurrenderReactionAnimations,
			TEXT("/Game/GAME/NPC/Animation/ReactionAnims/AS_Supplication.AS_Supplication"));
	}
}

bool AMassGASPNPCCharacter::ShouldUseRootMotionForReaction(
	const ENPCMassBehaviorState RequestedState,
	const ECrowdResolvedReaction RequestedReaction) const
{
	return RequestedState != ENPCMassBehaviorState::Surrender &&
		RequestedReaction == ECrowdResolvedReaction::BackAway &&
		bUseRootMotionForBackAwayReaction;
}

bool AMassGASPNPCCharacter::TryResolveThreatFacingRotation(FRotator& OutFacingRotation) const
{
	FVector ThreatLocation = CachedMassThreatLocation;
	if (!bHasCachedMassThreatLocation)
	{
		ThreatLocation = FVector::ZeroVector;
	}

	const FVector ToThreat = ThreatLocation - GetActorLocation();
	if (ToThreat.SizeSquared2D() <= KINDA_SMALL_NUMBER)
	{
		return false;
	}

	OutFacingRotation = ToThreat.GetSafeNormal2D().ToOrientationRotator();
	OutFacingRotation.Pitch = 0.0f;
	OutFacingRotation.Roll = 0.0f;
	return true;
}

bool AMassGASPNPCCharacter::TryStartBackAwayThreatFacing(const float CurrentTimeSeconds)
{
	if (!bFaceThreatBeforeBackAwayReaction || !bEnableReactionAnimations || bIsDead)
	{
		return false;
	}

	FRotator ThreatFacingRotation = FRotator::ZeroRotator;
	if (!TryResolveThreatFacingRotation(ThreatFacingRotation))
	{
		return false;
	}

	const float AngleDeltaDegrees = FMath::Abs(FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw, ThreatFacingRotation.Yaw));
	if (AngleDeltaDegrees <= BackAwayThreatFacingToleranceDegrees)
	{
		SetActorRotation(ThreatFacingRotation);
		CachedGASPFacingRotation = ThreatFacingRotation;
		bHasCachedGASPFacingRotation = true;
		return false;
	}

	LockMovementForReaction(
		false,
		BackAwayThreatFacingMaxPrepSeconds + ReactionMovementLockPaddingSeconds,
		true);

	bPendingBackAwayThreatFacing = true;
	PendingBackAwayThreatFacingStartTime = CurrentTimeSeconds;
	return true;
}

void AMassGASPNPCCharacter::UpdatePendingBackAwayThreatFacing(const float DeltaSeconds)
{
	if (!bPendingBackAwayThreatFacing)
	{
		return;
	}

	FRotator ThreatFacingRotation = FRotator::ZeroRotator;
	if (!TryResolveThreatFacingRotation(ThreatFacingRotation))
	{
		ClearPendingBackAwayThreatFacing();
		PlayReactionAnimationFromSet(
			BackAwayReactionAnimations,
			CachedMassBehaviorState,
			ECrowdResolvedReaction::BackAway,
			BackAwayReactionPlayRate,
			BackAwayReactionMaxDurationSeconds,
			false);
		return;
	}

	const FRotator CurrentRotation = GetActorRotation();
	const FRotator NewRotation =
		BackAwayThreatFacingInterpSpeedDegrees <= KINDA_SMALL_NUMBER || DeltaSeconds <= 0.0f
			? ThreatFacingRotation
			: FMath::RInterpConstantTo(CurrentRotation, ThreatFacingRotation, DeltaSeconds, BackAwayThreatFacingInterpSpeedDegrees);

	SetActorRotation(NewRotation);
	CachedGASPFacingRotation = NewRotation;
	bHasCachedGASPFacingRotation = true;

	const float RemainingAngleDegrees = FMath::Abs(FMath::FindDeltaAngleDegrees(NewRotation.Yaw, ThreatFacingRotation.Yaw));
	const UWorld* World = GetWorld();
	const float ElapsedSeconds =
		World ? FMath::Max(0.0f, World->GetTimeSeconds() - PendingBackAwayThreatFacingStartTime) : BackAwayThreatFacingMaxPrepSeconds;

	if (RemainingAngleDegrees <= BackAwayThreatFacingToleranceDegrees || ElapsedSeconds >= BackAwayThreatFacingMaxPrepSeconds)
	{
		SetActorRotation(ThreatFacingRotation);
		CachedGASPFacingRotation = ThreatFacingRotation;
		bHasCachedGASPFacingRotation = true;
		ClearPendingBackAwayThreatFacing();
		PlayReactionAnimationFromSet(
			BackAwayReactionAnimations,
			CachedMassBehaviorState,
			ECrowdResolvedReaction::BackAway,
			BackAwayReactionPlayRate,
			BackAwayReactionMaxDurationSeconds,
			false);
	}
}

void AMassGASPNPCCharacter::ClearPendingBackAwayThreatFacing()
{
	bPendingBackAwayThreatFacing = false;
	PendingBackAwayThreatFacingStartTime = -1000.0f;
}

bool AMassGASPNPCCharacter::TryConsumeWeaponDrawnThreatAfterReaction(const float ReactionStartTimeSeconds)
{
	if (!bClearWeaponDrawnThreatAfterBackAwayReaction || ReactionStartTimeSeconds < 0.0f)
	{
		return false;
	}

	FMassEntityManager* EntityManager = nullptr;
	if (!TryGetMassEntityManager(EntityManager))
	{
		return false;
	}

	const FNPCMassThreatFragment* ThreatFragment = EntityManager->GetFragmentDataPtr<FNPCMassThreatFragment>(MassEntityHandle);
	if (!ThreatFragment || !ThreatFragment->bThreatActive || ThreatFragment->ActiveStimulus != ENPCThreatStimulusType::WeaponDrawn)
	{
		return false;
	}

	const float SafeTolerance = FMath::Max(0.0f, BackAwayThreatConsumeToleranceSeconds);
	if (ThreatFragment->LastStimulusTime > (ReactionStartTimeSeconds + SafeTolerance))
	{
		return false;
	}

	return ClearThreatStimulus(
		ENPCThreatStimulusType::WeaponDrawn,
		ThreatFragment->SourceActor.Get(),
		GetActorLocation());
}

void AMassGASPNPCCharacter::HandleReactionAnimationStateChanged(
	const ENPCMassBehaviorState PreviousState,
	const ENPCMassBehaviorState NewState,
	const ECrowdResolvedReaction PreviousDesiredReaction,
	const ECrowdResolvedReaction NewDesiredReaction)
{
	const bool bSurrenderOverlayStateChanged =
		(PreviousState == ENPCMassBehaviorState::Surrender) != (NewState == ENPCMassBehaviorState::Surrender);
	if (bSurrenderOverlayStateChanged)
	{
		RefreshGASPLinkedLayers(true);
	}

	const bool bLeavingBackAway = PreviousDesiredReaction == ECrowdResolvedReaction::BackAway &&
		NewDesiredReaction != ECrowdResolvedReaction::BackAway;
	if (bLeavingBackAway && bPendingBackAwayThreatFacing)
	{
		ClearPendingBackAwayThreatFacing();
		if (!ActiveReactionMontage)
		{
			UnlockMovementAfterReaction();
		}
	}

	if (NewState == ENPCMassBehaviorState::Dead)
	{
		ClearPendingBackAwayThreatFacing();
		StopActiveReactionAnimation(0.05f);
		UnlockMovementAfterReaction();
		return;
	}

	if (!bEnableReactionAnimations)
	{
		if (PreviousState == ENPCMassBehaviorState::Surrender && NewState != ENPCMassBehaviorState::Surrender)
		{
			StopActiveReactionAnimation(0.1f);
			UnlockMovementAfterReaction();
		}

		return;
	}

	if (PreviousState == ENPCMassBehaviorState::Surrender && NewState != ENPCMassBehaviorState::Surrender)
	{
		StopActiveReactionAnimation(0.12f);
		UnlockMovementAfterReaction();
	}

	if (NewState == ENPCMassBehaviorState::Surrender && PreviousState != ENPCMassBehaviorState::Surrender)
	{
		TriggerReactionAnimationForMassState(NewState, NewDesiredReaction, false);
		return;
	}

	if (NewState == ENPCMassBehaviorState::Flee && PreviousState != ENPCMassBehaviorState::Flee)
	{
		const bool bNeedsReactionInterrupt =
			bPendingBackAwayThreatFacing ||
			ActiveReactionMontage ||
			bReactionMovementLocked ||
			bMassMovementSuspendedForReaction;
		if (bNeedsReactionInterrupt)
		{
			ClearPendingBackAwayThreatFacing();
			StopActiveReactionAnimation(0.06f);
			UnlockMovementAfterReaction();
		}

		TriggerReactionAnimationForMassState(NewState, NewDesiredReaction, true);
		return;
	}

	const bool bEnteredBackAway =
		NewDesiredReaction == ECrowdResolvedReaction::BackAway &&
		(PreviousDesiredReaction != ECrowdResolvedReaction::BackAway || PreviousState != NewState);
	if (bEnteredBackAway && NewState != ENPCMassBehaviorState::Surrender)
	{
		TriggerReactionAnimationForMassState(NewState, NewDesiredReaction, false);
	}
}

void AMassGASPNPCCharacter::TriggerReactionAnimationForMassState(
	const ENPCMassBehaviorState RequestedState,
	const ECrowdResolvedReaction RequestedReaction,
	const bool bForceReplay)
{
	if (!bEnableReactionAnimations || bIsDead)
	{
		return;
	}

	const UWorld* World = GetWorld();
	const float CurrentTimeSeconds = World ? World->GetTimeSeconds() : 0.0f;
	if (!bForceReplay && (CurrentTimeSeconds - LastReactionAnimationTimeSeconds) < ReactionAnimationReplayCooldown)
	{
		if (RequestedState != ENPCMassBehaviorState::Flee)
		{
			TryConsumeWeaponDrawnThreatAfterReaction(CurrentTimeSeconds);
		}
		return;
	}

	if (!bForceReplay && ActiveReactionMontage &&
		ActiveReactionState == RequestedState &&
		ActiveReactionResolvedReaction == RequestedReaction)
	{
		return;
	}

	if (RequestedState == ENPCMassBehaviorState::Surrender)
	{
		PlayReactionAnimationFromSet(
			SurrenderReactionAnimations,
			RequestedState,
			RequestedReaction,
			SurrenderReactionPlayRate,
			0.0f,
			false);
		return;
	}

	if (RequestedState == ENPCMassBehaviorState::Flee)
	{
		PlayReactionAnimationFromSet(
			FleeReactionAnimations,
			RequestedState,
			RequestedReaction,
			FleeReactionPlayRate,
			FleeReactionMaxDurationSeconds,
			false);
		return;
	}

	if (RequestedReaction == ECrowdResolvedReaction::Alert || RequestedReaction == ECrowdResolvedReaction::CombatReady)
	{
		PlayReactionAnimationFromSet(
			AlertReactionAnimations,
			RequestedState,
			RequestedReaction,
			1.0f,
			0.0f,
			false);
		return;
	}

	if (RequestedReaction == ECrowdResolvedReaction::BackAway)
	{
		if (TryStartBackAwayThreatFacing(CurrentTimeSeconds))
		{
			return;
		}

		PlayReactionAnimationFromSet(
			BackAwayReactionAnimations,
			RequestedState,
			RequestedReaction,
			BackAwayReactionPlayRate,
			BackAwayReactionMaxDurationSeconds,
			false);
	}
}

void AMassGASPNPCCharacter::PlayReactionAnimationFromSet(
	const TArray<TObjectPtr<UAnimSequenceBase>>& AnimationSet,
	const ENPCMassBehaviorState RequestedState,
	const ECrowdResolvedReaction RequestedReaction,
	const float PlayRate,
	const float MaxDurationSeconds,
	const bool bLooping)
{
	if (AnimationSet.IsEmpty())
	{
		if (RequestedState != ENPCMassBehaviorState::Flee)
		{
			TryConsumeWeaponDrawnThreatAfterReaction(GetWorld() ? GetWorld()->GetTimeSeconds() : -1.0f);
		}
		return;
	}

	UAnimInstance* AnimInstance = GetReactionAnimInstance();
	if (!IsValid(AnimInstance))
	{
		if (RequestedState != ENPCMassBehaviorState::Flee)
		{
			TryConsumeWeaponDrawnThreatAfterReaction(GetWorld() ? GetWorld()->GetTimeSeconds() : -1.0f);
		}
		return;
	}

	TArray<TObjectPtr<UAnimSequenceBase>> ValidAnimations;
	ValidAnimations.Reserve(AnimationSet.Num());
	for (UAnimSequenceBase* Animation : AnimationSet)
	{
		if (IsValid(Animation))
		{
			ValidAnimations.Add(Animation);
		}
	}

	if (ValidAnimations.IsEmpty())
	{
		if (RequestedState != ENPCMassBehaviorState::Flee)
		{
			TryConsumeWeaponDrawnThreatAfterReaction(GetWorld() ? GetWorld()->GetTimeSeconds() : -1.0f);
		}
		return;
	}

	UnlockMovementAfterReaction();
	StopActiveReactionAnimation(0.08f);
	ClearPendingBackAwayThreatFacing();

	if (!bHasSavedReactionRootMotionMode)
	{
		SavedReactionRootMotionMode = static_cast<uint8>(AnimInstance->RootMotionMode.GetValue());
		bHasSavedReactionRootMotionMode = true;
	}

	UAnimSequenceBase* SelectedAnimation = ValidAnimations[FMath::RandRange(0, ValidAnimations.Num() - 1)];
	const bool bUseRootMotion = ShouldUseRootMotionForReaction(RequestedState, RequestedReaction);
	AnimInstance->SetRootMotionMode(
		bUseRootMotion ? ERootMotionMode::RootMotionFromMontagesOnly : ERootMotionMode::IgnoreRootMotion);
	const float SafePlayRate = FMath::Max(0.01f, PlayRate);
	const float EstimatedDuration = FMath::Max(0.01f, SelectedAnimation->GetPlayLength() / SafePlayRate);
	const float EffectiveDuration =
		MaxDurationSeconds > 0.0f ? FMath::Min(EstimatedDuration, MaxDurationSeconds) : EstimatedDuration;

	ActiveReactionMontage = AnimInstance->PlaySlotAnimationAsDynamicMontage(
		SelectedAnimation,
		ReactionAnimationSlotName.IsNone() ? FName(TEXT("DefaultSlot")) : ReactionAnimationSlotName,
		ReactionAnimationBlendInTime,
		ReactionAnimationBlendOutTime,
		SafePlayRate,
		bLooping ? SurrenderReactionLoopCount : 1);

	if (!ActiveReactionMontage)
	{
		RestoreReactionRootMotionMode();
		if (RequestedState != ENPCMassBehaviorState::Flee)
		{
			TryConsumeWeaponDrawnThreatAfterReaction(GetWorld() ? GetWorld()->GetTimeSeconds() : -1.0f);
		}
		return;
	}

	ActiveReactionState = RequestedState;
	ActiveReactionResolvedReaction = RequestedReaction;
	LastReactionAnimationTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : LastReactionAnimationTimeSeconds;
	LockMovementForReaction(
		bLooping,
		bLooping ? 0.0f : (EffectiveDuration + ReactionMovementLockPaddingSeconds),
		!bUseRootMotion);

	if (!bLooping)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(ReactionAnimationFinishTimerHandle);
			World->GetTimerManager().SetTimer(
				ReactionAnimationFinishTimerHandle,
				this,
				&AMassGASPNPCCharacter::HandleReactionAnimationFinished,
				EffectiveDuration + ReactionAnimationBlendOutTime,
				false);
		}
	}
}

void AMassGASPNPCCharacter::StopActiveReactionAnimation(const float BlendOutTime)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ReactionAnimationFinishTimerHandle);
	}

	if (UAnimInstance* AnimInstance = GetReactionAnimInstance())
	{
		if (ActiveReactionMontage)
		{
			AnimInstance->Montage_Stop(BlendOutTime, ActiveReactionMontage);
		}
	}

	ActiveReactionMontage = nullptr;
	ActiveReactionState = ENPCMassBehaviorState::None;
	ActiveReactionResolvedReaction = ECrowdResolvedReaction::None;
	ClearPendingBackAwayThreatFacing();
	RestoreReactionRootMotionMode();
}

void AMassGASPNPCCharacter::RestoreReactionRootMotionMode()
{
	if (!bHasSavedReactionRootMotionMode)
	{
		return;
	}

	if (UAnimInstance* AnimInstance = GetReactionAnimInstance())
	{
		AnimInstance->SetRootMotionMode(static_cast<ERootMotionMode::Type>(SavedReactionRootMotionMode));
	}

	bHasSavedReactionRootMotionMode = false;
}

void AMassGASPNPCCharacter::HandleReactionAnimationFinished()
{
	const ECrowdResolvedReaction FinishedReaction = ActiveReactionResolvedReaction;
	const float ReactionStartTimeSeconds = LastReactionAnimationTimeSeconds;

	StopActiveReactionAnimation(ReactionAnimationBlendOutTime);
	UnlockMovementAfterReaction();

	if (FinishedReaction != ECrowdResolvedReaction::None && FinishedReaction != ECrowdResolvedReaction::Flee)
	{
		TryConsumeWeaponDrawnThreatAfterReaction(ReactionStartTimeSeconds);
	}
}

void AMassGASPNPCCharacter::LockMovementForReaction(
	const bool bHoldUntilStateExit,
	const float UnlockDelaySeconds,
	const bool bDisableCharacterMovement)
{
	bReactionMovementLocked = true;
	bHoldReactionMovementUntilStateExit = bHoldUntilStateExit;

	FreezeMassMovementForReaction();

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->StopMovementImmediately();
		if (bDisableCharacterMovement)
		{
			MoveComp->DisableMovement();
		}
		else
		{
			MoveComp->SetMovementMode(MOVE_Walking);
		}
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ReactionMovementUnlockTimerHandle);
		if (!bHoldUntilStateExit && UnlockDelaySeconds > KINDA_SMALL_NUMBER)
		{
			World->GetTimerManager().SetTimer(
				ReactionMovementUnlockTimerHandle,
				this,
				&AMassGASPNPCCharacter::HandleReactionMovementUnlockTimerElapsed,
				UnlockDelaySeconds,
				false);
		}
	}
}

void AMassGASPNPCCharacter::UnlockMovementAfterReaction()
{
	if (!bReactionMovementLocked && !bMassMovementSuspendedForReaction)
	{
		return;
	}

	bReactionMovementLocked = false;
	bHoldReactionMovementUntilStateExit = false;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ReactionMovementUnlockTimerHandle);
	}

	if (!bIsDead)
	{
		if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
		{
			MoveComp->SetMovementMode(MOVE_Walking);
		}
	}

	ReleaseMassMovementAfterReaction();
}

void AMassGASPNPCCharacter::HandleReactionMovementUnlockTimerElapsed()
{
	UnlockMovementAfterReaction();
}

bool AMassGASPNPCCharacter::FreezeMassMovementForReaction()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	UMassAgentComponent* AgentComp = MassAgentComponent.Get()
		? MassAgentComponent.Get()
		: FindComponentByClass<UMassAgentComponent>();
	if (!AgentComp)
	{
		return false;
	}

	const FMassEntityHandle Entity = AgentComp->GetEntityHandle();
	if (!Entity.IsSet())
	{
		return false;
	}

	UMassEntitySubsystem* EntitySubsystem = World->GetSubsystem<UMassEntitySubsystem>();
	UZoneGraphSubsystem* ZoneSubsystem = World->GetSubsystem<UZoneGraphSubsystem>();
	if (!EntitySubsystem || !ZoneSubsystem)
	{
		return false;
	}

	FMassEntityManager& EntityManager = EntitySubsystem->GetMutableEntityManager();
	if (EntityManager.IsProcessing() || !EntityManager.IsEntityValid(Entity))
	{
		return false;
	}

	const FMassEntityView EntityView(EntityManager, Entity);
	FMassZoneGraphLaneLocationFragment* LaneLocation = EntityView.GetFragmentDataPtr<FMassZoneGraphLaneLocationFragment>();
	FMassMoveTargetFragment* MoveTarget = EntityView.GetFragmentDataPtr<FMassMoveTargetFragment>();
	FMassZoneGraphShortPathFragment* ShortPath = EntityView.GetFragmentDataPtr<FMassZoneGraphShortPathFragment>();
	FMassZoneGraphCachedLaneFragment* CachedLane = EntityView.GetFragmentDataPtr<FMassZoneGraphCachedLaneFragment>();
	FMassVelocityFragment* Velocity = EntityView.GetFragmentDataPtr<FMassVelocityFragment>();
	FMassDesiredMovementFragment* DesiredMovement = EntityView.GetFragmentDataPtr<FMassDesiredMovementFragment>();
	FMassForceFragment* Force = EntityView.GetFragmentDataPtr<FMassForceFragment>();
	const FMassMovementParameters* MovementParams = EntityView.GetConstSharedFragmentDataPtr<FMassMovementParameters>();

	if (!LaneLocation || !MoveTarget || !ShortPath || !CachedLane || !MovementParams || !LaneLocation->LaneHandle.IsValid())
	{
		return false;
	}

	MoveTarget->CreateNewAction(EMassMovementAction::Stand, *World);
	const bool bStandApplied = UE::MassNavigation::ActivateActionStand(
		*World,
		this,
		Entity,
		*ZoneSubsystem,
		*LaneLocation,
		0.0f,
		*MoveTarget,
		*ShortPath,
		*CachedLane);

	if (Velocity)
	{
		Velocity->Value = FVector::ZeroVector;
	}

	if (DesiredMovement)
	{
		DesiredMovement->DesiredVelocity = FVector::ZeroVector;
		DesiredMovement->DesiredFacing = GetActorQuat();
		DesiredMovement->DesiredMaxSpeedOverride = 0.0f;
	}

	if (Force)
	{
		Force->Value = FVector::ZeroVector;
	}

	bMassMovementSuspendedForReaction = bStandApplied;
	return bStandApplied;
}

void AMassGASPNPCCharacter::ReleaseMassMovementAfterReaction()
{
	if (!bMassMovementSuspendedForReaction)
	{
		return;
	}

	bMassMovementSuspendedForReaction = false;
}

UAnimInstance* AMassGASPNPCCharacter::GetReactionAnimInstance() const
{
	return GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
}

bool AMassGASPNPCCharacter::ShouldUseVisualProfileCrowdAppearance() const
{
	const UNPCVisualProfileDataAsset* VisualProfile = GetResolvedVisualProfile();
	if (!VisualProfile)
	{
		return false;
	}

	if (VisualProfile->UsesModularAppearance())
	{
		return true;
	}

	return VisualProfile->bOverrideMassVisualizationWithAppearance && VisualProfile->HasAnyAppearanceOverride();
}

bool AMassGASPNPCCharacter::ShouldRandomizeCrowdWardrobeBuild() const
{
	if (HasOutfitSetAppearanceConfigured())
	{
		return false;
	}

	if (HasModularAppearanceConfigured())
	{
		return false;
	}

	if (const UNPCVisualProfileDataAsset* VisualProfile = GetResolvedVisualProfile())
	{
		return VisualProfile->UsesCrowdFullRandom() ? bRandomizeCrowdWardrobeOnBuild : false;
	}

	return bRandomizeCrowdWardrobeOnBuild;
}

bool AMassGASPNPCCharacter::HasOutfitSetAppearanceConfigured() const
{
	return ActiveVisualMode == ENPCVisualMode::OutfitSet && GetResolvedOutfitSet() != nullptr;
}

bool AMassGASPNPCCharacter::HasModularAppearanceConfigured() const
{
	const UNPCModularAppearanceDataAsset* ModularAppearanceData = GetModularAppearanceData();
	return ModularAppearanceData && ModularAppearanceData->HasAnyAppearance();
}

UNPCOutfitSetDataAsset* AMassGASPNPCCharacter::GetResolvedOutfitSet() const
{
	return ActiveVisualMode == ENPCVisualMode::OutfitSet ? ActiveOutfitSetAsset.Get() : nullptr;
}

const UNPCVisualProfileDataAsset* AMassGASPNPCCharacter::GetResolvedVisualProfile() const
{
	return ActiveVisualProfileAsset.Get();
}

const UNPCBehaviorProfileDataAsset* AMassGASPNPCCharacter::GetResolvedBehaviorProfile() const
{
	return ActiveBehaviorProfileAsset.Get();
}

const FNPCVisualSpawnSetEntry* AMassGASPNPCCharacter::ResolveVisualSpawnSetEntry() const
{
	return VisualSpawnSetAsset ? VisualSpawnSetAsset->ResolveEntry(GetCrowdWardrobeRandomSeed()) : nullptr;
}

const UNPCModularAppearanceDataAsset* AMassGASPNPCCharacter::GetModularAppearanceData() const
{
	const UNPCVisualProfileDataAsset* VisualProfile = GetResolvedVisualProfile();
	if (!VisualProfile || !VisualProfile->UsesModularAppearance())
	{
		return nullptr;
	}

	return VisualProfile->GetModularAppearanceData();
}

TSubclassOf<UAnimInstance> AMassGASPNPCCharacter::ResolveModularAppearanceAnimClass() const
{
	if (const UNPCModularAppearanceDataAsset* ModularAppearanceData = GetModularAppearanceData())
	{
		if (ModularAppearanceData->AnimClassOverride)
		{
			return ModularAppearanceData->AnimClassOverride;
		}
	}

	return CrowdWardrobeAnimClass;
}

TSubclassOf<UAnimInstance> AMassGASPNPCCharacter::ResolveModularAppearanceHeadAnimClass() const
{
	if (const UNPCModularAppearanceDataAsset* ModularAppearanceData = GetModularAppearanceData())
	{
		if (ModularAppearanceData->HeadAnimClassOverride)
		{
			return ModularAppearanceData->HeadAnimClassOverride;
		}
	}

	return CrowdWardrobeHeadAnimClass;
}

UIKRetargeter* AMassGASPNPCCharacter::ResolveModularAppearanceRetargeter() const
{
	if (const UNPCModularAppearanceDataAsset* ModularAppearanceData = GetModularAppearanceData())
	{
		if (ModularAppearanceData->IKRetargeterOverride)
		{
			return ModularAppearanceData->IKRetargeterOverride;
		}
	}

	return CrowdWardrobeIKRetargeter;
}

void AMassGASPNPCCharacter::BuildCrowdWardrobeFromDefinition(const FCrowdCharacterDefinition& CharacterDefinition)
{
	ClearOutfitSetAppearance();
	ClearModularAppearance();
	CurrentCrowdWardrobeDefinition = CharacterDefinition;

	UpdateCrowdWardrobeMeshes(CurrentCrowdWardrobeDefinition);
	UpdateCrowdWardrobeGrooms(CurrentCrowdWardrobeDefinition);

	if (bApplyCrowdWardrobeMaterials)
	{
		UpdateCrowdWardrobeMaterials(CurrentCrowdWardrobeDefinition);
	}

	UpdateCrowdWardrobeAnimationMode();
	ApplyCrowdWardrobeLODPolicy();
	ApplyCrowdWardrobeRelativeTransform();
	ApplyCrowdWardrobePerformanceDefaults();

	

	bCrowdWardrobeBuilt = true;
	RefreshGASPLinkedLayers(true);
	UpdateCrowdWardrobeVisibilityState();
}

USkeletalMeshComponent* AMassGASPNPCCharacter::GetCrowdWardrobeMeshComponentForSlot(const ECrowdMeshSlots MeshSlot) const
{
	if (MeshSlot == ECrowdMeshSlots::Base)
	{
		return CrowdBaseMeshComponent;
	}

	const uint8 SlotIndex = static_cast<uint8>(MeshSlot) - 1;
	return CrowdWardrobeMeshes.IsValidIndex(SlotIndex) ? CrowdWardrobeMeshes[SlotIndex] : nullptr;
}

void AMassGASPNPCCharacter::ApplyCrowdWardrobeRelativeTransform()
{
	if (!CrowdBaseMeshComponent)
	{
		return;
	}

	CrowdBaseMeshComponent->SetRelativeRotation_Direct(CrowdWardrobeMeshRelativeRotation);
	CrowdBaseMeshComponent->SetRelativeLocation_Direct(CrowdWardrobeMeshRelativeLocation);
}

void AMassGASPNPCCharacter::UpdateCrowdWardrobeMeshes(const FCrowdCharacterDefinition& CharacterDefinition)
{
	const TArray<TSoftObjectPtr<USkeletalMesh>> CharacterMeshes = {
		CharacterDefinition.BodyDefinition.Base,
		UCitySampleCrowdFunctionLibrary::ResolveSkeletalMesh(CharacterDefinition.BodyDefinition.BodyData),
		CharacterDefinition.Head,
		UCitySampleCrowdFunctionLibrary::ResolveSkeletalMesh(CharacterDefinition.OutfitDefinition.TopData),
		UCitySampleCrowdFunctionLibrary::ResolveSkeletalMesh(CharacterDefinition.OutfitDefinition.BottomData),
		UCitySampleCrowdFunctionLibrary::ResolveSkeletalMesh(CharacterDefinition.OutfitDefinition.ShoesData)
	};

	USkeletalMeshComponent* BaseMeshComponent = GetCrowdWardrobeMeshComponentForSlot(ECrowdMeshSlots::Base);

	for (uint8 MeshIdx = 0; MeshIdx < static_cast<uint8>(ECrowdMeshSlots::MAX); ++MeshIdx)
	{
		if (!CharacterMeshes.IsValidIndex(MeshIdx))
		{
			continue;
		}

		const ECrowdMeshSlots MeshSlot = static_cast<ECrowdMeshSlots>(MeshIdx);
		USkeletalMeshComponent* MeshComponent = GetCrowdWardrobeMeshComponentForSlot(MeshSlot);
		if (!MeshComponent)
		{
			continue;
		}

		UpdateCrowdWardrobeSkeletalMesh(MeshComponent, CharacterMeshes[MeshIdx]);

		if (MeshSlot == ECrowdMeshSlots::Base)
		{
			MeshComponent->SetRelativeScale3D(FVector(CharacterDefinition.ScaleFactor));
			MeshComponent->SetLeaderPoseComponent(nullptr);
			continue;
		}

		if (MeshSlot == ECrowdMeshSlots::Head)
		{
			MeshComponent->SetLeaderPoseComponent(nullptr);
			continue;
		}

		MeshComponent->SetLeaderPoseComponent(
			BaseMeshComponent && IsValid(BaseMeshComponent->GetSkeletalMeshAsset()) ? BaseMeshComponent : nullptr);
	}

	if (CrowdAccessoryMeshComponent)
	{
		if (bEnableCrowdWardrobeAccessory)
		{
			CrowdAccessoryMeshComponent->SetStaticMesh(CharacterDefinition.AccessoryDefinition.Mesh.LoadSynchronous());
			CrowdAccessoryMeshComponent->EmptyOverrideMaterials();
			UCitySampleCrowdFunctionLibrary::AttachAccessory(CharacterDefinition, BaseMeshComponent, CrowdAccessoryMeshComponent);
		}
		else
		{
			CrowdAccessoryMeshComponent->SetStaticMesh(nullptr);
			CrowdAccessoryMeshComponent->EmptyOverrideMaterials();
		}
	}
}

void AMassGASPNPCCharacter::UpdateCrowdWardrobeGrooms(const FCrowdCharacterDefinition& CharacterDefinition)
{
	USkeletalMeshComponent* HeadMeshComponent = GetCrowdWardrobeMeshComponentForSlot(ECrowdMeshSlots::Head);

	for (uint8 GroomIdx = 0; GroomIdx < static_cast<uint8>(ECrowdHairSlots::MAX); ++GroomIdx)
	{
		UGroomComponent* GroomComponent = GetCrowdWardrobeGroomComponentForSlot(static_cast<ECrowdHairSlots>(GroomIdx));
		if (!GroomComponent)
		{
			continue;
		}

		const FCrowdHairDefinition* HairDefinition = CharacterDefinition.HairDefinitions.IsValidIndex(GroomIdx)
			? &CharacterDefinition.HairDefinitions[GroomIdx]
			: nullptr;

		if (!bEnableCrowdWardrobeGroom || !HairDefinition)
		{
			GroomComponent->SetGroomAsset(nullptr, nullptr);
			GroomComponent->PhysicsAsset = nullptr;
			continue;
		}

		GroomComponent->SetUseCards(bUseCardsForCrowdWardrobeGroom);
		GroomComponent->SimulationSettings.SimulationSetup.bLocalSimulation = HairDefinition->bLocalSimulation;
		GroomComponent->SimulationSettings.SimulationSetup.LocalBone = HairDefinition->LocalBone;
		GroomComponent->PhysicsAsset = HairDefinition->PhysicsAsset.LoadSynchronous();

		if (HeadMeshComponent)
		{
			// Reattach without a socket name so GroomComponent recalculates its local offset from the head skeleton.
			GroomComponent->AttachToComponent(
				HeadMeshComponent,
				FAttachmentTransformRules(EAttachmentRule::KeepRelative, false),
				NAME_None);
		}

		UGroomAsset* GroomAsset = HairDefinition->Groom.LoadSynchronous();
		UGroomBindingAsset* GroomBindingAsset = bEnableCrowdWardrobeGroomBinding
			? HairDefinition->GroomBinding.LoadSynchronous()
			: nullptr;
		GroomComponent->SetGroomAsset(GroomAsset, GroomBindingAsset);
	}
}

void AMassGASPNPCCharacter::UpdateCrowdWardrobeMaterials(const FCrowdCharacterDefinition& CharacterDefinition) const
{
	static const FName BodyMaterialSlotName(TEXT("lambert1"));
	static const FName BodyParameterName(TEXT("Color_MAIN"));
	static const FName FaceParameterName(TEXT("Color_MAIN"));
	static const FName ChestParameterName(TEXT("Color_CHEST"));

	UCitySampleCrowdFunctionLibrary::SetBodyMaterials(
		CharacterDefinition,
		GetCrowdWardrobeMeshComponentForSlot(ECrowdMeshSlots::Body),
		BodyMaterialSlotName,
		BodyParameterName,
		GetCrowdWardrobeMeshComponentForSlot(ECrowdMeshSlots::Bottom));

	const TArray<FName> HeadMaterialSlots = {
		TEXT("head_shader_shader"),
		TEXT("head_LOD1_shader_shader"),
		TEXT("head_LOD2_shader_shader"),
		TEXT("head_LOD3_shader_shader"),
		TEXT("head_LOD4_shader_shader"),
		TEXT("head_LOD57_shader_shader")
	};

	for (int32 LODIndex = 0; LODIndex < HeadMaterialSlots.Num(); ++LODIndex)
	{
		UCitySampleCrowdFunctionLibrary::SetHeadMaterials(
			CharacterDefinition,
			GetCrowdWardrobeMeshComponentForSlot(ECrowdMeshSlots::Head),
			HeadMaterialSlots[LODIndex],
			FaceParameterName,
			ChestParameterName,
			LODIndex);
	}

	UCitySampleCrowdFunctionLibrary::SetOutfitMaterials(
		CharacterDefinition,
		GetCrowdWardrobeMeshComponentForSlot(ECrowdMeshSlots::Top),
		GetCrowdWardrobeMeshComponentForSlot(ECrowdMeshSlots::Bottom),
		GetCrowdWardrobeMeshComponentForSlot(ECrowdMeshSlots::Shoes),
		CrowdAccessoryMeshComponent);

	UpdateCrowdWardrobeGroomMaterials(CharacterDefinition);
}

void AMassGASPNPCCharacter::UpdateCrowdWardrobeGroomMaterials(const FCrowdCharacterDefinition& CharacterDefinition) const
{
	static const FName MelaninParameterName(TEXT("hairMelanin"));
	static const FName RednessParameterName(TEXT("hairRedness"));
	static const FName RoughnessParameterName(TEXT("HairRoughness"));

	for (uint8 GroomIdx = 0; GroomIdx < static_cast<uint8>(ECrowdHairSlots::MAX); ++GroomIdx)
	{
		if (UGroomComponent* GroomComponent =
			const_cast<AMassGASPNPCCharacter*>(this)->GetCrowdWardrobeGroomComponentForSlot(static_cast<ECrowdHairSlots>(GroomIdx)))
		{
			UCitySampleCrowdFunctionLibrary::SetHairMaterials(
				CharacterDefinition,
				GroomComponent,
				MelaninParameterName,
				RednessParameterName,
				RoughnessParameterName);
		}
	}
}

void AMassGASPNPCCharacter::UpdateCrowdWardrobeAnimationMode()
{
	if (!CrowdBaseMeshComponent)
	{
		return;
	}

	ApplyCrowdWardrobeComponentPerformanceDefaults(CrowdBaseMeshComponent);

	if (CrowdWardrobeAnimClass)
	{
		CrowdBaseMeshComponent->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		CrowdBaseMeshComponent->SetAnimInstanceClass(CrowdWardrobeAnimClass);
		CrowdBaseMeshComponent->InitAnim(true);

		if (UMassGASPCrowdRetargetAnimInstance* RetargetAnimInstance =
			Cast<UMassGASPCrowdRetargetAnimInstance>(CrowdBaseMeshComponent->GetAnimInstance()))
		{
			RetargetAnimInstance->ConfigureRetargeter(CrowdWardrobeIKRetargeter, GetMesh());
		}
	}

	if (USkeletalMeshComponent* HeadMeshComponent = GetCrowdWardrobeMeshComponentForSlot(ECrowdMeshSlots::Head))
	{
		ApplyCrowdFaceAnimationPolicy(HeadMeshComponent);
		ApplyCrowdWardrobeComponentPerformanceDefaults(HeadMeshComponent);

		if (CrowdWardrobeHeadAnimClass)
		{
			HeadMeshComponent->SetAnimationMode(EAnimationMode::AnimationBlueprint);
			HeadMeshComponent->SetAnimInstanceClass(CrowdWardrobeHeadAnimClass);
			HeadMeshComponent->InitAnim(true);

			if (UMassGASPCrowdHeadAnimInstance* HeadAnimInstance =
				Cast<UMassGASPCrowdHeadAnimInstance>(HeadMeshComponent->GetAnimInstance()))
			{
				HeadAnimInstance->SetSourceMeshComponent(CrowdBaseMeshComponent);
			}
		}
	}
}

void AMassGASPNPCCharacter::ApplyCrowdWardrobeLODPolicy() const
{
	const int32 ForcedLOD = bForceHighQualityCrowdHeadLOD ? FMath::Max(0, CrowdHeadForcedLOD) : 0;

	if (CrowdBaseMeshComponent && CrowdBaseMeshComponent->GetSkeletalMeshAsset())
	{
		CrowdBaseMeshComponent->SetForcedLOD(ForcedLOD);
	}

	if (USkeletalMeshComponent* HeadMeshComponent = GetCrowdWardrobeMeshComponentForSlot(ECrowdMeshSlots::Head))
	{
		if (HeadMeshComponent->GetSkeletalMeshAsset())
		{
			HeadMeshComponent->SetForcedLOD(ForcedLOD);
		}

		HeadMeshComponent->bSyncAttachParentLOD = true;
	}
}

void AMassGASPNPCCharacter::UpdateModularAppearanceAnimationMode()
{
	if (!ModularBaseMeshComponent || !ModularBaseMeshComponent->GetSkeletalMeshAsset())
	{
		return;
	}

	ApplyCrowdWardrobeComponentPerformanceDefaults(ModularBaseMeshComponent);

	if (const TSubclassOf<UAnimInstance> ResolvedAnimClass = ResolveModularAppearanceAnimClass())
	{
		ModularBaseMeshComponent->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		ModularBaseMeshComponent->SetAnimInstanceClass(ResolvedAnimClass);
		ModularBaseMeshComponent->InitAnim(true);

		if (UMassGASPCrowdRetargetAnimInstance* RetargetAnimInstance =
			Cast<UMassGASPCrowdRetargetAnimInstance>(ModularBaseMeshComponent->GetAnimInstance()))
		{
			RetargetAnimInstance->ConfigureRetargeter(ResolveModularAppearanceRetargeter(), GetMesh());
		}
	}

	if (!ModularHeadMeshComponent || !ModularHeadMeshComponent->GetSkeletalMeshAsset())
	{
		return;
	}

	ApplyCrowdFaceAnimationPolicy(ModularHeadMeshComponent);
	ApplyCrowdWardrobeComponentPerformanceDefaults(ModularHeadMeshComponent);

	if (const TSubclassOf<UAnimInstance> ResolvedHeadAnimClass = ResolveModularAppearanceHeadAnimClass())
	{
		ModularHeadMeshComponent->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		ModularHeadMeshComponent->SetAnimInstanceClass(ResolvedHeadAnimClass);
		ModularHeadMeshComponent->InitAnim(true);

		if (UMassGASPCrowdHeadAnimInstance* HeadAnimInstance =
			Cast<UMassGASPCrowdHeadAnimInstance>(ModularHeadMeshComponent->GetAnimInstance()))
		{
			HeadAnimInstance->SetSourceMeshComponent(ModularBaseMeshComponent);
		}
	}
}

void AMassGASPNPCCharacter::ApplyCrowdFaceAnimationPolicy(USkeletalMeshComponent* MeshComponent) const
{
	if (!MeshComponent)
	{
		return;
	}

	MeshComponent->SetDisablePostProcessBlueprint(bDisableCrowdFacePostProcessAnimation);
}

void AMassGASPNPCCharacter::ApplyCrowdWardrobeComponentPerformanceDefaults(USkeletalMeshComponent* MeshComponent) const
{
	if (!MeshComponent)
	{
		return;
	}

	MeshComponent->bEnableUpdateRateOptimizations = bUseCrowdWardrobeUpdateRateOptimization;
	MeshComponent->VisibilityBasedAnimTickOption = bUseRenderedOnlyCrowdWardrobeAnimTicks
		? EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered
		: EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
}

void AMassGASPNPCCharacter::ApplyCrowdWardrobePerformanceDefaults() const
{
	ApplyCrowdWardrobeComponentPerformanceDefaults(CrowdBaseMeshComponent);

	for (USkeletalMeshComponent* MeshComponent : CrowdWardrobeMeshes)
	{
		ApplyCrowdWardrobeComponentPerformanceDefaults(MeshComponent);
	}

	ApplyCrowdWardrobeComponentPerformanceDefaults(ModularBaseMeshComponent);
	ApplyCrowdWardrobeComponentPerformanceDefaults(ModularHeadMeshComponent);
	ApplyCrowdWardrobeComponentPerformanceDefaults(ModularTopMeshComponent);
	ApplyCrowdWardrobeComponentPerformanceDefaults(ModularBottomMeshComponent);
	ApplyCrowdWardrobeComponentPerformanceDefaults(ModularShoesMeshComponent);
	ApplyCrowdWardrobeComponentPerformanceDefaults(ModularGlovesMeshComponent);
	ApplyCrowdWardrobeComponentPerformanceDefaults(ModularChestMeshComponent);

	if (OutfitComponent)
	{
		OutfitComponent->ApplySkeletalPerformanceDefaults(
			bUseCrowdWardrobeUpdateRateOptimization,
			bUseRenderedOnlyCrowdWardrobeAnimTicks);
	}
}

void AMassGASPNPCCharacter::RefreshCrowdWardrobePerformanceBudget(const bool bForce)
{
	if (!bUseCrowdWardrobePerformanceBudget)
	{
		if (!bCrowdWardrobeBudgetShadowsEnabled)
		{
			ApplyCrowdWardrobeShadowState(true);
		}
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float CurrentTimeSeconds = World->GetTimeSeconds();
	if (!bForce && CurrentTimeSeconds < NextCrowdWardrobePerformanceBudgetTimeSeconds)
	{
		return;
	}

	NextCrowdWardrobePerformanceBudgetTimeSeconds =
		CurrentTimeSeconds + FMath::Max(0.05f, CrowdWardrobePerformanceBudgetInterval);

	const bool bHasVisibleWardrobeLayer =
		ShouldShowCrowdWardrobe() || ShouldShowOutfitSetAppearance() || ShouldShowModularAppearance();
	if (!bHasVisibleWardrobeLayer)
	{
		return;
	}

	const bool bShouldEnableShadows =
		!bDisableDistantCrowdWardrobeShadows ||
		CrowdWardrobeShadowCullDistance <= KINDA_SMALL_NUMBER ||
		IsAnyLocalViewerWithinDistance(CrowdWardrobeShadowCullDistance);

	if (bForce || bShouldEnableShadows != bCrowdWardrobeBudgetShadowsEnabled)
	{
		ApplyCrowdWardrobeShadowState(bShouldEnableShadows);
	}
}

void AMassGASPNPCCharacter::ApplyCrowdWardrobeShadowState(const bool bEnableShadows)
{
	auto ApplyPrimitiveShadowState = [bEnableShadows](UPrimitiveComponent* Component)
	{
		if (Component && Component->CastShadow != bEnableShadows)
		{
			Component->SetCastShadow(bEnableShadows);
		}
	};

	ApplyPrimitiveShadowState(CrowdBaseMeshComponent);
	for (USkeletalMeshComponent* MeshComponent : CrowdWardrobeMeshes)
	{
		ApplyPrimitiveShadowState(MeshComponent);
	}
	for (UGroomComponent* GroomComponent : CrowdWardrobeGroomComponents)
	{
		ApplyPrimitiveShadowState(GroomComponent);
	}
	ApplyPrimitiveShadowState(CrowdAccessoryMeshComponent);

	ApplyPrimitiveShadowState(ModularBaseMeshComponent);
	ApplyPrimitiveShadowState(ModularHeadMeshComponent);
	ApplyPrimitiveShadowState(ModularTopMeshComponent);
	ApplyPrimitiveShadowState(ModularBottomMeshComponent);
	ApplyPrimitiveShadowState(ModularShoesMeshComponent);
	ApplyPrimitiveShadowState(ModularGlovesMeshComponent);
	ApplyPrimitiveShadowState(ModularChestMeshComponent);
	ApplyPrimitiveShadowState(ModularHeadAccessoryComponent);
	ApplyPrimitiveShadowState(ModularFaceAccessoryComponent);
	ApplyPrimitiveShadowState(ModularBackAccessoryComponent);
	ApplyPrimitiveShadowState(ModularRightHandAccessoryComponent);

	if (OutfitComponent)
	{
		OutfitComponent->SetOutfitCastShadow(bEnableShadows);
	}

	bCrowdWardrobeBudgetShadowsEnabled = bEnableShadows;
}

void AMassGASPNPCCharacter::UpdateCrowdWardrobeVisibilityState()
{
	const bool bRagdollPresentationActive = bVehicleImpactRagdollActive || bDeathRagdollActive;
	const bool bShowWardrobe = !bDeathDespawnSourceHidden && ShouldShowCrowdWardrobe();
	const bool bShowOutfitSetAppearance = !bDeathDespawnSourceHidden && ShouldShowOutfitSetAppearance();
	const bool bShowModularAppearance = !bDeathDespawnSourceHidden && ShouldShowModularAppearance();
	SetCrowdWardrobeRagdollPoseSync(bRagdollPresentationActive && !bDeathDespawnSourceHidden);
	SetCrowdWardrobeVisible(bShowWardrobe);
	SetOutfitSetAppearanceVisible(bShowOutfitSetAppearance);
	SetModularAppearanceVisible(bShowModularAppearance);

	if (USkeletalMeshComponent* GASPDriverMesh = GetMesh())
	{
		const bool bShowGASPDriver =
			!bDeathDespawnSourceHidden &&
			!((bShowWardrobe || bShowOutfitSetAppearance || bShowModularAppearance) && bHideGASPDriverWhenCrowdWardrobeVisible);
		GASPDriverMesh->SetVisibility(bShowGASPDriver, false);
		GASPDriverMesh->SetHiddenInGame(!bShowGASPDriver, false);
	}

	if (bRagdollPresentationActive && !bDeathDespawnSourceHidden)
	{
		auto ForceAlwaysRefreshPose = [](USkeletalMeshComponent* MeshComponent)
		{
			if (MeshComponent)
			{
				MeshComponent->SetComponentTickEnabled(true);
				MeshComponent->bEnableUpdateRateOptimizations = false;
				MeshComponent->VisibilityBasedAnimTickOption =
					EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
			}
		};

		ForceAlwaysRefreshPose(CrowdBaseMeshComponent);
		for (USkeletalMeshComponent* MeshComponent : CrowdWardrobeMeshes)
		{
			ForceAlwaysRefreshPose(MeshComponent);
		}

		ForceAlwaysRefreshPose(ModularBaseMeshComponent);
		ForceAlwaysRefreshPose(ModularHeadMeshComponent);
		ForceAlwaysRefreshPose(ModularTopMeshComponent);
		ForceAlwaysRefreshPose(ModularBottomMeshComponent);
		ForceAlwaysRefreshPose(ModularShoesMeshComponent);
		ForceAlwaysRefreshPose(ModularGlovesMeshComponent);
		ForceAlwaysRefreshPose(ModularChestMeshComponent);
	}

	if (bUseCrowdWardrobe && bCrowdWardrobeBuilt && bRequireCrowdWardrobeAnimClassToShow && !CrowdWardrobeAnimClass)
	{
		
	}

	if (bUseCrowdWardrobe &&
		bCrowdWardrobeBuilt &&
		CrowdWardrobeAnimClass &&
		CrowdWardrobeAnimClass->IsChildOf(UMassGASPCrowdRetargetAnimInstance::StaticClass()) &&
		!CrowdWardrobeIKRetargeter)
	{
		
	}

	RefreshFatalHeadshotVisibilityState();
	RefreshCrowdWardrobePerformanceBudget(true);
}

void AMassGASPNPCCharacter::SetCrowdWardrobeRagdollPoseSync(const bool bEnable)
{
	const ETickingGroup DesiredTickGroup = bEnable ? TG_PostUpdateWork : TG_PrePhysics;

	auto ApplySkeletalPoseSync = [bEnable, DesiredTickGroup](USkeletalMeshComponent* MeshComponent)
	{
		if (!MeshComponent)
		{
			return;
		}

		MeshComponent->SetTickGroup(DesiredTickGroup);

		if (!bEnable)
		{
			return;
		}

		MeshComponent->SetComponentTickEnabled(true);
		MeshComponent->bEnableUpdateRateOptimizations = false;
		MeshComponent->VisibilityBasedAnimTickOption =
			EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	};

	ApplySkeletalPoseSync(CrowdBaseMeshComponent);
	for (USkeletalMeshComponent* MeshComponent : CrowdWardrobeMeshes)
	{
		ApplySkeletalPoseSync(MeshComponent);
	}

	ApplySkeletalPoseSync(ModularBaseMeshComponent);
	ApplySkeletalPoseSync(ModularHeadMeshComponent);
	ApplySkeletalPoseSync(ModularTopMeshComponent);
	ApplySkeletalPoseSync(ModularBottomMeshComponent);
	ApplySkeletalPoseSync(ModularShoesMeshComponent);
	ApplySkeletalPoseSync(ModularGlovesMeshComponent);
	ApplySkeletalPoseSync(ModularChestMeshComponent);

	if (OutfitComponent)
	{
		OutfitComponent->SetForceAlwaysRefreshPose(bEnable);
	}
}

void AMassGASPNPCCharacter::SetOutfitSetAppearanceVisible(const bool bNewVisible)
{
	if (OutfitComponent)
	{
		OutfitComponent->SetOutfitVisible(bNewVisible && ShouldShowOutfitSetAppearance());
	}
}

void AMassGASPNPCCharacter::SetModularAppearanceVisible(const bool bNewVisible)
{
	const bool bVisible = bNewVisible && bModularAppearanceBuilt;

	auto SetSkeletalVisibility = [bVisible](USkeletalMeshComponent* MeshComponent)
	{
		if (!MeshComponent)
		{
			return;
		}

		const bool bShowComponent =
			bVisible &&
			MeshComponent->GetSkeletalMeshAsset() != nullptr &&
			ShouldShowModularAppearanceSlot(MeshComponent);
		MeshComponent->SetVisibility(bShowComponent, true);
		MeshComponent->SetHiddenInGame(!bShowComponent, true);
	};

	auto SetStaticVisibility = [bVisible](UStaticMeshComponent* MeshComponent)
	{
		if (!MeshComponent)
		{
			return;
		}

		const bool bShowComponent = bVisible && MeshComponent->GetStaticMesh() != nullptr;
		MeshComponent->SetVisibility(bShowComponent, true);
		MeshComponent->SetHiddenInGame(!bShowComponent, true);
	};

	SetSkeletalVisibility(ModularBaseMeshComponent);
	SetSkeletalVisibility(ModularHeadMeshComponent);
	SetSkeletalVisibility(ModularTopMeshComponent);
	SetSkeletalVisibility(ModularBottomMeshComponent);
	SetSkeletalVisibility(ModularShoesMeshComponent);
	SetSkeletalVisibility(ModularGlovesMeshComponent);
	SetSkeletalVisibility(ModularChestMeshComponent);
	SetStaticVisibility(ModularHeadAccessoryComponent);
	SetStaticVisibility(ModularFaceAccessoryComponent);
	SetStaticVisibility(ModularBackAccessoryComponent);
	SetStaticVisibility(ModularRightHandAccessoryComponent);
}

void AMassGASPNPCCharacter::SetCrowdWardrobeVisible(const bool bNewVisible)
{
	const bool bVisible = bNewVisible && bUseCrowdWardrobe;

	if (CrowdBaseMeshComponent)
	{
		CrowdBaseMeshComponent->SetVisibility(bVisible, true);
		CrowdBaseMeshComponent->SetHiddenInGame(!bVisible, true);
	}

	for (USkeletalMeshComponent* MeshComponent : CrowdWardrobeMeshes)
	{
		if (MeshComponent)
		{
			MeshComponent->SetVisibility(bVisible, true);
			MeshComponent->SetHiddenInGame(!bVisible, true);
		}
	}

	for (UGroomComponent* GroomComponent : CrowdWardrobeGroomComponents)
	{
		if (GroomComponent)
		{
			const bool bShowGroom = bVisible && bEnableCrowdWardrobeGroom && GroomComponent->GroomAsset != nullptr;
			GroomComponent->SetVisibility(bShowGroom, true);
			GroomComponent->SetHiddenInGame(!bShowGroom, true);
		}
	}

	if (CrowdAccessoryMeshComponent)
	{
		const bool bShowAccessory = bVisible && bEnableCrowdWardrobeAccessory && CrowdAccessoryMeshComponent->GetStaticMesh();
		CrowdAccessoryMeshComponent->SetVisibility(bShowAccessory, true);
		CrowdAccessoryMeshComponent->SetHiddenInGame(!bShowAccessory, true);
	}
}

void AMassGASPNPCCharacter::UpdateCrowdWardrobeSkeletalMesh(
	USkeletalMeshComponent* MeshComponent,
	TSoftObjectPtr<USkeletalMesh> SoftSkeletalMeshPtr) const
{
	if (!MeshComponent)
	{
		return;
	}

	USkeletalMesh* NewMesh = SoftSkeletalMeshPtr.LoadSynchronous();
	if (NewMesh && CrowdCharacterData && CrowdCharacterData->RayTracingMinLOD >= 0)
	{
		NewMesh->SetRayTracingMinLOD(CrowdCharacterData->RayTracingMinLOD);
	}

	MeshComponent->SetSkeletalMesh(NewMesh);
}

bool AMassGASPNPCCharacter::ShouldShowCrowdWardrobe() const
{
	if (!bUseCrowdWardrobe || !bCrowdWardrobeBuilt)
	{
		return false;
	}

	if (HasOutfitSetAppearanceConfigured())
	{
		return false;
	}

	if (const UNPCVisualProfileDataAsset* VisualProfile = GetResolvedVisualProfile())
	{
		if (VisualProfile->UsesModularAppearance())
		{
			return false;
		}
	}

	if (!bRequireCrowdWardrobeAnimClassToShow)
	{
		return true;
	}

	if (!CrowdWardrobeAnimClass)
	{
		return false;
	}

	return !CrowdWardrobeAnimClass->IsChildOf(UMassGASPCrowdRetargetAnimInstance::StaticClass()) ||
		CrowdWardrobeIKRetargeter != nullptr;
}

bool AMassGASPNPCCharacter::ShouldShowOutfitSetAppearance() const
{
	return HasOutfitSetAppearanceConfigured() && OutfitComponent && OutfitComponent->IsOutfitApplied();
}

bool AMassGASPNPCCharacter::ShouldShowModularAppearance() const
{
	if (!bModularAppearanceBuilt)
	{
		return false;
	}

	if (const UNPCVisualProfileDataAsset* VisualProfile = GetResolvedVisualProfile())
	{
		if (!VisualProfile->UsesModularAppearance())
		{
			return false;
		}
	}

	if (!bRequireCrowdWardrobeAnimClassToShow)
	{
		return true;
	}

	const TSubclassOf<UAnimInstance> ResolvedAnimClass = ResolveModularAppearanceAnimClass();
	if (!ResolvedAnimClass)
	{
		return false;
	}

	return !ResolvedAnimClass->IsChildOf(UMassGASPCrowdRetargetAnimInstance::StaticClass()) ||
		ResolveModularAppearanceRetargeter() != nullptr;
}

void AMassGASPNPCCharacter::ApplyModularSkeletalMeshSlot(
	USkeletalMeshComponent* MeshComponent,
	const FNPCResolvedModularSkeletalMeshSlot& ResolvedSlot,
	USceneComponent* AttachParentComponent) const
{
	if (!MeshComponent)
	{
		return;
	}

	USkeletalMesh* ResolvedMesh = ResolvedSlot.Mesh.LoadSynchronous();
	MeshComponent->SetSkeletalMesh(ResolvedMesh);
	if (MeshComponent == ModularHeadMeshComponent)
	{
		ApplyCrowdFaceAnimationPolicy(MeshComponent);
	}
	SetModularAppearanceSlotVisible(MeshComponent, ResolvedSlot.bShowMesh);

	if (AttachParentComponent)
	{
		MeshComponent->AttachToComponent(
			AttachParentComponent,
			FAttachmentTransformRules(EAttachmentRule::KeepRelative, false),
			ResolvedSlot.AttachSocket);
	}

	MeshComponent->SetRelativeLocation(ResolvedSlot.RelativeLocation);
	MeshComponent->SetRelativeRotation(ResolvedSlot.RelativeRotation);
	MeshComponent->SetRelativeScale3D(ResolvedSlot.RelativeScale);
	MeshComponent->SetLeaderPoseComponent(
		ResolvedSlot.bLeaderPoseFromBase ? Cast<USkeletalMeshComponent>(AttachParentComponent) : nullptr);
}

void AMassGASPNPCCharacter::ApplyModularStaticMeshSlot(
	UStaticMeshComponent* MeshComponent,
	const FNPCResolvedModularStaticMeshSlot& ResolvedSlot,
	USceneComponent* AttachParentComponent) const
{
	if (!MeshComponent)
	{
		return;
	}

	MeshComponent->SetStaticMesh(ResolvedSlot.Mesh.LoadSynchronous());

	if (AttachParentComponent)
	{
		MeshComponent->AttachToComponent(
			AttachParentComponent,
			FAttachmentTransformRules(EAttachmentRule::KeepRelative, false),
			ResolvedSlot.AttachSocket);
	}

	MeshComponent->SetRelativeLocation(ResolvedSlot.RelativeLocation);
	MeshComponent->SetRelativeRotation(ResolvedSlot.RelativeRotation);
	MeshComponent->SetRelativeScale3D(ResolvedSlot.RelativeScale);
}

int32 AMassGASPNPCCharacter::GetCrowdWardrobeRandomSeed() const
{
	uint32 Seed = GetTypeHash(GetFName());

	if (MassEntityHandle.IsSet())
	{
		Seed = HashCombine(Seed, GetTypeHash(MassEntityHandle));
	}
	else
	{
		Seed = HashCombine(Seed, GetUniqueID());
	}

	return static_cast<int32>(Seed);
}

UGroomComponent* AMassGASPNPCCharacter::GetCrowdWardrobeGroomComponentForSlot(const ECrowdHairSlots HairSlot) const
{
	const uint8 SlotIndex = static_cast<uint8>(HairSlot);
	return CrowdWardrobeGroomComponents.IsValidIndex(SlotIndex) ? CrowdWardrobeGroomComponents[SlotIndex] : nullptr;
}

void AMassGASPNPCCharacter::RefreshGASPLinkedLayers(const bool bForceLinkedLayers)
{
	const FGASPAnimationStateData StateData = GetGASPAnimationState_Implementation();

	CurrentGait = StateData.Gait;
	CurrentMovementState = StateData.MovementState;
	CurrentMovementMode = StateData.MovementMode;
	ReplicatedAcceleration = StateData.ReplicatedAcceleration;

	const FGameplayTag NewOverlayMode = StateData.OverlayMode;
	if (bForceLinkedLayers || OverlayMode != NewOverlayMode)
	{
		const FGameplayTag OldOverlayMode = OverlayMode;
		OverlayMode = NewOverlayMode;
		LinkGASPAnimInstance(OverlayTable, OldOverlayMode, OverlayMode);
	}

	const FGameplayTag NewPoseMode = StateData.PoseMode;
	if (bForceLinkedLayers || PoseMode != NewPoseMode)
	{
		const FGameplayTag OldPoseMode = PoseMode;
		PoseMode = NewPoseMode;
		
		LinkGASPAnimInstance(PosesTable, OldPoseMode, PoseMode);
	}
}

void AMassGASPNPCCharacter::LinkGASPAnimInstance(const UChooserTable* DataTable, const FGameplayTag OldState, const FGameplayTag NewState)
{
	StateContainer.RemoveTag(OldState);
	StateContainer.AddLeafTag(NewState);

	USkeletalMeshComponent* MeshComponent = GetMesh();
	if (!MeshComponent)
	{
		return;
	}

	TSubclassOf<UAnimInstance> LinkedAnimLayerClass = nullptr;
	if (DataTable == OverlayTable)
	{
		LinkedAnimLayerClass = ResolveOverlayLinkedAnimLayerClass(NewState);
	}
	else if (DataTable == PosesTable)
	{
		LinkedAnimLayerClass = ResolvePoseLinkedAnimLayerClass(NewState);
	}
	else
	{
		
		return;
	}

	if (!LinkedAnimLayerClass)
	{
		
		return;
	}

	if (MeshComponent->GetAnimInstance())
	{
		MeshComponent->LinkAnimClassLayers(LinkedAnimLayerClass);

		if (DataTable == PosesTable)
		{
			
		}
	}
	else if (DataTable == PosesTable)
	{
		
	}
}

bool AMassGASPNPCCharacter::TryGetMassEntityManager(FMassEntityManager*& OutEntityManager) const
{
	OutEntityManager = nullptr;

	FMassEntityHandle EntityHandle = MassEntityHandle;
	if (!EntityHandle.IsSet() && MassAgentComponent)
	{
		EntityHandle = MassAgentComponent->GetEntityHandle();
		if (EntityHandle.IsSet())
		{
			const_cast<AMassGASPNPCCharacter*>(this)->MassEntityHandle = EntityHandle;
		}
	}

	if (!EntityHandle.IsSet())
	{
		return false;
	}

	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	UMassEntitySubsystem* EntitySubsystem = World->GetSubsystem<UMassEntitySubsystem>();
	if (!EntitySubsystem)
	{
		return false;
	}

	FMassEntityManager& EntityManager = EntitySubsystem->GetMutableEntityManager();
	if (!EntityManager.IsEntityValid(EntityHandle))
	{
		return false;
	}

	OutEntityManager = &EntityManager;
	return true;
}

void AMassGASPNPCCharacter::RefreshCachedMassBehaviorState()
{
	const ENPCMassBehaviorState PreviousState = CachedMassBehaviorState;
	const ECrowdResolvedReaction PreviousDesiredReaction = CachedMassDesiredReaction;
	ENPCMassBehaviorState NewState = bIsDead ? ENPCMassBehaviorState::Dead : ENPCMassBehaviorState::Idle;
	bool bNewFlee = false;
	bool bNewDead = bIsDead;
	bool bNewSurrender = false;
	ECrowdResolvedReaction NewDesiredReaction = ECrowdResolvedReaction::None;
	FVector NewThreatLocation = FVector::ZeroVector;
	bool bHasNewThreatLocation = false;

	FMassEntityManager* EntityManager = nullptr;
	if (TryGetMassEntityManager(EntityManager))
	{
		if (const FNPCMassStateFragment* StateFragment = EntityManager->GetFragmentDataPtr<FNPCMassStateFragment>(MassEntityHandle))
		{
			NewState = StateFragment->CurrentState;
			bNewFlee = StateFragment->CurrentState == ENPCMassBehaviorState::Flee;
			bNewDead = bNewDead || StateFragment->CurrentState == ENPCMassBehaviorState::Dead;
			bNewSurrender = StateFragment->CurrentState == ENPCMassBehaviorState::Surrender;
		}

		if (const FNPCMassThreatFragment* ThreatFragment = EntityManager->GetFragmentDataPtr<FNPCMassThreatFragment>(MassEntityHandle))
		{
			if (ThreatFragment->bThreatActive || ThreatFragment->ActiveStimulus != ENPCThreatStimulusType::None)
			{
				if (!ThreatFragment->LastKnownThreatLocation.IsNearlyZero())
				{
					NewThreatLocation = ThreatFragment->LastKnownThreatLocation;
					bHasNewThreatLocation = true;
				}
				else if (ThreatFragment->SourceActor.IsValid())
				{
					NewThreatLocation = ThreatFragment->SourceActor->GetActorLocation();
					bHasNewThreatLocation = true;
				}
			}
		}

		if (const FCrowdReactionFragment* ReactionFragment = EntityManager->GetFragmentDataPtr<FCrowdReactionFragment>(MassEntityHandle))
		{
			NewDesiredReaction = ReactionFragment->DesiredReaction;
			if (!ReactionFragment->ThreatLocation.IsNearlyZero())
			{
				NewThreatLocation = ReactionFragment->ThreatLocation;
				bHasNewThreatLocation = true;
			}
		}
	}

	if (bNewDead)
	{
		NewState = ENPCMassBehaviorState::Dead;
		NewDesiredReaction = ECrowdResolvedReaction::None;
	}

	bCachedMassStateFlee = bNewFlee;
	bCachedMassStateDead = bNewDead;
	bCachedMassStateSurrender = bNewSurrender;
	CachedMassBehaviorState = NewState;
	CachedMassDesiredReaction = NewDesiredReaction;
	CachedMassThreatLocation = NewThreatLocation;
	bHasCachedMassThreatLocation = bHasNewThreatLocation;

	if (PreviousState != CachedMassBehaviorState || PreviousDesiredReaction != CachedMassDesiredReaction)
	{
		HandleReactionAnimationStateChanged(
			PreviousState,
			CachedMassBehaviorState,
			PreviousDesiredReaction,
			CachedMassDesiredReaction);
	}
}

void AMassGASPNPCCharacter::ReportThreatStimulus(
	const ENPCThreatStimulusType StimulusType,
	FVector Location,
	AActor* SourceActor,
	const float Strength)
{
	if (StimulusType == ENPCThreatStimulusType::None || bIsDead)
	{
		return;
	}

	if (TrySpawnConfiguredCombatReplacementForThreat(StimulusType, SourceActor))
	{
		return;
	}

	FMassEntityManager* EntityManager = nullptr;
	if (!TryGetMassEntityManager(EntityManager))
	{
		return;
	}

	FNPCMassStateFragment* CoreState = EntityManager->GetFragmentDataPtr<FNPCMassStateFragment>(MassEntityHandle);
	FNPCMassThreatFragment* CoreThreat = EntityManager->GetFragmentDataPtr<FNPCMassThreatFragment>(MassEntityHandle);
	FNPCMassDecisionFragment* CoreDecision = EntityManager->GetFragmentDataPtr<FNPCMassDecisionFragment>(MassEntityHandle);
	const FMassEntityView EntityView(*EntityManager, MassEntityHandle);
	const FNPCMassBehaviorParameters* CoreParams = EntityView.GetConstSharedFragmentDataPtr<FNPCMassBehaviorParameters>();
	if (!CoreState || !CoreThreat || !CoreDecision || !CoreParams)
	{
		return;
	}

	UWorld* World = GetWorld();
	const float Now = World ? World->GetTimeSeconds() : 0.0f;
	const float PreviousFear = CoreThreat->CurrentFear;
	const ENPCMassThreatResponseMode ResponseMode = NPCMassBehavior::GetThreatResponseForStimulus(*CoreParams, StimulusType);
	if (ResponseMode == ENPCMassThreatResponseMode::Ignore)
	{
		return;
	}

	if (NPCMassBehavior::WantsImmediateFlee(*CoreParams, StimulusType))
	{
		const bool bHadReactionBlock =
			bPendingBackAwayThreatFacing ||
			bReactionMovementLocked ||
			bMassMovementSuspendedForReaction ||
			IsValid(ActiveReactionMontage);
		if (bHadReactionBlock)
		{
			ClearPendingBackAwayThreatFacing();
			StopActiveReactionAnimation(0.06f);
			UnlockMovementAfterReaction();
		}
	}

	const float FearImpulse = GetFearImpulseForStimulus(*CoreParams, StimulusType, Strength);
	const float MaxFear = FMath::Max(CoreParams->MinimumFear, CoreParams->MaximumFear);

	CoreThreat->ActiveStimulus = StimulusType;
	CoreThreat->SourceActor = SourceActor;
	CoreThreat->LastKnownThreatLocation = Location;
	CoreThreat->StimulusStrength = FMath::Max(0.0f, Strength);
	CoreThreat->PendingFear = FearImpulse;
	CoreThreat->CurrentFear = FMath::Clamp(PreviousFear + FearImpulse, CoreParams->MinimumFear, MaxFear);
	CoreThreat->LastStimulusTime = Now;
	CoreThreat->LastFearUpdateTime = Now;
	CoreThreat->bThreatActive = true;

	CoreDecision->SerialNumber += 1;
	CoreDecision->NextDecisionAllowedTime = Now;

	if (CoreState->CurrentState != ENPCMassBehaviorState::Dead)
	{
		CoreState->LastReason = GetDecisionReasonFromStimulus(StimulusType);
	}
	SignalStateTreeDecisionTick(*this, *EntityManager, MassEntityHandle, *UEnum::GetValueAsString(StimulusType));
}

bool AMassGASPNPCCharacter::ClearThreatStimulus(
	const ENPCThreatStimulusType StimulusType,
	AActor* SourceActor,
	FVector Location)
{
	FMassEntityManager* EntityManager = nullptr;
	if (!TryGetMassEntityManager(EntityManager))
	{
		return false;
	}

	FNPCMassThreatFragment* CoreThreat = EntityManager->GetFragmentDataPtr<FNPCMassThreatFragment>(MassEntityHandle);
	FNPCMassDecisionFragment* CoreDecision = EntityManager->GetFragmentDataPtr<FNPCMassDecisionFragment>(MassEntityHandle);
	FCrowdReactionFragment* Reaction = EntityManager->GetFragmentDataPtr<FCrowdReactionFragment>(MassEntityHandle);
	const FMassEntityView EntityView(*EntityManager, MassEntityHandle);
	const FNPCMassBehaviorParameters* CoreParams = EntityView.GetConstSharedFragmentDataPtr<FNPCMassBehaviorParameters>();
	if (!CoreThreat || !CoreDecision || !CoreParams)
	{
		return false;
	}

	const bool bStimulusMatches = StimulusType == ENPCThreatStimulusType::None || CoreThreat->ActiveStimulus == StimulusType;
	const bool bSourceMatches = SourceActor == nullptr || !CoreThreat->SourceActor.IsValid() || CoreThreat->SourceActor.Get() == SourceActor;
	if (!CoreThreat->bThreatActive || !bStimulusMatches || !bSourceMatches)
	{
		return false;
	}

	UWorld* World = GetWorld();
	const float Now = World ? World->GetTimeSeconds() : 0.0f;
	const float PreviousFear = CoreThreat->CurrentFear;

	CoreThreat->ActiveStimulus = ENPCThreatStimulusType::None;
	CoreThreat->SourceActor.Reset();
	CoreThreat->LastKnownThreatLocation = Location;
	CoreThreat->StimulusStrength = 0.0f;
	CoreThreat->CurrentFear = CoreParams->MinimumFear;
	CoreThreat->PendingFear = 0.0f;
	CoreThreat->LastStimulusTime = -1.0f;
	CoreThreat->LastFearUpdateTime = Now;
	CoreThreat->bThreatActive = false;
	CoreThreat->AlertHandledDecisionSerial = 0;

	if (Reaction)
	{
		ResetCrowdReactionRequestState(*Reaction);
	}

	CoreDecision->SerialNumber += 1;
	CoreDecision->NextDecisionAllowedTime = Now;
	CoreDecision->LastDecisionTime = Now;

	SignalStateTreeDecisionTick(*this, *EntityManager, MassEntityHandle, TEXT("ThreatCleared"));
	return true;
}

bool AMassGASPNPCCharacter::ShouldSpawnCombatReplacementForThreat(
	const ENPCThreatStimulusType StimulusType,
	AActor* SourceActor) const
{
	if (!MassEntityHandle.IsSet())
	{
		return false;
	}

	if (IsHidden() || !IsActorTickEnabled())
	{
		return false;
	}

	if (bCombatReplacementSpawned || IsValid(SpawnedCombatReplacement.Get()) || bIsDead || !bCanUseWeapons)
	{
		return false;
	}

	if (!IsValid(SourceActor) || SourceActor == this)
	{
		return false;
	}

	if (!IsPlayerControlledThreatSource(this, SourceActor))
	{
		return false;
	}

	switch (StimulusType)
	{
	case ENPCThreatStimulusType::WeaponDrawn:
	case ENPCThreatStimulusType::Gunshot:
	case ENPCThreatStimulusType::DamageTaken:
		break;

	default:
		return false;
	}

	const UNPCBehaviorProfileDataAsset* BehaviorProfile = GetResolvedBehaviorProfile();
	return BehaviorProfile &&
		BehaviorProfile->bCanUseWeapons &&
		BehaviorProfile->CombatReplacementClass != nullptr;
}

ACombatNPCCharacter* AMassGASPNPCCharacter::TrySpawnConfiguredCombatReplacementForThreat(
	const ENPCThreatStimulusType StimulusType,
	AActor* SourceActor)
{
	if (!ShouldSpawnCombatReplacementForThreat(StimulusType, SourceActor))
	{
		return nullptr;
	}

	if (StimulusType == ENPCThreatStimulusType::WeaponDrawn)
	{
		const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
		const float StandDownSeconds = CrimeSettings
			? FMath::Max(0.0f, CrimeSettings->CombatWeaponDrawnStandDownSeconds)
			: 6.0f;
		return SpawnConfiguredCombatReplacement(SourceActor, true, false, true, StandDownSeconds);
	}

	return SpawnConfiguredCombatReplacement(SourceActor, true, true, false, 0.0f);
}

void AMassGASPNPCCharacter::ResolveMassMovementSample(FVector& OutVelocity, FVector& OutAcceleration) const
{
	OutVelocity = FVector::ZeroVector;
	OutAcceleration = FVector::ZeroVector;

	FMassEntityManager* EntityManager = nullptr;
	if (TryGetMassEntityManager(EntityManager))
	{
		if (const FMassVelocityFragment* MassVelocity = EntityManager->GetFragmentDataPtr<FMassVelocityFragment>(MassEntityHandle))
		{
			OutVelocity = MassVelocity->Value;
		}

		if (OutVelocity.IsNearlyZero())
		{
			if (const FMassDesiredMovementFragment* DesiredMovement = EntityManager->GetFragmentDataPtr<FMassDesiredMovementFragment>(MassEntityHandle))
			{
				OutVelocity = DesiredMovement->DesiredVelocity;
			}
		}

		if (const FMassDesiredMovementFragment* DesiredMovement = EntityManager->GetFragmentDataPtr<FMassDesiredMovementFragment>(MassEntityHandle))
		{
			OutAcceleration = DesiredMovement->DesiredVelocity - OutVelocity;
		}
		else if (const FMassForceFragment* Force = EntityManager->GetFragmentDataPtr<FMassForceFragment>(MassEntityHandle))
		{
			OutAcceleration = Force->Value;
		}
	}

	if (OutVelocity.IsNearlyZero())
	{
		if (const UCharacterMovementComponent* MoveComp = GetCharacterMovement())
		{
			OutVelocity = MoveComp->Velocity;
			OutAcceleration = MoveComp->GetCurrentAcceleration();
		}
		else
		{
			OutVelocity = GetVelocity();
		}
	}
}

void AMassGASPNPCCharacter::RefreshGASPAnimationDrivingState(const float DeltaSeconds)
{
	RefreshCachedMassBehaviorState();

	FVector SampleVelocity = FVector::ZeroVector;
	FVector SampleAcceleration = FVector::ZeroVector;
	ResolveMassMovementSample(SampleVelocity, SampleAcceleration);

	FTransform AnimationActorTransform = GetActorTransform();
	BuildGASPAnimationDrivingState(DeltaSeconds, SampleVelocity, SampleAcceleration, AnimationActorTransform);

	CachedGASPVelocity = SampleVelocity;
	CachedGASPAcceleration = SampleAcceleration;
	CachedGASPActorTransform = AnimationActorTransform;
	bHasCachedGASPDrivingState = true;

	SyncCharacterMovementVelocity(CachedGASPVelocity);
}

void AMassGASPNPCCharacter::BuildGASPAnimationDrivingState(
	const float DeltaSeconds,
	FVector& InOutVelocity,
	FVector& InOutAcceleration,
	FTransform& OutActorTransform)
{
	const float Speed2D = InOutVelocity.Size2D();
	FRotator TargetFacingRotation = GetActorRotation();
	const bool bForceThreatFacing =
		bPendingBackAwayThreatFacing ||
		(ActiveReactionMontage && ActiveReactionResolvedReaction == ECrowdResolvedReaction::BackAway && bUseRootMotionForBackAwayReaction);

	if (bForceThreatFacing)
	{
		FRotator ThreatFacingRotation = FRotator::ZeroRotator;
		if (TryResolveThreatFacingRotation(ThreatFacingRotation))
		{
			TargetFacingRotation = ThreatFacingRotation;
		}
	}
	else if (Speed2D > AnimationFacingMinSpeed)
	{
		TargetFacingRotation = InOutVelocity.ToOrientationRotator();
		TargetFacingRotation.Pitch = 0.0f;
		TargetFacingRotation.Roll = 0.0f;
	}

	if (!bHasCachedGASPFacingRotation || AnimationFacingInterpSpeed <= 0.0f || DeltaSeconds <= 0.0f)
	{
		CachedGASPFacingRotation = TargetFacingRotation;
	}
	else
	{
		CachedGASPFacingRotation = FMath::RInterpTo(
			CachedGASPFacingRotation,
			TargetFacingRotation,
			DeltaSeconds,
			AnimationFacingInterpSpeed);
	}
	bHasCachedGASPFacingRotation = true;

	if (bOverrideGASPActorTransformFromMovement)
	{
		OutActorTransform.SetRotation(CachedGASPFacingRotation.Quaternion());
	}

	if (!bForceThreatFacing && bProjectVelocityToGASPFacing && Speed2D > AnimationFacingMinSpeed)
	{
		FVector FacingForward = OutActorTransform.GetRotation().GetForwardVector();
		FacingForward.Z = 0.0f;
		FacingForward.Normalize();

		if (!FacingForward.IsNearlyZero())
		{
			const float VelocityZ = InOutVelocity.Z;
			const float AccelerationZ = InOutAcceleration.Z;
			const float AccelerationSize2D = InOutAcceleration.Size2D();

			InOutVelocity = FacingForward * Speed2D;
			InOutVelocity.Z = VelocityZ;

			if (AccelerationSize2D > KINDA_SMALL_NUMBER)
			{
				InOutAcceleration = FacingForward * AccelerationSize2D;
				InOutAcceleration.Z = AccelerationZ;
			}
		}
	}
}

void AMassGASPNPCCharacter::RefreshCrowdPassReactState(const float DeltaSeconds)
{
	if (!bEnableCrowdPassReact || !ShouldEvaluateCrowdPassReact())
	{
		ResetCrowdPassReactState();
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		ResetCrowdPassReactState();
		return;
	}

	const float EffectiveDeltaSeconds = FMath::Max(0.0f, DeltaSeconds);
	const float ActivationDistance = FMath::Max(0.0f, CrowdPassReactActivationDistance);
	const float ReleaseDistance = FMath::Max(ActivationDistance, CrowdPassReactReleaseDistance);
	const float SideThreshold = FMath::Clamp(CrowdPassReactMinSideDot, 0.0f, 0.99f);
	const float MinBlendMagnitude = FMath::Clamp(CrowdPassReactMinBlendMagnitude, 0.0f, 1.0f);
	const float CurrentTime = World->GetTimeSeconds();

	float TargetAlpha = 0.0f;
	float TargetSide = 0.0f;

	if (const APawn* PlayerPawn = ResolveCrowdPassReactTargetPawn())
	{
		FVector ToPlayer = PlayerPawn->GetActorLocation() - GetActorLocation();
		ToPlayer.Z = 0.0f;

		const float Distance2D = ToPlayer.Size();
		if (Distance2D > KINDA_SMALL_NUMBER && Distance2D <= ReleaseDistance)
		{
			const FVector DirectionToPlayer = ToPlayer / Distance2D;

			FTransform FacingTransform = bHasCachedGASPDrivingState ? CachedGASPActorTransform : GetActorTransform();
			FVector FacingForward = FacingTransform.GetRotation().GetForwardVector();
			FacingForward.Z = 0.0f;
			if (!FacingForward.Normalize())
			{
				FacingForward = GetActorForwardVector().GetSafeNormal2D();
			}

			FVector FacingRight = FacingTransform.GetRotation().GetRightVector();
			FacingRight.Z = 0.0f;
			if (!FacingRight.Normalize())
			{
				FacingRight = GetActorRightVector().GetSafeNormal2D();
			}

			const float SideDot = FVector::DotProduct(FacingRight, DirectionToPlayer);
			const float ForwardDot = FVector::DotProduct(FacingForward, DirectionToPlayer);

			FVector NPCVelocity2D = CachedGASPVelocity;
			NPCVelocity2D.Z = 0.0f;

			FVector PlayerVelocity2D = PlayerPawn->GetVelocity();
			PlayerVelocity2D.Z = 0.0f;

			const float MotionSpeed2D = FMath::Max(NPCVelocity2D.Size(), PlayerVelocity2D.Size());
			const bool bShouldTrigger =
				Distance2D <= ActivationDistance &&
				MotionSpeed2D >= CrowdPassReactMinMotionSpeed &&
				FMath::Abs(SideDot) >= SideThreshold &&
				FMath::Abs(ForwardDot) <= CrowdPassReactMaxForwardDot;

			if (bShouldTrigger)
			{
				CrowdPassReactHoldUntilTime = CurrentTime + CrowdPassReactHoldSeconds;

				const float SideMagnitude = SideThreshold < 0.999f
					? FMath::GetMappedRangeValueClamped(
						FVector2D(SideThreshold, 1.0f),
						FVector2D(MinBlendMagnitude, 1.0f),
						FMath::Abs(SideDot))
					: 1.0f;

				float DesiredSide = FMath::Sign(SideDot) * SideMagnitude;
				if (bInvertCrowdPassReactSide)
				{
					DesiredSide *= -1.0f;
				}

				// Lock the first valid side until the pass finishes so the blendspace does not flip on center-cross.
				if (FMath::IsNearlyZero(CrowdPassReactLockedSide) ||
					FMath::Sign(CrowdPassReactLockedSide) == FMath::Sign(DesiredSide) ||
					CrowdPassReactAlpha <= 0.05f)
				{
					CrowdPassReactLockedSide = DesiredSide;
				}
			}

			const bool bHoldActive =
				CrowdPassReactHoldUntilTime > CurrentTime &&
				!FMath::IsNearlyZero(CrowdPassReactLockedSide);

			if (bShouldTrigger || bHoldActive)
			{
				TargetAlpha = 1.0f;
				TargetSide = CrowdPassReactLockedSide;
			}
		}
		else
		{
			CrowdPassReactHoldUntilTime = -1000.0f;
		}
	}
	else
	{
		CrowdPassReactHoldUntilTime = -1000.0f;
	}

	if (EffectiveDeltaSeconds > 0.0f)
	{
		CrowdPassReactAlpha = CrowdPassReactAlphaInterpSpeed > 0.0f
			? FMath::FInterpTo(
				CrowdPassReactAlpha,
				TargetAlpha,
				EffectiveDeltaSeconds,
				CrowdPassReactAlphaInterpSpeed)
			: TargetAlpha;
		CrowdPassReactSide = CrowdPassReactSideInterpSpeed > 0.0f
			? FMath::FInterpTo(
				CrowdPassReactSide,
				TargetSide,
				EffectiveDeltaSeconds,
				CrowdPassReactSideInterpSpeed)
			: TargetSide;
	}
	else
	{
		CrowdPassReactAlpha = TargetAlpha;
		CrowdPassReactSide = TargetSide;
	}

	bCrowdPassReactActive = CrowdPassReactAlpha > 0.01f;
	if (!bCrowdPassReactActive && TargetAlpha <= 0.0f)
	{
		CrowdPassReactAlpha = 0.0f;
		CrowdPassReactSide = 0.0f;
		CrowdPassReactHoldUntilTime = -1000.0f;
		CrowdPassReactLockedSide = 0.0f;
	}
}

void AMassGASPNPCCharacter::ResetCrowdPassReactState()
{
	bCrowdPassReactActive = false;
	CrowdPassReactAlpha = 0.0f;
	CrowdPassReactSide = 0.0f;
	CrowdPassReactHoldUntilTime = -1000.0f;
	CrowdPassReactLockedSide = 0.0f;
}

bool AMassGASPNPCCharacter::ShouldEvaluateCrowdPassReact() const
{
	if (bIsDead || bDeathRagdollActive || bCachedMassStateDead || bCachedMassStateFlee || bCachedMassStateSurrender)
	{
		return false;
	}

	if (ActiveReactionMontage || bPendingBackAwayThreatFacing || bMassMovementSuspendedForReaction)
	{
		return false;
	}

	const UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	return MoveComp && MoveComp->MovementMode != MOVE_None;
}

APawn* AMassGASPNPCCharacter::ResolveCrowdPassReactTargetPawn() const
{
	return UGameplayStatics::GetPlayerPawn(this, 0);
}

void AMassGASPNPCCharacter::SyncCharacterMovementVelocity(const FVector& SampleVelocity) const
{
	if (!bSyncCharacterMovementVelocityForGASP)
	{
		return;
	}

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->Velocity = SampleVelocity;
	}
}

void AMassGASPNPCCharacter::ApplyInjuredMovementState()
{
	const bool bUseInjuredMovement = bIsInjured && !bIsDead;
	const float TargetMaxSpeed = FMath::Max(0.0f, bUseInjuredMovement ? InjuredMaxWalkSpeed : HealthyMaxWalkSpeed);
	const float TargetMaxAcceleration = FMath::Max(0.0f, bUseInjuredMovement ? InjuredMaxAcceleration : HealthyMaxAcceleration);

	auto ClampVelocity2D = [TargetMaxSpeed](FVector& Velocity)
	{
		if (TargetMaxSpeed <= KINDA_SMALL_NUMBER)
		{
			Velocity.X = 0.0f;
			Velocity.Y = 0.0f;
			return;
		}

		const float Speed2D = Velocity.Size2D();
		if (Speed2D > TargetMaxSpeed)
		{
			const float Z = Velocity.Z;
			Velocity = Velocity.GetClampedToMaxSize2D(TargetMaxSpeed);
			Velocity.Z = Z;
		}
	};

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->MaxWalkSpeed = TargetMaxSpeed;
		MoveComp->MaxAcceleration = TargetMaxAcceleration;
		if (bUseInjuredMovement)
		{
			ClampVelocity2D(MoveComp->Velocity);
		}
	}

	FMassEntityManager* EntityManager = nullptr;
	if (!TryGetMassEntityManager(EntityManager))
	{
		return;
	}

	if (FMassDesiredMovementFragment* DesiredMovement = EntityManager->GetFragmentDataPtr<FMassDesiredMovementFragment>(MassEntityHandle))
	{
		if (bUseInjuredMovement)
		{
			DesiredMovement->DesiredMaxSpeedOverride = TargetMaxSpeed;
			ClampVelocity2D(DesiredMovement->DesiredVelocity);
			bInjuredMovementCapApplied = true;
		}
		else if (bInjuredMovementCapApplied)
		{
			DesiredMovement->DesiredMaxSpeedOverride = FLT_MAX;
		}
	}

	if (bUseInjuredMovement)
	{
		if (FMassVelocityFragment* MassVelocity = EntityManager->GetFragmentDataPtr<FMassVelocityFragment>(MassEntityHandle))
		{
			ClampVelocity2D(MassVelocity->Value);
		}
	}
	else if (bInjuredMovementCapApplied)
	{
		bInjuredMovementCapApplied = false;
	}
}

void AMassGASPNPCCharacter::RefreshInjuredBloodVFX()
{
	if (!ShouldRunInjuredBloodVFX())
	{
		StopInjuredBloodVFX(true);
		return;
	}

	if (!IsValid(InjuredBloodVFXComponent))
	{
		InjuredBloodVFXComponent = nullptr;
		StartInjuredBloodVFX();
	}

	if (InjuredBloodVFXComponent)
	{
		InjuredBloodVFXComponent->SetVariableVec3(TEXT("User.Velocity"), GetVelocity());
	}
}

bool AMassGASPNPCCharacter::ShouldRunInjuredBloodVFX() const
{
	if (GetNetMode() == NM_DedicatedServer || !bIsInjured || bIsDead || !InjuredBloodVFX || IsActorBeingDestroyed())
	{
		return false;
	}

	if (InjuredBloodVFXCullDistance <= KINDA_SMALL_NUMBER)
	{
		return true;
	}

	const float RequiredDistance = InjuredBloodVFXComponent
		? InjuredBloodVFXCullDistance
		: InjuredBloodVFXCullDistance * 0.85f;
	return IsAnyLocalViewerWithinDistance(RequiredDistance);
}

bool AMassGASPNPCCharacter::IsAnyLocalViewerWithinDistance(const float Distance) const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const float DistanceSq = FMath::Square(Distance);
	const FVector ActorLocation = GetActorLocation();
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PlayerController = It->Get();
		if (!PlayerController)
		{
			continue;
		}

		FVector ViewLocation = FVector::ZeroVector;
		FRotator ViewRotation = FRotator::ZeroRotator;
		PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);
		if (FVector::DistSquared(ViewLocation, ActorLocation) <= DistanceSq)
		{
			return true;
		}

		if (const AActor* ViewTarget = PlayerController->GetViewTarget())
		{
			if (FVector::DistSquared(ViewTarget->GetActorLocation(), ActorLocation) <= DistanceSq)
			{
				return true;
			}
		}
	}

	return false;
}

void AMassGASPNPCCharacter::StartInjuredBloodVFX()
{
	if (!InjuredBloodVFX || InjuredBloodVFXComponent)
	{
		return;
	}

	USkeletalMeshComponent* AttachMesh = ShouldShowCrowdWardrobe() && CrowdBaseMeshComponent && CrowdBaseMeshComponent->IsVisible()
		? CrowdBaseMeshComponent.Get()
		: GetMesh();
	USceneComponent* AttachComponent = AttachMesh ? Cast<USceneComponent>(AttachMesh) : GetRootComponent();
	if (!AttachComponent)
	{
		return;
	}

	const FName AttachSocket = AttachMesh ? InjuredBloodVFXAttachSocket : NAME_None;
	UNiagaraComponent* SpawnedComponent = UNiagaraFunctionLibrary::SpawnSystemAttached(
		InjuredBloodVFX,
		AttachComponent,
		AttachSocket,
		InjuredBloodVFXRelativeLocation,
		InjuredBloodVFXRelativeRotation,
		EAttachLocation::KeepRelativeOffset,
		false,
		true,
		ENCPoolMethod::None,
		true);

	if (!SpawnedComponent)
	{
		return;
	}

	SpawnedComponent->SetAutoDestroy(false);
	SpawnedComponent->SetVariableVec3(TEXT("User.Velocity"), GetVelocity());
	InjuredBloodVFXComponent = SpawnedComponent;
}

void AMassGASPNPCCharacter::StopInjuredBloodVFX(const bool bImmediate)
{
	UNiagaraComponent* LocalComponent = InjuredBloodVFXComponent;
	InjuredBloodVFXComponent = nullptr;

	if (!LocalComponent)
	{
		return;
	}

	if (bImmediate)
	{
		LocalComponent->DeactivateImmediate();
		LocalComponent->DestroyComponent();
		return;
	}

	LocalComponent->SetAutoDestroy(true);
	LocalComponent->Deactivate();
}

bool AMassGASPNPCCharacter::IsHeadshotDamageEvent(const FDamageEvent& DamageEvent) const
{
	auto LogHeadshotDecision =
		[&](const TCHAR* Reason,
			bool bResult,
			const UPrimitiveComponent* HitComponent,
			const FName BoneName,
			const FVector& ImpactPoint,
			const FVector& HeadCenter,
			float HeadRadius,
			bool bBoneMatch,
			bool bHitHeadComponent,
			bool bSupportsPreciseHeadshotCheck)
		{
			if (!bDebugHeadshotDetection)
			{
				return;
			}

			const float DistanceToHead = (!ImpactPoint.IsNearlyZero() && !HeadCenter.IsNearlyZero())
				? FVector::Dist(ImpactPoint, HeadCenter)
				: -1.0f;
			const float ZOffsetFromHead = (!ImpactPoint.IsNearlyZero() && !HeadCenter.IsNearlyZero())
				? ImpactPoint.Z - HeadCenter.Z
				: 0.0f;

			
		};

	if (!DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		LogHeadshotDecision(TEXT("non_point_damage"), false, nullptr, NAME_None, FVector::ZeroVector, FVector::ZeroVector, 0.0f, false, false, false);
		return false;
	}

	const FPointDamageEvent* PointDamage = static_cast<const FPointDamageEvent*>(&DamageEvent);
	if (!PointDamage)
	{
		LogHeadshotDecision(TEXT("null_point_damage"), false, nullptr, NAME_None, FVector::ZeroVector, FVector::ZeroVector, 0.0f, false, false, false);
		return false;
	}

	const FHitResult& Hit = PointDamage->HitInfo;
	const UPrimitiveComponent* HitComponent = Hit.GetComponent();
	const USkeletalMeshComponent* HeadMeshComponent = GetCrowdWardrobeMeshComponentForSlot(ECrowdMeshSlots::Head);
	const USkeletalMeshComponent* BaseMeshComponent = GetCrowdWardrobeMeshComponentForSlot(ECrowdMeshSlots::Base);
	const USkeletalMeshComponent* DriverMeshComponent = GetMesh();
	const UCapsuleComponent* CharacterCapsuleComponent = GetCapsuleComponent();
	const FVector ImpactPoint = !Hit.ImpactPoint.IsNearlyZero() ? Hit.ImpactPoint : Hit.Location;
	const bool bHitHeadComponent = HitComponent == HeadMeshComponent;
	const bool bBoneMatch = NameLooksLikeFatalHeadshotRegion(Hit.BoneName);
	FVector HeadCenter = FVector::ZeroVector;
	float HeadRadius = 0.0f;

	if (bHitHeadComponent)
	{
		LogHeadshotDecision(TEXT("direct_head_component"), true, HitComponent, Hit.BoneName, ImpactPoint, HeadCenter, HeadRadius, bBoneMatch, bHitHeadComponent, true);
		return true;
	}

	if (bBoneMatch)
	{
		LogHeadshotDecision(TEXT("head_bone_match"), true, HitComponent, Hit.BoneName, ImpactPoint, HeadCenter, HeadRadius, bBoneMatch, bHitHeadComponent, true);
		return true;
	}

	const bool bSupportsPreciseHeadshotCheck =
		HitComponent == DriverMeshComponent ||
		HitComponent == BaseMeshComponent ||
		HitComponent == HeadMeshComponent;
	const bool bIsCapsuleHit = HitComponent == CharacterCapsuleComponent;
	if (!bSupportsPreciseHeadshotCheck && !bIsCapsuleHit)
	{
		LogHeadshotDecision(TEXT("unsupported_hit_component"), false, HitComponent, Hit.BoneName, ImpactPoint, HeadCenter, HeadRadius, bBoneMatch, bHitHeadComponent, bSupportsPreciseHeadshotCheck);
		return false;
	}

	if (!TryResolveHeadshotRegion(HeadCenter, HeadRadius) || HeadRadius <= KINDA_SMALL_NUMBER)
	{
		LogHeadshotDecision(TEXT("invalid_head_region"), false, HitComponent, Hit.BoneName, ImpactPoint, HeadCenter, HeadRadius, bBoneMatch, bHitHeadComponent, bSupportsPreciseHeadshotCheck);
		return false;
	}

	if (ImpactPoint.IsNearlyZero())
	{
		LogHeadshotDecision(TEXT("invalid_impact_point"), false, HitComponent, Hit.BoneName, ImpactPoint, HeadCenter, HeadRadius, bBoneMatch, bHitHeadComponent, bSupportsPreciseHeadshotCheck);
		return false;
	}

	const FVector ToImpact = ImpactPoint - HeadCenter;
	const FVector UpAxis = GetActorUpVector().GetSafeNormal();
	const FVector EffectiveUpAxis = UpAxis.IsNearlyZero() ? FVector::UpVector : UpAxis;
	const float VerticalOffset = FVector::DotProduct(ToImpact, EffectiveUpAxis);
	if (bIsCapsuleHit)
	{
		const FVector HorizontalOffset = ToImpact - (EffectiveUpAxis * VerticalOffset);
		const float CapsuleHorizontalRadius = HeadRadius * FMath::Max(0.1f, HeadshotCapsuleHorizontalRadiusScale);
		const float CapsuleLowerTolerance = HeadRadius * 0.2f;
		const float CapsuleUpperTolerance = HeadRadius * 1.1f;

		if (VerticalOffset < -CapsuleLowerTolerance)
		{
			LogHeadshotDecision(TEXT("capsule_below_head_region"), false, HitComponent, Hit.BoneName, ImpactPoint, HeadCenter, HeadRadius, bBoneMatch, bHitHeadComponent, bSupportsPreciseHeadshotCheck);
			return false;
		}

		if (VerticalOffset > CapsuleUpperTolerance)
		{
			LogHeadshotDecision(TEXT("capsule_above_head_region"), false, HitComponent, Hit.BoneName, ImpactPoint, HeadCenter, HeadRadius, bBoneMatch, bHitHeadComponent, bSupportsPreciseHeadshotCheck);
			return false;
		}

		const bool bInsideCapsuleHeadRegion = HorizontalOffset.SizeSquared() <= FMath::Square(CapsuleHorizontalRadius);
		LogHeadshotDecision(
			bInsideCapsuleHeadRegion ? TEXT("capsule_inside_head_region") : TEXT("capsule_outside_head_region"),
			bInsideCapsuleHeadRegion,
			HitComponent,
			Hit.BoneName,
			ImpactPoint,
			HeadCenter,
			HeadRadius,
			bBoneMatch,
			bHitHeadComponent,
			bSupportsPreciseHeadshotCheck);
		return bInsideCapsuleHeadRegion;
	}

	if (VerticalOffset < -HeadRadius * 0.35f)
	{
		LogHeadshotDecision(TEXT("below_head_region"), false, HitComponent, Hit.BoneName, ImpactPoint, HeadCenter, HeadRadius, bBoneMatch, bHitHeadComponent, bSupportsPreciseHeadshotCheck);
		return false;
	}

	const bool bInsideHeadRadius = FVector::DistSquared(ImpactPoint, HeadCenter) <= FMath::Square(HeadRadius);
	LogHeadshotDecision(
		bInsideHeadRadius ? TEXT("inside_head_radius") : TEXT("outside_head_radius"),
		bInsideHeadRadius,
		HitComponent,
		Hit.BoneName,
		ImpactPoint,
		HeadCenter,
		HeadRadius,
		bBoneMatch,
		bHitHeadComponent,
		bSupportsPreciseHeadshotCheck);
	return bInsideHeadRadius;
}

bool AMassGASPNPCCharacter::TryResolveHeadshotRegion(FVector& OutCenter, float& OutRadius) const
{
	if (const USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		const FName DriverBoneName = HeadshotDriverBoneName.IsNone() ? NAME_Head : HeadshotDriverBoneName;
		if (MeshComponent->GetBoneIndex(DriverBoneName) != INDEX_NONE)
		{
			OutCenter = MeshComponent->GetBoneLocation(DriverBoneName);
			OutRadius = HeadshotFallbackRadius;

			if (const USkeletalMeshComponent* HeadMeshComponent = GetCrowdWardrobeMeshComponentForSlot(ECrowdMeshSlots::Head))
			{
				if (HeadMeshComponent->IsRegistered() && HeadMeshComponent->GetSkeletalMeshAsset() && HeadMeshComponent->IsVisible())
				{
					const FBoxSphereBounds HeadBounds = HeadMeshComponent->Bounds;
					if (!HeadBounds.BoxExtent.IsNearlyZero())
					{
						const float BoundsRadius = HeadBounds.SphereRadius * FMath::Clamp(HeadshotWardrobeBoundsRadiusScale, 0.0f, 1.0f);
						OutRadius = FMath::Clamp(BoundsRadius, HeadshotFallbackRadius, HeadshotFallbackRadius * 1.5f);
					}
				}
			}

			return true;
		}
	}

	if (const USkeletalMeshComponent* HeadMeshComponent = GetCrowdWardrobeMeshComponentForSlot(ECrowdMeshSlots::Head))
	{
		if (HeadMeshComponent->IsRegistered() && HeadMeshComponent->GetSkeletalMeshAsset() && HeadMeshComponent->IsVisible())
		{
			const FBoxSphereBounds HeadBounds = HeadMeshComponent->Bounds;
			if (!HeadBounds.BoxExtent.IsNearlyZero())
			{
				OutCenter = HeadBounds.Origin;
				OutRadius = FMath::Clamp(
					HeadBounds.SphereRadius * FMath::Clamp(HeadshotWardrobeBoundsRadiusScale, 0.0f, 1.0f),
					HeadshotFallbackRadius,
					HeadshotFallbackRadius * 1.5f);
				return true;
			}
		}
	}

	return false;
}

bool AMassGASPNPCCharacter::TryResolveHeadshotGroundLocation(
	const FVector& HeadshotLocation,
	FVector& OutGroundLocation,
	FVector& OutGroundNormal) const
{
	UWorld* World = GetWorld();
	if (!World || HeadshotGroundTraceDistance <= KINDA_SMALL_NUMBER)
	{
		return false;
	}

	const FVector TraceOrigin = HeadshotLocation.IsNearlyZero() ? GetActorLocation() : HeadshotLocation;
	const FVector TraceStart = TraceOrigin + FVector(0.0f, 0.0f, FMath::Max(0.0f, HeadshotGroundTraceStartHeight));
	const FVector TraceEnd = TraceStart - FVector(0.0f, 0.0f, HeadshotGroundTraceDistance);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(HeadshotGroundTrace), false, this);
	QueryParams.AddIgnoredActor(this);

	FHitResult GroundHit;
	if (!World->LineTraceSingleByChannel(GroundHit, TraceStart, TraceEnd, ECC_Visibility, QueryParams) || !GroundHit.bBlockingHit)
	{
		return false;
	}

	OutGroundLocation = GroundHit.ImpactPoint;
	OutGroundNormal = GroundHit.ImpactNormal.IsNearlyZero() ? FVector::UpVector : GroundHit.ImpactNormal.GetSafeNormal();
	return true;
}

void AMassGASPNPCCharacter::ApplyFatalHeadshotPresentation(const FDamageEvent& DamageEvent)
{
	bFatalHeadshotVisualActive = true;
	RefreshFatalHeadshotVisibilityState();
	StartHeadshotBleedVFX();

	if (!GetWorld() || !DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		return;
	}

	const FPointDamageEvent* PointDamage = static_cast<const FPointDamageEvent*>(&DamageEvent);
	if (!PointDamage)
	{
		return;
	}

	FVector SpawnLocation = PointDamage->HitInfo.ImpactPoint;
	float HeadRadius = 0.0f;
	if (SpawnLocation.IsNearlyZero())
	{
		TryResolveHeadshotRegion(SpawnLocation, HeadRadius);
	}

	if (SpawnLocation.IsNearlyZero())
	{
		return;
	}

	const FVector ImpactNormal = PointDamage->HitInfo.ImpactNormal.IsNearlyZero()
		? -GetActorForwardVector()
		: PointDamage->HitInfo.ImpactNormal.GetSafeNormal();

	if (UNiagaraSystem* HeadshotVFX = HeadshotImpactVFX ? HeadshotImpactVFX.Get() : BloodImpactVFX.Get())
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), HeadshotVFX, SpawnLocation, ImpactNormal.Rotation());
	}

	FVector GroundLocation = FVector::ZeroVector;
	FVector GroundNormal = FVector::UpVector;
	if (HeadshotGroundVFX && TryResolveHeadshotGroundLocation(SpawnLocation, GroundLocation, GroundNormal))
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), HeadshotGroundVFX, GroundLocation, GroundNormal.Rotation());
	}

	if (HeadshotSound)
	{
		if (UAudioComponent* HeadshotSoundComponent = UGameplayStatics::SpawnSoundAtLocation(
			GetWorld(),
			HeadshotSound,
			SpawnLocation,
			GetActorRotation()))
		{
			ApplyOneShotSoundAttenuation(
				HeadshotSoundComponent,
				HeadshotSoundAttenuationInnerRadius,
				HeadshotSoundAttenuationOuterRadius);
		}
	}
}

void AMassGASPNPCCharacter::ResetFatalHeadshotPresentation()
{
	StopHeadshotBleedVFX(true);
	bFatalHeadshotVisualActive = false;
	RefreshFatalHeadshotVisibilityState();
}

void AMassGASPNPCCharacter::RefreshFatalHeadshotVisibilityState()
{
	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		const FName DriverBoneName = HeadshotDriverBoneName.IsNone() ? NAME_Head : HeadshotDriverBoneName;
		if (MeshComponent->GetBoneIndex(DriverBoneName) != INDEX_NONE)
		{
			if (bFatalHeadshotVisualActive)
			{
				MeshComponent->HideBoneByName(DriverBoneName, EPhysBodyOp::PBO_None);
			}
			else
			{
				MeshComponent->UnHideBoneByName(DriverBoneName);
			}
		}
	}

	const bool bCrowdVisible = !bDeathDespawnSourceHidden && ShouldShowCrowdWardrobe();
	if (USkeletalMeshComponent* HeadMeshComponent = GetCrowdWardrobeMeshComponentForSlot(ECrowdMeshSlots::Head))
	{
		const bool bShowHead = bCrowdVisible && !bFatalHeadshotVisualActive;
		HeadMeshComponent->SetVisibility(bShowHead, true);
		HeadMeshComponent->SetHiddenInGame(!bShowHead, true);
	}

	for (UGroomComponent* GroomComponent : CrowdWardrobeGroomComponents)
	{
		if (!GroomComponent)
		{
			continue;
		}

		const bool bShowGroom =
			bCrowdVisible &&
			!bFatalHeadshotVisualActive &&
			bEnableCrowdWardrobeGroom &&
			GroomComponent->GroomAsset != nullptr;
		GroomComponent->SetVisibility(bShowGroom, true);
		GroomComponent->SetHiddenInGame(!bShowGroom, true);
	}

	if (CrowdAccessoryMeshComponent)
	{
		bool bHideAccessoryForHeadshot = false;
		if (bFatalHeadshotVisualActive)
		{
			bHideAccessoryForHeadshot = NameLooksLikeHeadRegion(CurrentCrowdWardrobeDefinition.AccessoryDefinition.SocketName);
		}

		const bool bShowAccessory =
			bCrowdVisible &&
			!bHideAccessoryForHeadshot &&
			bEnableCrowdWardrobeAccessory &&
			CrowdAccessoryMeshComponent->GetStaticMesh() != nullptr;
		CrowdAccessoryMeshComponent->SetVisibility(bShowAccessory, true);
		CrowdAccessoryMeshComponent->SetHiddenInGame(!bShowAccessory, true);
	}
}

FName AMassGASPNPCCharacter::ResolveHeadshotBleedAttachBoneName() const
{
	const USkeletalMeshComponent* MeshComponent = GetMesh();
	if (!MeshComponent)
	{
		return NAME_None;
	}

	if (!HeadshotBleedAttachBoneName.IsNone() && MeshComponent->GetBoneIndex(HeadshotBleedAttachBoneName) != INDEX_NONE)
	{
		return HeadshotBleedAttachBoneName;
	}

	if (!HeadshotBleedFallbackBoneName.IsNone() && MeshComponent->GetBoneIndex(HeadshotBleedFallbackBoneName) != INDEX_NONE)
	{
		return HeadshotBleedFallbackBoneName;
	}

	if (!HeadshotDriverBoneName.IsNone() && MeshComponent->GetBoneIndex(HeadshotDriverBoneName) != INDEX_NONE)
	{
		return HeadshotDriverBoneName;
	}

	return NAME_None;
}

void AMassGASPNPCCharacter::StartHeadshotBleedVFX()
{
	if (!bFatalHeadshotVisualActive || HeadshotBleedVFXComponent || !HeadshotBleedVFX)
	{
		return;
	}

	USkeletalMeshComponent* MeshComponent = GetMesh();
	if (!MeshComponent)
	{
		return;
	}

	const FName AttachBoneName = ResolveHeadshotBleedAttachBoneName();
	UNiagaraComponent* SpawnedComponent = UNiagaraFunctionLibrary::SpawnSystemAttached(
		HeadshotBleedVFX,
		MeshComponent,
		AttachBoneName,
		HeadshotBleedRelativeLocation,
		HeadshotBleedRelativeRotation,
		EAttachLocation::KeepRelativeOffset,
		false,
		true,
		ENCPoolMethod::None,
		true);

	if (!SpawnedComponent)
	{
		return;
	}

	SpawnedComponent->SetAutoDestroy(false);
	HeadshotBleedVFXComponent = SpawnedComponent;
}

void AMassGASPNPCCharacter::StopHeadshotBleedVFX(const bool bImmediate)
{
	UNiagaraComponent* LocalComponent = HeadshotBleedVFXComponent;
	HeadshotBleedVFXComponent = nullptr;

	if (!LocalComponent)
	{
		return;
	}

	if (bImmediate)
	{
		LocalComponent->DeactivateImmediate();
		LocalComponent->DestroyComponent();
		return;
	}

	LocalComponent->SetAutoDestroy(true);
	LocalComponent->Deactivate();
}

FGameplayTag AMassGASPNPCCharacter::ResolveGASPGait(const float Speed2D) const
{
	if (bCachedMassStateFlee)
	{
		return GaitTags::Run;
	}

	return Speed2D > RunSpeedThreshold ? GaitTags::Run : GaitTags::Walk;
}

FGameplayTag AMassGASPNPCCharacter::ResolveGASPOverlayMode() const
{
	if (bIsInjured)
	{
		return OverlayModeTags::Injured;
	}

	if (bMapMassStateToGASPOverlay && bUseHandsTiedOverlayForSurrender && IsMassStateSurrender())
	{
		return OverlayModeTags::HandsTied;
	}

	return OverlayMode.IsValid() ? OverlayMode : OverlayModeTags::Default;
}

FGameplayTag AMassGASPNPCCharacter::ResolveGASPPoseMode() const
{
	if (bAutoMapCrowdGenderToGASPPoseMode)
	{
		const bool bUseSkeletonBPose = CrowdWardrobeOptions.Skeleton == ECitySampleCrowdGender::B;
		const FGameplayTag MappedPoseMode = bUseSkeletonBPose ? PoseModeForSkeletonB : PoseModeForSkeletonA;
		if (MappedPoseMode.IsValid())
		{
			return MappedPoseMode;
		}

		return bUseSkeletonBPose ? PoseModeTags::Feminine : PoseModeTags::Masculine;
	}

	return PoseMode.IsValid() ? PoseMode : PoseModeTags::Masculine;
}

FGameplayTag AMassGASPNPCCharacter::ResolveGASPRotationMode() const
{
	if (bUseStrafeForWeaponOverlay &&
		(OverlayMode == OverlayModeTags::Rifle ||
		 OverlayMode == OverlayModeTags::PistolOneHanded ||
		 OverlayMode == OverlayModeTags::PistolTwoHanded))
	{
		return RotationTags::Strafe;
	}

	return RotationMode.IsValid() ? RotationMode : RotationTags::OrientToMovement;
}

bool AMassGASPNPCCharacter::IsMassStateFlee() const
{
	return bCachedMassStateFlee;
}

bool AMassGASPNPCCharacter::IsMassStateDead() const
{
	return bCachedMassStateDead;
}

bool AMassGASPNPCCharacter::IsMassStateSurrender() const
{
	return bCachedMassStateSurrender;
}

void AMassGASPNPCCharacter::StopMovementForDeath()
{
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->StopMovementImmediately();
		MoveComp->DisableMovement();
		MoveComp->NetworkSmoothingMode = ENetworkSmoothingMode::Disabled;
		MoveComp->bIgnoreClientMovementErrorChecksAndCorrection = true;
	}
}

void AMassGASPNPCCharacter::DisableDeathCollision()
{
	if (UCapsuleComponent* CapsuleComp = GetCapsuleComponent())
	{
		CapsuleComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	if (HeldObjectMesh)
	{
		HeldObjectMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}

void AMassGASPNPCCharacter::ConfigureDamageCollision()
{
	if (UCapsuleComponent* CapsuleComp = GetCapsuleComponent())
	{
		CapsuleComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		CapsuleComp->SetCollisionObjectType(ECC_Pawn);
		CapsuleComp->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
		CapsuleComp->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		CapsuleComp->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Overlap);
	}

	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		MeshComponent->SetCollisionProfileName(NAME_CharacterMeshProfile);
		MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		MeshComponent->SetCollisionObjectType(ECC_Pawn);
	}
}

void AMassGASPNPCCharacter::ScheduleDeathDespawn()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	World->GetTimerManager().ClearTimer(DeathDespawnTimerHandle);

	if (DeathDespawnDelaySeconds <= 0.0f)
	{
		HandleDeathDespawnTimerElapsed();
		return;
	}

	World->GetTimerManager().SetTimer(
		DeathDespawnTimerHandle,
		this,
		&AMassGASPNPCCharacter::HandleDeathDespawnTimerElapsed,
		DeathDespawnDelaySeconds,
		false);
}

void AMassGASPNPCCharacter::HandleDeathDespawnTimerElapsed()
{
	if (!bIsDead)
	{
		return;
	}

	if (bUseSurfaceDeathDissolve && StartDeathDespawnSurfaceDissolve())
	{
		return;
	}

	if (StartDeathDespawnDissolve())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (World && DeathDespawnVFX)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, DeathDespawnVFX, GetActorLocation(), GetActorRotation());
	}

	FinalizeDeathDespawn();
}

void AMassGASPNPCCharacter::HandleDeathDespawnMeshHideTimerElapsed()
{
	if (!bIsDead || bDeathDespawnSourceHidden)
	{
		return;
	}

	bDeathDespawnSourceHidden = true;
	SetDeathDespawnCustomDepthEnabled(false, 0);
	SetDeathDespawnSourceVisible(false);
}

void AMassGASPNPCCharacter::ActivateDeathDespawnNiagara()
{
	if (!bIsDead || ActiveDeathDespawnNiagaraComponents.IsEmpty())
	{
		return;
	}

	for (UNiagaraComponent* NiagaraComponent : ActiveDeathDespawnNiagaraComponents)
	{
		if (NiagaraComponent)
		{
			NiagaraComponent->Activate(true);
		}
	}

	
}

void AMassGASPNPCCharacter::HandleDeathDespawnNiagaraFinished(UNiagaraComponent* FinishedComponent)
{
	if (FinishedComponent && ActiveDeathDespawnNiagaraComponents.Remove(FinishedComponent) == 0)
	{
		return;
	}

	if (!ActiveDeathDespawnNiagaraComponents.IsEmpty())
	{
		return;
	}

	ResetDeathDespawnDissolveState();
	FinalizeDeathDespawn();
}

void AMassGASPNPCCharacter::CacheDeathDespawnImpactData(const FDamageEvent* DamageEvent)
{
	bHasDeathDespawnImpactData = false;
	DeathDespawnImpactLocation = GetActorLocation();
	DeathDespawnImpactNormal = FVector::UpVector;

	if (!DamageEvent)
	{
		return;
	}

	if (DamageEvent->IsOfType(FPointDamageEvent::ClassID))
	{
		const FPointDamageEvent* PointDamage = static_cast<const FPointDamageEvent*>(DamageEvent);
		if (!PointDamage)
		{
			return;
		}

		const FHitResult& Hit = PointDamage->HitInfo;
		const FVector ImpactLocation = !Hit.ImpactPoint.IsNearlyZero() ? Hit.ImpactPoint : Hit.Location;
		const FVector ImpactNormal = Hit.ImpactNormal.IsNearlyZero() ? -GetActorForwardVector() : Hit.ImpactNormal.GetSafeNormal();

		DeathDespawnImpactLocation = ImpactLocation.IsNearlyZero() ? GetActorLocation() : ImpactLocation;
		DeathDespawnImpactNormal = ImpactNormal.IsNearlyZero() ? FVector::UpVector : ImpactNormal;
		bHasDeathDespawnImpactData = true;
		return;
	}

	if (DamageEvent->IsOfType(FRadialDamageEvent::ClassID))
	{
		const FRadialDamageEvent* RadialDamage = static_cast<const FRadialDamageEvent*>(DamageEvent);
		if (!RadialDamage)
		{
			return;
		}

		DeathDespawnImpactLocation = RadialDamage->Origin;
		const FVector DirectionFromBlast = (GetActorLocation() - RadialDamage->Origin).GetSafeNormal();
		DeathDespawnImpactNormal = DirectionFromBlast.IsNearlyZero() ? FVector::UpVector : DirectionFromBlast;
		bHasDeathDespawnImpactData = true;
	}
}

void AMassGASPNPCCharacter::ResetDeathDespawnImpactData()
{
	bHasDeathDespawnImpactData = false;
	DeathDespawnImpactLocation = FVector::ZeroVector;
	DeathDespawnImpactNormal = FVector::UpVector;
}

bool AMassGASPNPCCharacter::StartDeathDespawnSurfaceDissolve()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	if (!DeathDespawnSurfaceVFX)
	{
		DeathDespawnSurfaceVFX = LoadObject<UNiagaraSystem>(nullptr, MassGASPNPCPaths::DefaultNPCSurfaceDissolveVFX);
	}

	if (!DeathDespawnSurfaceVFX)
	{
		return false;
	}

	TArray<USkeletalMeshComponent*> MeshComponents;
	CollectDeathDespawnSkeletalMeshComponents(MeshComponents);
	if (MeshComponents.IsEmpty())
	{
		return false;
	}

	ActiveDeathDespawnStencilValue = FMath::Clamp(DeathDespawnStencilValue, 1, 255);
	SetDeathDespawnCustomDepthEnabled(true, ActiveDeathDespawnStencilValue);

	FBox DissolveBounds(EForceInit::ForceInit);
	int32 SpawnedSystemCount = 0;
	FString SpawnedComponentNames;

	for (USkeletalMeshComponent* MeshComponent : MeshComponents)
	{
		if (!MeshComponent || !MeshComponent->IsRegistered() || !MeshComponent->IsVisible() || !MeshComponent->GetSkeletalMeshAsset())
		{
			continue;
		}

		const FBoxSphereBounds ComponentBounds = MeshComponent->Bounds;
		if (ComponentBounds.BoxExtent.IsNearlyZero())
		{
			continue;
		}

		DissolveBounds += FBox::BuildAABB(ComponentBounds.Origin, ComponentBounds.BoxExtent);

		UNiagaraComponent* NiagaraComponent = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			World,
			DeathDespawnSurfaceVFX,
			ComponentBounds.Origin,
			MeshComponent->GetComponentRotation(),
			FVector::OneVector,
			true,
			false);

		if (!NiagaraComponent)
		{
			continue;
		}

		if (HasNiagaraUserParameterNamed(DeathDespawnSurfaceVFX, NAME_NiagaraNPCDissolveMesh))
		{
			UNiagaraFunctionLibrary::OverrideSystemUserVariableSkeletalMeshComponent(
				NiagaraComponent,
				NiagaraNPCDissolveMeshParameter,
				MeshComponent);
		}

		if (HasNiagaraUserParameterNamed(DeathDespawnSurfaceVFX, NAME_NiagaraTargetMesh))
		{
			UNiagaraFunctionLibrary::OverrideSystemUserVariableSkeletalMeshComponent(
				NiagaraComponent,
				NiagaraTargetMeshParameter,
				MeshComponent);
		}

		const FVector ComponentDimensions = ComponentBounds.BoxExtent * 2.0f;
		const FVector ReferenceImpactPosition = bHasDeathDespawnImpactData ? DeathDespawnImpactLocation : ComponentBounds.Origin;
		const FVector EffectImpactNormal = bHasDeathDespawnImpactData ? DeathDespawnImpactNormal : -MeshComponent->GetForwardVector();
		NiagaraComponent->SetAutoDestroy(true);
		NiagaraComponent->SetVariablePosition(TEXT("User.BoundingBoxCenter"), FVector::ZeroVector);
		NiagaraComponent->SetVariableVec3(TEXT("User.BoundingBoxExtents"), ComponentDimensions);
		NiagaraComponent->SetVariablePosition(TEXT("User.ImpactLocation"), FVector::ZeroVector);
		if (HasNiagaraUserParameterNamed(DeathDespawnSurfaceVFX, NAME_NiagaraReferenceImpactPosition))
		{
			NiagaraComponent->SetVariablePosition(TEXT("User.ReferenceImpactPosition"), ReferenceImpactPosition);
		}
		if (HasNiagaraUserParameterNamed(DeathDespawnSurfaceVFX, NAME_NiagaraImpactNormal))
		{
			NiagaraComponent->SetVariableVec3(TEXT("User.ImpactNormal"), EffectImpactNormal);
		}
		NiagaraComponent->SetVariableVec3(TEXT("User.Velocity"), MeshComponent->GetComponentVelocity());
		NiagaraComponent->SetVariableBool(TEXT("User.HideMesh"), true);
		NiagaraComponent->SetVariableInt(TEXT("Target Custom Stencil ID"), ActiveDeathDespawnStencilValue);
		NiagaraComponent->SetVariableInt(TEXT("Module.Target Custom Stencil ID"), ActiveDeathDespawnStencilValue);
		NiagaraComponent->SetVariableInt(TEXT("User.Target Custom Stencil ID"), ActiveDeathDespawnStencilValue);
		NiagaraComponent->OnSystemFinished.AddDynamic(this, &AMassGASPNPCCharacter::HandleDeathDespawnNiagaraFinished);

		ActiveDeathDespawnNiagaraComponents.Add(NiagaraComponent);
		++SpawnedSystemCount;

		if (!SpawnedComponentNames.IsEmpty())
		{
			SpawnedComponentNames += TEXT(", ");
		}
		SpawnedComponentNames += MeshComponent->GetName();
	}

	if (SpawnedSystemCount == 0)
	{
		SetDeathDespawnCustomDepthEnabled(false, 0);
		ActiveDeathDespawnStencilValue = 0;
		return false;
	}

	DeathDespawnNiagaraActivationTimerHandle =
		World->GetTimerManager().SetTimerForNextTick(this, &AMassGASPNPCCharacter::ActivateDeathDespawnNiagara);

	float MeshHideDelaySeconds = 0.0f;
	if (!TryGetNiagaraUserFloatDefault(DeathDespawnSurfaceVFX, NAME_NiagaraTimeToMeshHide, MeshHideDelaySeconds) &&
		!TryGetNiagaraUserFloatDefault(DeathDespawnSurfaceVFX, NAME_NiagaraKillTimeLength, MeshHideDelaySeconds))
	{
		MeshHideDelaySeconds = DefaultSurfaceDissolveMeshHideDelaySeconds;
	}

	if (MeshHideDelaySeconds > KINDA_SMALL_NUMBER)
	{
		World->GetTimerManager().SetTimer(
			DeathDespawnMeshHideTimerHandle,
			this,
			&AMassGASPNPCCharacter::HandleDeathDespawnMeshHideTimerElapsed,
			MeshHideDelaySeconds,
			false);
	}

	FVector BoundsOrigin = GetActorLocation();
	FVector BoundsExtents(50.0f);
	if (DissolveBounds.IsValid)
	{
		BoundsOrigin = DissolveBounds.GetCenter();
		BoundsExtents = DissolveBounds.GetExtent();
	}

	

	return true;
}

bool AMassGASPNPCCharacter::StartDeathDespawnDissolve()
{
	UWorld* World = GetWorld();
	if (!World || !DeathDespawnVFX || !IsDissolveNiagaraSystem(DeathDespawnVFX))
	{
		return false;
	}

	TArray<UPrimitiveComponent*> SourceComponents;
	CollectDeathDespawnPrimitiveComponents(SourceComponents);

	FBox DissolveBounds(EForceInit::ForceInit);
	for (UPrimitiveComponent* Component : SourceComponents)
	{
		if (!Component || !Component->IsRegistered() || !Component->IsVisible())
		{
			continue;
		}

		const FBoxSphereBounds ComponentBounds = Component->Bounds;
		if (ComponentBounds.BoxExtent.IsNearlyZero())
		{
			continue;
		}

		DissolveBounds += FBox::BuildAABB(ComponentBounds.Origin, ComponentBounds.BoxExtent);
	}

	FVector BoundsOrigin = GetActorLocation();
	FVector BoundsExtents(50.0f);
	if (DissolveBounds.IsValid)
	{
		BoundsOrigin = DissolveBounds.GetCenter();
		BoundsExtents = DissolveBounds.GetExtent();
	}
	else
	{
		GetActorBounds(true, BoundsOrigin, BoundsExtents);
	}

	const FVector BoundsDimensions = (BoundsExtents * 2.0f) + DeathDespawnBoundsPadding;

	ActiveDeathDespawnStencilValue = FMath::Clamp(DeathDespawnStencilValue, 1, 255);
	SetDeathDespawnCustomDepthEnabled(true, ActiveDeathDespawnStencilValue);

	int32 SpawnedSystemCount = 0;
	FString SpawnedComponentNames;

	auto AppendSpawnedComponentName = [&SpawnedComponentNames](const UPrimitiveComponent* Component)
	{
		if (!Component)
		{
			return;
		}

		if (!SpawnedComponentNames.IsEmpty())
		{
			SpawnedComponentNames += TEXT(", ");
		}
		SpawnedComponentNames += Component->GetName();
	};

	TArray<USkeletalMeshComponent*> MeshComponents;
	CollectDeathDespawnSkeletalMeshComponents(MeshComponents);
	for (USkeletalMeshComponent* MeshComponent : MeshComponents)
	{
		if (!MeshComponent || !MeshComponent->IsRegistered() || !MeshComponent->IsVisible())
		{
			continue;
		}

		const FBoxSphereBounds ComponentBounds = MeshComponent->Bounds;
		if (ComponentBounds.BoxExtent.IsNearlyZero())
		{
			continue;
		}

		if (SpawnDeathDespawnDissolveSystemForBounds(World, ComponentBounds, DeathDespawnBoundsPadding, MeshComponent->GetComponentVelocity()))
		{
			++SpawnedSystemCount;
			AppendSpawnedComponentName(MeshComponent);
		}
	}

	for (UPrimitiveComponent* Component : SourceComponents)
	{
		if (!Component || Cast<USkeletalMeshComponent>(Component) || Cast<UGroomComponent>(Component))
		{
			continue;
		}

		if (!Component->IsRegistered() || !Component->IsVisible())
		{
			continue;
		}

		const FBoxSphereBounds ComponentBounds = Component->Bounds;
		if (ComponentBounds.BoxExtent.IsNearlyZero())
		{
			continue;
		}

		if (SpawnDeathDespawnDissolveSystemForBounds(World, ComponentBounds, DeathDespawnBoundsPadding, Component->GetComponentVelocity()))
		{
			++SpawnedSystemCount;
			AppendSpawnedComponentName(Component);
		}
	}

	if (SpawnedSystemCount == 0)
	{
		const FBoxSphereBounds FallbackBounds(BoundsOrigin, BoundsExtents, BoundsExtents.Size());
		if (SpawnDeathDespawnDissolveSystemForBounds(World, FallbackBounds, DeathDespawnBoundsPadding, GetVelocity()))
		{
			SpawnedSystemCount = 1;
			SpawnedComponentNames = TEXT("ActorBounds");
		}
	}

	if (SpawnedSystemCount == 0)
	{
		SetDeathDespawnCustomDepthEnabled(false, 0);
		ActiveDeathDespawnStencilValue = 0;
		return false;
	}

	DeathDespawnNiagaraActivationTimerHandle =
		World->GetTimerManager().SetTimerForNextTick(this, &AMassGASPNPCCharacter::ActivateDeathDespawnNiagara);

	float MeshHideDelaySeconds = 0.0f;
	if (TryGetNiagaraUserFloatDefault(DeathDespawnVFX, NAME_NiagaraTimeToMeshHide, MeshHideDelaySeconds) &&
		MeshHideDelaySeconds > KINDA_SMALL_NUMBER)
	{
		World->GetTimerManager().SetTimer(
			DeathDespawnMeshHideTimerHandle,
			this,
			&AMassGASPNPCCharacter::HandleDeathDespawnMeshHideTimerElapsed,
			MeshHideDelaySeconds,
			false);
	}

	

	return true;
}

UNiagaraComponent* AMassGASPNPCCharacter::SpawnDeathDespawnDissolveSystemForBounds(
	UWorld* World,
	const FBoxSphereBounds& Bounds,
	const FVector& BoundsPadding,
	const FVector& Velocity)
{
	if (!World || !DeathDespawnVFX || Bounds.BoxExtent.IsNearlyZero())
	{
		return nullptr;
	}

	UNiagaraComponent* NiagaraComponent = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
		World,
		DeathDespawnVFX,
		Bounds.Origin,
		FRotator::ZeroRotator,
		FVector::OneVector,
		true,
		false);

	if (!NiagaraComponent)
	{
		return nullptr;
	}

	const FVector NiagaraLocalBoundsCenter = FVector::ZeroVector;
	const FVector BoundsDimensions = (Bounds.BoxExtent * 2.0f) + BoundsPadding;

	ActiveDeathDespawnNiagaraComponents.Add(NiagaraComponent);
	NiagaraComponent->SetAutoDestroy(true);
	NiagaraComponent->OnSystemFinished.AddDynamic(this, &AMassGASPNPCCharacter::HandleDeathDespawnNiagaraFinished);
	NiagaraComponent->SetVariablePosition(TEXT("User.BoundingBoxCenter"), NiagaraLocalBoundsCenter);
	NiagaraComponent->SetVariableVec3(TEXT("User.BoundingBoxExtents"), BoundsDimensions);
	NiagaraComponent->SetVariablePosition(TEXT("User.ImpactLocation"), NiagaraLocalBoundsCenter);
	NiagaraComponent->SetVariableVec3(TEXT("User.Velocity"), Velocity);
	NiagaraComponent->SetVariableBool(TEXT("User.HideMesh"), true);
	NiagaraComponent->SetVariableInt(TEXT("Target Custom Stencil ID"), ActiveDeathDespawnStencilValue);
	NiagaraComponent->SetVariableInt(TEXT("Module.Target Custom Stencil ID"), ActiveDeathDespawnStencilValue);
	NiagaraComponent->SetVariableInt(TEXT("User.Target Custom Stencil ID"), ActiveDeathDespawnStencilValue);

	return NiagaraComponent;
}

void AMassGASPNPCCharacter::FinalizeDeathDespawn()
{
	UWorld* World = GetWorld();

	ResetDeathDespawnDissolveState();
	ResetDeathRagdoll();
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);

	if (IsActorBeingDestroyed())
	{
		return;
	}

	if (UMassCrowdSpawnerSubsystem* CrowdSpawnerSubsystem = World ? World->GetSubsystem<UMassCrowdSpawnerSubsystem>() : nullptr)
	{
		CrowdSpawnerSubsystem->DestroyActor(this, true);
		return;
	}

	if (UMassActorSpawnerSubsystem* ActorSpawnerSubsystem = World ? World->GetSubsystem<UMassActorSpawnerSubsystem>() : nullptr)
	{
		ActorSpawnerSubsystem->DestroyActor(this, true);
		return;
	}

	Destroy();
}

void AMassGASPNPCCharacter::ResetDeathDespawnDissolveState()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DeathDespawnNiagaraActivationTimerHandle);
		World->GetTimerManager().ClearTimer(DeathDespawnMeshHideTimerHandle);
	}

	for (UNiagaraComponent* NiagaraComponent : ActiveDeathDespawnNiagaraComponents)
	{
		if (NiagaraComponent)
		{
			NiagaraComponent->OnSystemFinished.RemoveDynamic(this, &AMassGASPNPCCharacter::HandleDeathDespawnNiagaraFinished);
		}
	}
	ActiveDeathDespawnNiagaraComponents.Reset();

	SetDeathDespawnCustomDepthEnabled(false, 0);
	ActiveDeathDespawnStencilValue = 0;
	bDeathDespawnSourceHidden = false;
	ResetDeathDespawnImpactData();
}

void AMassGASPNPCCharacter::SetDeathDespawnSourceVisible(const bool bVisible)
{
	if (!bVisible)
	{
		StopHeadshotBleedVFX(false);

		if (USkeletalMeshComponent* MeshComponent = GetMesh())
		{
			MeshComponent->SetVisibility(false, true);
			MeshComponent->SetHiddenInGame(true, true);
		}

		if (HeldObjectMesh)
		{
			HeldObjectMesh->SetVisibility(false, true);
			HeldObjectMesh->SetHiddenInGame(true, true);
		}

		SetCrowdWardrobeVisible(false);
		SetOutfitSetAppearanceVisible(false);
		SetModularAppearanceVisible(false);
		return;
	}

	ApplyGASPPresentationDefaults();
	UpdateCrowdWardrobeVisibilityState();
}

void AMassGASPNPCCharacter::SetDeathDespawnCustomDepthEnabled(const bool bEnabled, const int32 StencilValue)
{
	TArray<UPrimitiveComponent*> SourceComponents;
	CollectDeathDespawnPrimitiveComponents(SourceComponents);

	int32 UpdatedComponentCount = 0;
	FString UpdatedComponentNames;
	for (UPrimitiveComponent* Component : SourceComponents)
	{
		if (!Component)
		{
			continue;
		}

		Component->SetRenderCustomDepth(bEnabled);
		Component->SetCustomDepthStencilValue(bEnabled ? StencilValue : 0);

		++UpdatedComponentCount;
		if (bEnabled)
		{
			if (!UpdatedComponentNames.IsEmpty())
			{
				UpdatedComponentNames += TEXT(", ");
			}
			UpdatedComponentNames += Component->GetName();
		}
	}

	if (bEnabled)
	{
		
	}
}

void AMassGASPNPCCharacter::CollectDeathDespawnSkeletalMeshComponents(TArray<USkeletalMeshComponent*>& OutComponents) const
{
	TArray<UPrimitiveComponent*> SourceComponents;
	CollectDeathDespawnPrimitiveComponents(SourceComponents);

	for (UPrimitiveComponent* Component : SourceComponents)
	{
		USkeletalMeshComponent* MeshComponent = Cast<USkeletalMeshComponent>(Component);
		if (!MeshComponent || !MeshComponent->GetSkeletalMeshAsset())
		{
			continue;
		}

		OutComponents.AddUnique(MeshComponent);
	}
}

void AMassGASPNPCCharacter::CollectDeathDespawnPrimitiveComponents(TArray<UPrimitiveComponent*>& OutComponents) const
{
	auto AddComponent = [&OutComponents](UPrimitiveComponent* Component)
	{
		if (Component)
		{
			OutComponents.AddUnique(Component);
		}
	};

	AddComponent(GetMesh());
	AddComponent(HeldObjectMesh);
	AddComponent(CrowdBaseMeshComponent);
	AddComponent(CrowdAccessoryMeshComponent);
	AddComponent(ModularBaseMeshComponent);
	AddComponent(ModularHeadMeshComponent);
	AddComponent(ModularTopMeshComponent);
	AddComponent(ModularBottomMeshComponent);
	AddComponent(ModularShoesMeshComponent);
	AddComponent(ModularGlovesMeshComponent);
	AddComponent(ModularChestMeshComponent);
	AddComponent(ModularHeadAccessoryComponent);
	AddComponent(ModularFaceAccessoryComponent);
	AddComponent(ModularBackAccessoryComponent);
	AddComponent(ModularRightHandAccessoryComponent);

	if (OutfitComponent)
	{
		OutfitComponent->CollectPrimitiveComponents(OutComponents);
	}

	for (USkeletalMeshComponent* MeshComponent : CrowdWardrobeMeshes)
	{
		AddComponent(MeshComponent);
	}

	for (UGroomComponent* GroomComponent : CrowdWardrobeGroomComponents)
	{
		AddComponent(GroomComponent);
	}
}

void AMassGASPNPCCharacter::TryFinalizeMassDeath()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	World->GetTimerManager().ClearTimer(MassDeathFinalizeTimerHandle);

	if (!bIsDead || !MassAgentComponent)
	{
		MassEntityHandle.Reset();
		return;
	}

	const FMassEntityHandle EntityHandle = MassAgentComponent->GetEntityHandle();
	if (!EntityHandle.IsSet())
	{
		MassEntityHandle.Reset();
		return;
	}

	if (UMassEntitySubsystem* EntitySubsystem = World->GetSubsystem<UMassEntitySubsystem>())
	{
		FMassEntityManager& EntityManager = EntitySubsystem->GetMutableEntityManager();
		if (!EntityManager.IsEntityValid(EntityHandle))
		{
			MassEntityHandle.Reset();
			return;
		}

		if (EntityManager.IsProcessing())
		{
			MassDeathFinalizeTimerHandle = World->GetTimerManager().SetTimerForNextTick(this, &AMassGASPNPCCharacter::TryFinalizeMassDeath);
			return;
		}
	}

	MassAgentComponent->KillEntity(false);
	MassEntityHandle.Reset();
}

void AMassGASPNPCCharacter::SpawnDeathDrop()
{
	if (bHasSpawnedDeathDrop)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World || !DeathDropActorClass)
	{
		return;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (World->SpawnActor<AMoneyDropActor>(DeathDropActorClass, GetActorLocation(), GetActorRotation(), SpawnParameters))
	{
		bHasSpawnedDeathDrop = true;
	}
}

void AMassGASPNPCCharacter::SpawnBloodEffectsFromDamageEvent(const FDamageEvent& DamageEvent) const
{
	if (!GetWorld() || !DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		return;
	}

	const FPointDamageEvent* PointDamage = static_cast<const FPointDamageEvent*>(&DamageEvent);
	if (!PointDamage)
	{
		return;
	}

	const FHitResult& Hit = PointDamage->HitInfo;
	const FVector ImpactPoint = Hit.ImpactPoint;
	const FVector ImpactNormal = Hit.ImpactNormal.IsNearlyZero() ? FVector::UpVector : Hit.ImpactNormal;

	if (BloodImpactVFX)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), BloodImpactVFX, ImpactPoint, ImpactNormal.Rotation());
	}

	if (BloodGroundVFX)
	{
		const FVector GroundSpawnPoint = ImpactPoint - FVector(0.0f, 0.0f, BloodGroundOffsetZ);
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), BloodGroundVFX, GroundSpawnPoint, FRotator::ZeroRotator);
	}
}

void AMassGASPNPCCharacter::ClearLifecycleTimers()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ReactionAnimationFinishTimerHandle);
		World->GetTimerManager().ClearTimer(ReactionMovementUnlockTimerHandle);
		World->GetTimerManager().ClearTimer(DeathDespawnTimerHandle);
		World->GetTimerManager().ClearTimer(DeathDespawnMeshHideTimerHandle);
		World->GetTimerManager().ClearTimer(MassDeathFinalizeTimerHandle);
		World->GetTimerManager().ClearTimer(VehicleImpactRagdollRecoveryTimerHandle);
	}
}

void AMassGASPNPCCharacter::ApplyDeathImpulse(const FDamageEvent* DamageEvent, const float KillingDamage)
{
	USkeletalMeshComponent* MeshComponent = GetMesh();
	if (!MeshComponent || !DamageEvent)
	{
		return;
	}

	const FName ActiveRagdollBodyName = DeathRagdollBodyName.IsNone()
		? ResolveDeathRagdollBodyName(MeshComponent)
		: DeathRagdollBodyName;
	if (ActiveRagdollBodyName.IsNone())
	{
		return;
	}

	FBodyInstance* RagdollBodyInstance = MeshComponent->GetBodyInstance(ActiveRagdollBodyName);
	if (!RagdollBodyInstance || !RagdollBodyInstance->IsValidBodyInstance())
	{
		return;
	}

	const float ImpulseMagnitude = FMath::Clamp(KillingDamage * 180.0f, 900.0f, 4500.0f);

	if (DamageEvent->IsOfType(FPointDamageEvent::ClassID))
	{
		const FPointDamageEvent* PointDamage = static_cast<const FPointDamageEvent*>(DamageEvent);
		if (!PointDamage)
		{
			return;
		}

		const FVector ImpactNormal = PointDamage->HitInfo.ImpactNormal.IsNearlyZero()
			? -GetActorForwardVector()
			: PointDamage->HitInfo.ImpactNormal.GetSafeNormal();
		const FVector Impulse = -ImpactNormal * ImpulseMagnitude;
		const FName HitBodyName = PointDamage->HitInfo.BoneName;
		const FBodyInstance* HitBodyInstance = HitBodyName.IsNone() ? nullptr : MeshComponent->GetBodyInstance(HitBodyName);
		const FName ImpulseBodyName =
			HitBodyInstance && HitBodyInstance->IsValidBodyInstance()
				? HitBodyName
				: ActiveRagdollBodyName;
		MeshComponent->AddImpulseAtLocation(Impulse, PointDamage->HitInfo.ImpactPoint, ImpulseBodyName);
		return;
	}

	if (DamageEvent->IsOfType(FRadialDamageEvent::ClassID))
	{
		const FRadialDamageEvent* RadialDamage = static_cast<const FRadialDamageEvent*>(DamageEvent);
		if (!RadialDamage)
		{
			return;
		}

		FVector ImpulseDirection = GetActorLocation() - RadialDamage->Origin;
		if (ImpulseDirection.IsNearlyZero())
		{
			ImpulseDirection = GetActorForwardVector();
		}

		MeshComponent->AddImpulse(ImpulseDirection.GetSafeNormal() * ImpulseMagnitude, ActiveRagdollBodyName, false);
	}
}

bool AMassGASPNPCCharacter::StartDeathRagdoll(const FDamageEvent* DamageEvent, const float KillingDamage)
{
	USkeletalMeshComponent* MeshComponent = GetMesh();
	UCapsuleComponent* CapsuleComp = GetCapsuleComponent();
	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	if (!MeshComponent || !CapsuleComp || !MoveComp)
	{
		
		return false;
	}

	ApplyGASPPresentationDefaults();
	MeshComponent->SetComponentTickEnabled(true);
	UpdateCrowdWardrobeVisibilityState();

	DeathRagdollBodyName = ResolveDeathRagdollBodyName(MeshComponent);
	if (DeathRagdollBodyName.IsNone())
	{
		
		return false;
	}

	DeathRagdollTargetLocation = GetActorLocation();
	const bool bVehicleImpactRagdoll = bVehicleImpactRagdollActive || bPendingVehicleImpactDeathRagdoll;
	MeshComponent->bUpdateJointsFromAnimation = !bVehicleImpactRagdoll;
	MeshComponent->bBlendPhysics = true;
	SetActorEnableCollision(true);

	MoveComp->NetworkSmoothingMode = ENetworkSmoothingMode::Disabled;
	MoveComp->bIgnoreClientMovementErrorChecksAndCorrection = true;

	if (!bVehicleImpactRagdoll && !MeshComponent->IsRunningParallelEvaluation() && MeshComponent->GetBoneSpaceTransforms().Num() > 0)
	{
		MeshComponent->UpdateRBJointMotors();
	}

	if (UAnimInstance* AnimInstance = MeshComponent->GetAnimInstance())
	{
		AnimInstance->Montage_Stop(0.2f);
	}

	CapsuleComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	if (!EnsureDeathRagdollPhysicsState(MeshComponent))
	{
		
		CapsuleComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		MeshComponent->bUpdateJointsFromAnimation = false;
		MeshComponent->bBlendPhysics = false;
		DeathRagdollBodyName = NAME_None;
		return false;
	}

	FBodyInstance* RagdollBodyInstance = MeshComponent->GetBodyInstance(DeathRagdollBodyName);
	if (!RagdollBodyInstance || !RagdollBodyInstance->IsValidBodyInstance())
	{
		
		CapsuleComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		MeshComponent->bUpdateJointsFromAnimation = false;
		MeshComponent->bBlendPhysics = false;
		DeathRagdollBodyName = NAME_None;
		return false;
	}

	bDeathRagdollActive = true;
	UpdateCrowdWardrobeVisibilityState();
	if (bVehicleImpactRagdoll)
	{
		MeshComponent->SetAllMotorsAngularPositionDrive(false, false);
		MeshComponent->SetAllMotorsAngularVelocityDrive(false, false);
	}
	MeshComponent->SetAllBodiesBelowSimulatePhysics(DeathRagdollBodyName, true, true);
	MeshComponent->SetAllBodiesBelowPhysicsBlendWeight(DeathRagdollBodyName, 1.0f, false, true);
	if (bVehicleImpactRagdoll)
	{
		MeshComponent->SetAllBodiesBelowLinearVelocity(DeathRagdollBodyName, GetVelocity(), true);
	}
	MeshComponent->WakeAllRigidBodies();

	FVector PelvisLocation = MeshComponent->GetBoneLocation(DeathRagdollBodyName);
	FVector PelvisVelocity = GetVelocity();
	if (TryReadPhysicsBodyState(MeshComponent, DeathRagdollBodyName, PelvisLocation, PelvisVelocity))
	{
		DeathRagdollTargetLocation = PelvisLocation;
		RagdollingState.Velocity = PelvisVelocity;
	}
	else
	{
		DeathRagdollTargetLocation = PelvisLocation;
		RagdollingState.Velocity = MeshComponent->GetPhysicsLinearVelocity(DeathRagdollBodyName);
	}

	if (RagdollingState.Velocity.IsNearlyZero())
	{
		RagdollingState.Velocity = GetVelocity();
	}

	RagdollingState.PullForce = 0.0f;
	if (!bVehicleImpactRagdoll && bLimitInitialDeathRagdollSpeed)
	{
		static constexpr float MinSpeedLimit = 200.0f;
		RagdollingState.SpeedLimitFrameTimeRemaining = 8;
		RagdollingState.SpeedLimit = FMath::Max(MinSpeedLimit, GetVelocity().Size());
		ConstrainDeathRagdollSpeed();
	}
	else
	{
		RagdollingState.SpeedLimitFrameTimeRemaining = 0;
		RagdollingState.SpeedLimit = 0.0f;
	}

	MoveComp->SetMovementMode(MOVE_None);
	LocomotionAction = LocomotionActionTags::Ragdoll;

	ApplyDeathImpulse(DamageEvent, KillingDamage);
	RefreshGASPLinkedLayers(true);
	return true;
}

void AMassGASPNPCCharacter::RefreshDeathRagdoll(const float DeltaSeconds)
{
	USkeletalMeshComponent* MeshComponent = GetMesh();
	UCapsuleComponent* CapsuleComp = GetCapsuleComponent();
	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	if (!MeshComponent || !CapsuleComp || !MoveComp)
	{
		return;
	}

	if (!GetActorEnableCollision())
	{
		SetActorEnableCollision(true);
	}

	if (MeshComponent->GetCollisionEnabled() != ECollisionEnabled::QueryAndPhysics)
	{
		MeshComponent->SetCollisionProfileName(NAME_RagdollProfile);
		MeshComponent->BodyInstance.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics, false);
		MeshComponent->SetCollisionObjectType(ECC_PhysicsBody);
		MeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}

	const FName ActiveRagdollBodyName = DeathRagdollBodyName.IsNone() ? ResolveDeathRagdollBodyName(MeshComponent) : DeathRagdollBodyName;
	if (ActiveRagdollBodyName.IsNone())
	{
		return;
	}
	if (DeathRagdollBodyName.IsNone())
	{
		DeathRagdollBodyName = ActiveRagdollBodyName;
	}

	FBodyInstance* RagdollBodyInstance = MeshComponent->GetBodyInstance(ActiveRagdollBodyName);
	if (!RagdollBodyInstance || !RagdollBodyInstance->IsValidBodyInstance())
	{
		return;
	}
	if (!RagdollBodyInstance->IsInstanceSimulatingPhysics())
	{
		MeshComponent->SetAllBodiesBelowSimulatePhysics(ActiveRagdollBodyName, true, true);
		MeshComponent->SetAllBodiesBelowPhysicsBlendWeight(ActiveRagdollBodyName, 1.0f, false, true);

		RagdollBodyInstance = MeshComponent->GetBodyInstance(ActiveRagdollBodyName);
		if (!RagdollBodyInstance || !RagdollBodyInstance->IsValidBodyInstance() || !RagdollBodyInstance->IsInstanceSimulatingPhysics())
		{
			return;
		}
	}

	FVector PelvisLocation = MeshComponent->GetBoneLocation(ActiveRagdollBodyName);
	FVector PelvisVelocity = MeshComponent->GetPhysicsLinearVelocity(ActiveRagdollBodyName);
	if (TryReadPhysicsBodyState(MeshComponent, ActiveRagdollBodyName, PelvisLocation, PelvisVelocity))
	{
		DeathRagdollTargetLocation = PelvisLocation;
		RagdollingState.Velocity = PelvisVelocity;
	}
	else
	{
		DeathRagdollTargetLocation = PelvisLocation;
		RagdollingState.Velocity = PelvisVelocity;
	}

	bool bGrounded = false;
	const FVector NewActorLocation = TraceDeathRagdollGround(bGrounded);
	SetActorLocation(NewActorLocation, false);

	if (bVehicleImpactRagdollActive)
	{
		MeshComponent->bUpdateJointsFromAnimation = false;
		MeshComponent->SetAllMotorsAngularPositionDrive(false, false);
		MeshComponent->SetAllMotorsAngularVelocityDrive(false, false);
		MeshComponent->SetAllMotorsAngularDriveParams(0.0f, 0.0f, 0.0f);
	}
	else
	{
		static constexpr float ReferenceSpeed = 1000.0f;
		static constexpr float Stiffness = 25000.0f;
		const float SpeedAmount = FMath::Clamp(RagdollingState.Velocity.Size() / ReferenceSpeed, 0.0f, 1.0f);
		MeshComponent->SetAllMotorsAngularDriveParams(SpeedAmount * Stiffness, 0.0f, 0.0f);
	}

	if (RagdollingState.SpeedLimitFrameTimeRemaining > 0)
	{
		RagdollingState.SpeedLimitFrameTimeRemaining -= 1;
		ConstrainDeathRagdollSpeed();
	}

	CachedGASPVelocity = RagdollingState.Velocity;
	CachedGASPAcceleration = FVector::ZeroVector;
	CachedGASPActorTransform = GetActorTransform();
	bHasCachedGASPDrivingState = true;
	(void)DeltaSeconds;
}

FVector AMassGASPNPCCharacter::TraceDeathRagdollGround(bool& bOutGrounded) const
{
	bOutGrounded = false;

	const UWorld* World = GetWorld();
	const UCapsuleComponent* CapsuleComp = GetCapsuleComponent();
	const UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	if (!World || !CapsuleComp || !MoveComp || !MoveComp->UpdatedComponent)
	{
		return GetActorLocation();
	}

	const FVector RagdollLocation = !DeathRagdollTargetLocation.IsZero() ? DeathRagdollTargetLocation : GetActorLocation();
	const float CapsuleRadius = CapsuleComp->GetScaledCapsuleRadius();
	const float CapsuleHalfHeight = CapsuleComp->GetScaledCapsuleHalfHeight();

	const FVector TraceStart(RagdollLocation.X, RagdollLocation.Y, RagdollLocation.Z + 2.0f * CapsuleRadius);
	const FVector TraceEnd(RagdollLocation.X, RagdollLocation.Y, RagdollLocation.Z - CapsuleHalfHeight + CapsuleRadius);

	FCollisionQueryParams QueryParameters(SCENE_QUERY_STAT(DeathRagdollGround), false, this);
	FCollisionResponseParams CollisionResponses;
	MoveComp->InitCollisionParams(QueryParameters, CollisionResponses);
	FHitResult Hit;
	bOutGrounded = World->SweepSingleByChannel(
		Hit,
		TraceStart,
		TraceEnd,
		FQuat::Identity,
		MoveComp->UpdatedComponent->GetCollisionObjectType(),
		FCollisionShape::MakeSphere(CapsuleRadius),
		QueryParameters,
		CollisionResponses);

	return FVector(
		RagdollLocation.X,
		RagdollLocation.Y,
		bOutGrounded
			? Hit.Location.Z + CapsuleHalfHeight - CapsuleRadius + UCharacterMovementComponent::MIN_FLOOR_DIST
			: RagdollLocation.Z);
}

void AMassGASPNPCCharacter::ConstrainDeathRagdollSpeed() const
{
	USkeletalMeshComponent* MeshComponent = GetMesh();
	if (!MeshComponent || RagdollingState.SpeedLimit <= 0.0f)
	{
		return;
	}

	MeshComponent->ForEachBodyBelow(NAME_None, true, false, [this](FBodyInstance* BodyInstance)
	{
		if (!BodyInstance)
		{
			return;
		}

		FPhysicsCommand::ExecuteWrite(
			BodyInstance->ActorHandle,
			[this](const FPhysicsActorHandle& ActorHandle)
			{
				if (!FPhysicsInterface::IsRigidBody(ActorHandle))
				{
					return;
				}

				FVector Velocity = FPhysicsInterface::GetLinearVelocity_AssumesLocked(ActorHandle);
				if (Velocity.SizeSquared() <= FMath::Square(RagdollingState.SpeedLimit))
				{
					return;
				}

				Velocity = Velocity.GetSafeNormal() * RagdollingState.SpeedLimit;
				FPhysicsInterface::SetLinearVelocity_AssumesLocked(ActorHandle, Velocity);
			});
	});
}

void AMassGASPNPCCharacter::ResetDeathRagdoll()
{
	USkeletalMeshComponent* MeshComponent = GetMesh();
	UCapsuleComponent* CapsuleComp = GetCapsuleComponent();
	UCharacterMovementComponent* MoveComp = GetCharacterMovement();

	if (MeshComponent)
	{
		MeshComponent->bUpdateJointsFromAnimation = false;
		MeshComponent->bBlendPhysics = false;
		if (!DeathRagdollBodyName.IsNone())
		{
			MeshComponent->SetAllBodiesBelowPhysicsBlendWeight(DeathRagdollBodyName, 0.0f, false, true);
		}
		MeshComponent->SetAllBodiesSimulatePhysics(false);
		MeshComponent->SetSimulatePhysics(false);
		MeshComponent->SetEnableGravity(true);

		MeshComponent->BodyInstance.SetCollisionEnabled(ECollisionEnabled::NoCollision, false);
		MeshComponent->SetCollisionProfileName(NAME_CharacterMeshProfile);
		MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		MeshComponent->SetCollisionObjectType(ECC_Pawn);
		if (CapsuleComp)
		{
			const FTransform ActorTransform = GetActorTransform();
			MeshComponent->SetWorldLocationAndRotationNoPhysics(
				ActorTransform.TransformPositionNoScale(GetBaseTranslationOffset()),
				ActorTransform.TransformRotation(GetBaseRotationOffset()).Rotator());
			MeshComponent->AttachToComponent(CapsuleComp, FAttachmentTransformRules::KeepWorldTransform);
		}

		if (MeshComponent->ShouldUseUpdateRateOptimizations())
		{
			MeshComponent->bEnableUpdateRateOptimizations = false;

			if (UWorld* World = GetWorld())
			{
				World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
				{
					if (USkeletalMeshComponent* LocalMesh = GetMesh())
					{
						LocalMesh->bEnableUpdateRateOptimizations = true;
					}
				}));
			}
		}
	}

	if (CapsuleComp)
	{
		ConfigureDamageCollision();
	}

	if (MoveComp)
	{
		MoveComp->NetworkSmoothingMode = ENetworkSmoothingMode::Exponential;
		MoveComp->bIgnoreClientMovementErrorChecksAndCorrection = false;
		if (!bIsDead)
		{
			MoveComp->SetMovementMode(MOVE_Walking);
		}
	}

	bDeathRagdollActive = false;
	bVehicleImpactRagdollActive = false;
	DeathRagdollTargetLocation = FVector::ZeroVector;
	DeathRagdollBodyName = NAME_None;
	RagdollingState = FRagdollingState();

	if (MeshComponent)
	{
		ApplyGASPPresentationDefaults();
		UpdateCrowdWardrobeVisibilityState();
	}
}

void AMassGASPNPCCharacter::LoadDefaultVehicleImpactGetUpMontages()
{
	if (!VehicleImpactGetUpMontageBack)
	{
		VehicleImpactGetUpMontageBack = LoadObject<UAnimMontage>(nullptr, MassGASPNPCPaths::DefaultGetUpBackMontage);
	}

	if (!VehicleImpactGetUpMontageFront)
	{
		VehicleImpactGetUpMontageFront = LoadObject<UAnimMontage>(nullptr, MassGASPNPCPaths::DefaultGetUpFrontMontage);
	}
}

UAnimMontage* AMassGASPNPCCharacter::SelectVehicleImpactGetUpMontage(const bool bRagdollFacingUpward) const
{
	return bRagdollFacingUpward ? VehicleImpactGetUpMontageBack.Get() : VehicleImpactGetUpMontageFront.Get();
}

void AMassGASPNPCCharacter::ApplyVehicleImpactVelocityChange(const FVector& ImpactVelocityChange)
{
	USkeletalMeshComponent* MeshComponent = GetMesh();
	if (!MeshComponent || ImpactVelocityChange.IsNearlyZero())
	{
		return;
	}

	const FName ImpulseBoneName = DeathRagdollBodyName.IsNone() ? ResolveDeathRagdollBodyName(MeshComponent) : DeathRagdollBodyName;
	if (ImpulseBoneName.IsNone())
	{
		return;
	}

	FBodyInstance* RagdollBodyInstance = MeshComponent->GetBodyInstance(ImpulseBoneName);
	if (!RagdollBodyInstance || !RagdollBodyInstance->IsValidBodyInstance())
	{
		return;
	}

	MeshComponent->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	MeshComponent->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	MeshComponent->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Ignore);
	MeshComponent->WakeAllRigidBodies();

	RagdollingState.SpeedLimitFrameTimeRemaining = 0;
	RagdollingState.SpeedLimit = 0.0f;
	RagdollingState.Velocity += ImpactVelocityChange;

	MeshComponent->AddImpulseToAllBodiesBelow(ImpactVelocityChange, ImpulseBoneName, true, true);
}

bool AMassGASPNPCCharacter::StopVehicleImpactRagdoll()
{
	if (!bVehicleImpactRagdollActive || bIsDead || !bDeathRagdollActive)
	{
		return false;
	}

	USkeletalMeshComponent* MeshComponent = GetMesh();
	UCapsuleComponent* CapsuleComp = GetCapsuleComponent();
	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	if (!MeshComponent || !CapsuleComp || !MoveComp)
	{
		return false;
	}

	const FName ActiveRagdollBodyName = DeathRagdollBodyName.IsNone()
		? ResolveDeathRagdollBodyName(MeshComponent)
		: DeathRagdollBodyName;
	if (ActiveRagdollBodyName.IsNone())
	{
		return false;
	}

	LoadDefaultVehicleImpactGetUpMontages();

	UGASPAnimInstance* GASPAnimInstance = Cast<UGASPAnimInstance>(MeshComponent->GetAnimInstance());
	FPoseSnapshot* FinalRagdollPose = nullptr;
	FTransform PelvisTransform = MeshComponent->GetSocketTransform(ActiveRagdollBodyName);
	if (GASPAnimInstance && MeshComponent->GetSkinnedAsset())
	{
		FinalRagdollPose = &GASPAnimInstance->SnapshotFinalRagdollPose();
	}

	MeshComponent->bUpdateJointsFromAnimation = false;
	MeshComponent->bBlendPhysics = false;
	MeshComponent->SetAllBodiesBelowPhysicsBlendWeight(ActiveRagdollBodyName, 0.0f, false, true);
	MeshComponent->SetAllBodiesSimulatePhysics(false);
	MeshComponent->SetSimulatePhysics(false);
	MeshComponent->SetEnableGravity(true);
	MeshComponent->BodyInstance.SetCollisionEnabled(ECollisionEnabled::NoCollision, false);
	MeshComponent->SetCollisionProfileName(NAME_CharacterMeshProfile);
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MeshComponent->SetCollisionObjectType(ECC_Pawn);

	ConfigureDamageCollision();
	MoveComp->NetworkSmoothingMode = ENetworkSmoothingMode::Exponential;
	MoveComp->bIgnoreClientMovementErrorChecksAndCorrection = false;

	bool bGrounded = false;
	const FVector NewActorLocation = TraceDeathRagdollGround(bGrounded);
	const FRotator PelvisRotation = PelvisTransform.Rotator();
	const bool bRagdollFacingUpward = FMath::UnwindDegrees(PelvisRotation.Roll) <= 0.0f;
	FRotator NewActorRotation = GetActorRotation();
	NewActorRotation.Yaw = bRagdollFacingUpward ? PelvisRotation.Yaw - 180.0f : PelvisRotation.Yaw;

	SetActorLocationAndRotation(NewActorLocation, NewActorRotation, false, nullptr, ETeleportType::TeleportPhysics);

	const FTransform ActorTransform = GetActorTransform();
	MeshComponent->SetWorldLocationAndRotationNoPhysics(
		ActorTransform.TransformPositionNoScale(GetBaseTranslationOffset()),
		ActorTransform.TransformRotation(GetBaseRotationOffset()).Rotator());
	MeshComponent->AttachToComponent(CapsuleComp, FAttachmentTransformRules::KeepWorldTransform);

	if (FinalRagdollPose && MeshComponent->GetSkinnedAsset())
	{
		const FReferenceSkeleton& ReferenceSkeleton = MeshComponent->GetSkinnedAsset()->GetRefSkeleton();
		const int32 PelvisBoneIndex = ReferenceSkeleton.FindBoneIndex(ActiveRagdollBodyName);
		if (PelvisBoneIndex >= 0 && FinalRagdollPose->LocalTransforms.IsValidIndex(PelvisBoneIndex))
		{
			FinalRagdollPose->LocalTransforms[PelvisBoneIndex] = PelvisTransform.GetRelativeTransform(
				MeshComponent->GetComponentTransform());
		}
	}

	if (MeshComponent->ShouldUseUpdateRateOptimizations())
	{
		MeshComponent->bEnableUpdateRateOptimizations = false;
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				if (USkeletalMeshComponent* LocalMesh = GetMesh())
				{
					LocalMesh->bEnableUpdateRateOptimizations = true;
				}
			}));
		}
	}

	if (bGrounded)
	{
		MoveComp->SetMovementMode(MOVE_Walking);
		if (GASPAnimInstance)
		{
			if (UAnimMontage* GetUpMontage = SelectVehicleImpactGetUpMontage(bRagdollFacingUpward))
			{
				GASPAnimInstance->Montage_Play(GetUpMontage);
			}
		}
	}
	else
	{
		MoveComp->SetMovementMode(MOVE_Falling);
		MoveComp->Velocity = RagdollingState.Velocity;
	}

	bDeathRagdollActive = false;
	bVehicleImpactRagdollActive = false;
	DeathRagdollTargetLocation = FVector::ZeroVector;
	DeathRagdollBodyName = NAME_None;
	RagdollingState = FRagdollingState();
	LocomotionAction = FGameplayTag::EmptyTag;

	ReleaseMassMovementAfterReaction();
	ApplyGASPPresentationDefaults();
	ApplyCrowdWardrobePerformanceDefaults();
	UpdateCrowdWardrobeVisibilityState();
	RefreshGASPLinkedLayers(true);
	RefreshGASPAnimationDrivingState(0.0f);
	return true;
}

void AMassGASPNPCCharacter::RecoverFromVehicleImpactRagdoll()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(VehicleImpactRagdollRecoveryTimerHandle);
	}

	if (!StopVehicleImpactRagdoll() && !bIsDead)
	{
		bVehicleImpactRagdollActive = false;
		ApplyCrowdWardrobePerformanceDefaults();
		UpdateCrowdWardrobeVisibilityState();
	}
}

void AMassGASPNPCCharacter::Die(const FDamageEvent* DamageEvent, const float KillingDamage)
{
	if (bIsDead)
	{
		return;
	}

	

	StopActiveReactionAnimation(0.05f);
	UnlockMovementAfterReaction();
	ResetCrowdPassReactState();
	bIsDead = true;
	bVehicleImpactRagdollActive = bPendingVehicleImpactDeathRagdoll;
	bPendingVehicleImpactDeathRagdoll = false;
	bCachedMassStateFlee = false;
	bCachedMassStateDead = true;
	bCachedMassStateSurrender = false;
	CachedMassBehaviorState = ENPCMassBehaviorState::Dead;
	CachedMassDesiredReaction = ECrowdResolvedReaction::None;
	CurrentHealth = 0.0f;
	StopInjuredBloodVFX(true);
	ClearLifecycleTimers();
	CacheDeathDespawnImpactData(DamageEvent);
	StopMovementForDeath();
	SetCanBeDamaged(false);
	SpawnDeathDrop();

	FMassEntityManager* EntityManager = nullptr;
	if (TryGetMassEntityManager(EntityManager))
	{
		const FMassEntityView EntityView(*EntityManager, MassEntityHandle);
		const FNPCMassBehaviorParameters* CoreParams = EntityView.GetConstSharedFragmentDataPtr<FNPCMassBehaviorParameters>();
		const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;

		if (FNPCMassStateFragment* CoreState = EntityManager->GetFragmentDataPtr<FNPCMassStateFragment>(MassEntityHandle))
		{
			CoreState->PreviousState = CoreState->CurrentState;
			CoreState->CurrentState = ENPCMassBehaviorState::Dead;
			CoreState->LastReason = ENPCMassDecisionReason::DamageTaken;
			CoreState->StateEnteredTime = Now;
			CoreState->LastTransitionTime = Now;
			CoreState->bTransitionLocked = true;
			CoreState->TransitionLockEndTime = TNumericLimits<float>::Max();
		}

		if (FNPCMassIntentFragment* Intent = EntityManager->GetFragmentDataPtr<FNPCMassIntentFragment>(MassEntityHandle))
		{
			Intent->PreviousIntent = Intent->CurrentIntent;
			Intent->CurrentIntent = ENPCMassBehaviorIntent::None;
			Intent->MoveTarget = FVector::ZeroVector;
			Intent->bHasMoveTarget = false;
			Intent->LastIntentChangeTime = Now;
			Intent->IntentCooldownEndTime = Now;
			Intent->PostFleeAvoidLocation = FVector::ZeroVector;
			Intent->PostFleeAvoidUntilTime = 0.0f;
			Intent->bHasPostFleeAvoidLocation = false;
		}

		if (FNPCMassThreatFragment* CoreThreat = EntityManager->GetFragmentDataPtr<FNPCMassThreatFragment>(MassEntityHandle))
		{
			CoreThreat->ActiveStimulus = ENPCThreatStimulusType::None;
			CoreThreat->SourceActor.Reset();
			CoreThreat->LastKnownThreatLocation = GetActorLocation();
			CoreThreat->StimulusStrength = 0.0f;
			CoreThreat->CurrentFear = CoreParams ? CoreParams->MinimumFear : 0.0f;
		CoreThreat->PendingFear = 0.0f;
		CoreThreat->LastStimulusTime = -1.0f;
		CoreThreat->LastFearUpdateTime = Now;
		CoreThreat->bThreatActive = false;
		CoreThreat->AlertHandledDecisionSerial = 0;
		}

		if (FNPCMassDecisionFragment* CoreDecision = EntityManager->GetFragmentDataPtr<FNPCMassDecisionFragment>(MassEntityHandle))
		{
			CoreDecision->SerialNumber += 1;
			CoreDecision->NextDecisionAllowedTime = Now;
			CoreDecision->LastDecisionTime = Now;
		}

		if (FCrowdReactionFragment* Reaction = EntityManager->GetFragmentDataPtr<FCrowdReactionFragment>(MassEntityHandle))
		{
			ResetCrowdReactionRequestState(*Reaction);
		}

		SignalStateTreeDecisionTick(*this, *EntityManager, MassEntityHandle, TEXT("Died"));
	}

	if (!bDeathRagdollActive && !StartDeathRagdoll(DamageEvent, KillingDamage))
	{
		DisableDeathCollision();
	}
	else
	{
		UpdateCrowdWardrobeVisibilityState();
	}

	if (UWorld* World = GetWorld())
	{
		MassDeathFinalizeTimerHandle = World->GetTimerManager().SetTimerForNextTick(this, &AMassGASPNPCCharacter::TryFinalizeMassDeath);
	}

	ScheduleDeathDespawn();
}
