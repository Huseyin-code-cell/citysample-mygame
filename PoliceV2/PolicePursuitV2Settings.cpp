#include "MyGame/PoliceV2/PolicePursuitV2Settings.h"

#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "MyGame/Npc/NPCOutfitSetDataAsset.h"
#include "MyGame/PoliceV2/PoliceTrafficCrowdProfile.h"
#include "MyGame/PoliceV2/PoliceVehicleBehaviorProfile.h"
#include "MyGame/PoliceV2/PoliceVehiclePoolProfile.h"
#include "MyGame/PoliceV2/PoliceWantedResponseProfile.h"
#include "UObject/SoftObjectPath.h"

UPolicePursuitV2Settings::UPolicePursuitV2Settings()
{
	DefaultPoliceVehicleClass = TSoftClassPtr<ACitySampleVehicleBase>(
		FSoftClassPath(TEXT("/Game/Vehicle/vehCar_vehicle13/BP_vehCar_vehicle13_Sandbox.BP_vehCar_vehicle13_Sandbox_C")));
	DefaultPoliceCombatClass = TSoftClassPtr<ACombatNPCCharacter>(
		FSoftClassPath(TEXT("/Game/GAME/NPC/CombatNPC/BP_Combat_NPC_Police.BP_Combat_NPC_Police_C")));
	DefaultPoliceDriverExitMontage = TSoftObjectPtr<UAnimMontage>(
		FSoftObjectPath(TEXT("/Game/GAME/Character/Anims/VehicleAnims/Vehicle_HeroCar_Exit_Montage.Vehicle_HeroCar_Exit_Montage")));
	DefaultPoliceSeatedLoopAnimation = TSoftObjectPtr<UAnimSequenceBase>(
		FSoftObjectPath(TEXT("/Game/GAME/Character/Anims/VehicleAnims/Vehicle_HeroCar_Loop.Vehicle_HeroCar_Loop")));
	PoliceDismountOutfitSet = TSoftObjectPtr<UNPCOutfitSetDataAsset>(
		FSoftObjectPath(TEXT("/Game/GAME/NPC/System/DA_NPCOUTFİT.DA_NPCOUTFİT")));
	DefaultSirenSound = TSoftObjectPtr<USoundBase>(
		FSoftObjectPath(TEXT("/Game/GAME/Sound/PoliceSiren/Police_Siren.Police_Siren")));
	DefaultVehiclePoolProfile = TSoftObjectPtr<UPoliceVehiclePoolProfile>(
		FSoftObjectPath(TEXT("/Game/GAME/Police/Data/DA_PoliceVehiclePoolProfile.DA_PoliceVehiclePoolProfile")));

	MountedSearchEffectNameTokens =
	{
		FName(TEXT("Flashlight")),
		FName(TEXT("FlashLight")),
		FName(TEXT("Search")),
		FName(TEXT("Spot")),
		FName(TEXT("Spotlight")),
		FName(TEXT("Beam"))
	};
}

const UPolicePursuitV2Settings* UPolicePursuitV2Settings::Get()
{
	return GetDefault<UPolicePursuitV2Settings>();
}

FName UPolicePursuitV2Settings::GetCategoryName() const
{
	return TEXT("Game");
}

#if WITH_EDITOR
FText UPolicePursuitV2Settings::GetSectionText() const
{
	return FText::FromString(TEXT("Police Pursuit V2"));
}

FText UPolicePursuitV2Settings::GetSectionDescription() const
{
	return FText::FromString(TEXT("Runtime police pursuit, siren, traffic, and response tuning."));
}
#endif

const UPoliceWantedResponseProfile* UPolicePursuitV2Settings::ResolveWantedResponseProfile() const
{
	if (const UPoliceWantedResponseProfile* LoadedProfile = DefaultWantedResponseProfile.LoadSynchronous())
	{
		return LoadedProfile;
	}

	return GetDefault<UPoliceWantedResponseProfile>();
}

const UPoliceVehicleBehaviorProfile* UPolicePursuitV2Settings::ResolveVehicleBehaviorProfile() const
{
	if (const UPoliceVehicleBehaviorProfile* LoadedProfile = DefaultVehicleBehaviorProfile.LoadSynchronous())
	{
		return LoadedProfile;
	}

	return GetDefault<UPoliceVehicleBehaviorProfile>();
}

const UPoliceTrafficCrowdProfile* UPolicePursuitV2Settings::ResolveTrafficCrowdProfile() const
{
	if (const UPoliceTrafficCrowdProfile* LoadedProfile = DefaultTrafficCrowdProfile.LoadSynchronous())
	{
		return LoadedProfile;
	}

	return GetDefault<UPoliceTrafficCrowdProfile>();
}

const UPoliceVehiclePoolProfile* UPolicePursuitV2Settings::ResolveVehiclePoolProfile() const
{
	if (const UPoliceVehiclePoolProfile* LoadedProfile = DefaultVehiclePoolProfile.LoadSynchronous())
	{
		return LoadedProfile;
	}

	return GetDefault<UPoliceVehiclePoolProfile>();
}
