#include "MyGame/Weapon/WeaponDefinition.h"

#include "MyGame/Weapon/Actors/MineActor.h"
#include "MyGame/Weapon/Actors/MineTrajectoryPreviewActor.h"

UMineWeaponDefinition::UMineWeaponDefinition()
{
	WeaponId = TEXT("Mine");
	DisplayName = FText::FromString(TEXT("Mine"));
	PreferredSlotIndex = 3;
	PresentationState = EWeaponState::Unarmed;
	WeaponUsageType = EWeaponUsageType::ThrowableMine;
	FireMode = EWeaponFireMode::SemiAutomatic;
	MagazineCapacity = 3;
	InitialReserveAmmo = 0;
	FireInterval = 0.45f;
	FireAlignmentHalfAngleDegrees = 180.0f;
	AimCameraBoomArmLength = 260.0f;

	MineConfig.MineActorClass = AMineActor::StaticClass();
	MineConfig.PreviewActorClass = AMineTrajectoryPreviewActor::StaticClass();
	MineConfig.bCanTriggerOnOwner = true;
	MineConfig.AutoExplosionDelaySeconds = 8.0f;
}
