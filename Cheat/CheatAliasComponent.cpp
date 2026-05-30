#include "MyGame/Cheat/CheatAliasComponent.h"

#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "MyGame/Cheat/CheatAliasDataAsset.h"
#include "MyGame/Character/MyGASPCharacter.h"
#include "MyGame/Crime/CrimeSubsystem.h"
#include "MyGame/Weapon/Components/WeaponInventoryComponent.h"

namespace
{
const TCHAR* CheatAliasActionToString(const ECheatAliasAction Action)
{
	switch (Action)
	{
	case ECheatAliasAction::DroneOlustur:
		return TEXT("DroneOlustur");
	case ECheatAliasAction::DronelariYokEt:
		return TEXT("DronelariYokEt");
	case ECheatAliasAction::YildizSeviyesi1:
		return TEXT("YildizSeviyesi1");
	case ECheatAliasAction::YildizSeviyesi2:
		return TEXT("YildizSeviyesi2");
	case ECheatAliasAction::YildizSeviyesi3:
		return TEXT("YildizSeviyesi3");
	case ECheatAliasAction::YildizSeviyesi4:
		return TEXT("YildizSeviyesi4");
	case ECheatAliasAction::YildizSeviyesi5:
		return TEXT("YildizSeviyesi5");
	case ECheatAliasAction::YildiziTemizle:
		return TEXT("YildiziTemizle");
	case ECheatAliasAction::CaniDoldur:
		return TEXT("CaniDoldur");
	case ECheatAliasAction::OyuncuyaOnHasarVer:
		return TEXT("OyuncuyaOnHasarVer");
	case ECheatAliasAction::AktifSilahSarjorDoldur:
		return TEXT("AktifSilahSarjorDoldur");
	case ECheatAliasAction::AktifSilahMermisiniDoldur:
		return TEXT("AktifSilahMermisiniDoldur");
	case ECheatAliasAction::TumSilahMermileriniDoldur:
		return TEXT("TumSilahMermileriniDoldur");
	default:
		return TEXT("None");
	}
}

void AddKeyboardPairs(TArray<TPair<FKey, TCHAR>>& OutPairs)
{
	OutPairs.Emplace(EKeys::A, TEXT('A'));
	OutPairs.Emplace(EKeys::B, TEXT('B'));
	OutPairs.Emplace(EKeys::C, TEXT('C'));
	OutPairs.Emplace(EKeys::D, TEXT('D'));
	OutPairs.Emplace(EKeys::E, TEXT('E'));
	OutPairs.Emplace(EKeys::F, TEXT('F'));
	OutPairs.Emplace(EKeys::G, TEXT('G'));
	OutPairs.Emplace(EKeys::H, TEXT('H'));
	OutPairs.Emplace(EKeys::I, TEXT('I'));
	OutPairs.Emplace(EKeys::J, TEXT('J'));
	OutPairs.Emplace(EKeys::K, TEXT('K'));
	OutPairs.Emplace(EKeys::L, TEXT('L'));
	OutPairs.Emplace(EKeys::M, TEXT('M'));
	OutPairs.Emplace(EKeys::N, TEXT('N'));
	OutPairs.Emplace(EKeys::O, TEXT('O'));
	OutPairs.Emplace(EKeys::P, TEXT('P'));
	OutPairs.Emplace(EKeys::Q, TEXT('Q'));
	OutPairs.Emplace(EKeys::R, TEXT('R'));
	OutPairs.Emplace(EKeys::S, TEXT('S'));
	OutPairs.Emplace(EKeys::T, TEXT('T'));
	OutPairs.Emplace(EKeys::U, TEXT('U'));
	OutPairs.Emplace(EKeys::V, TEXT('V'));
	OutPairs.Emplace(EKeys::W, TEXT('W'));
	OutPairs.Emplace(EKeys::X, TEXT('X'));
	OutPairs.Emplace(EKeys::Y, TEXT('Y'));
	OutPairs.Emplace(EKeys::Z, TEXT('Z'));
	OutPairs.Emplace(EKeys::Zero, TEXT('0'));
	OutPairs.Emplace(EKeys::One, TEXT('1'));
	OutPairs.Emplace(EKeys::Two, TEXT('2'));
	OutPairs.Emplace(EKeys::Three, TEXT('3'));
	OutPairs.Emplace(EKeys::Four, TEXT('4'));
	OutPairs.Emplace(EKeys::Five, TEXT('5'));
	OutPairs.Emplace(EKeys::Six, TEXT('6'));
	OutPairs.Emplace(EKeys::Seven, TEXT('7'));
	OutPairs.Emplace(EKeys::Eight, TEXT('8'));
	OutPairs.Emplace(EKeys::Nine, TEXT('9'));
}

FString SanitizeCheatAliasLogField(FString Value)
{
	Value.ReplaceInline(TEXT("\t"), TEXT(" "));
	Value.ReplaceInline(TEXT("\r"), TEXT(" "));
	Value.ReplaceInline(TEXT("\n"), TEXT(" "));
	return Value;
}
}

UCheatAliasComponent::UCheatAliasComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	DefaultAliasDataAsset = TSoftObjectPtr<UCheatAliasDataAsset>(
		FSoftObjectPath(TEXT("/Game/GAME/Cheat/DA_CheatAliases.DA_CheatAliases")));
}

void UCheatAliasComponent::BeginPlay()
{
	Super::BeginPlay();

	BuildFallbackEntries();

	if (!AliasDataAsset && !DefaultAliasDataAsset.IsNull())
	{
		AliasDataAsset = DefaultAliasDataAsset.LoadSynchronous();
	}

	AppendCheatAliasLog(
		TEXT("BeginPlay"),
		FString::Printf(TEXT("owner=%s dataAsset=%s"), *GetNameSafe(GetOwner()), *GetNameSafe(AliasDataAsset)));
}

void UCheatAliasComponent::TickComponent(
	const float DeltaTime,
	const ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	(void)DeltaTime;
	if (!bEnableCheatAliases)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (InputBufferTimeoutSeconds > 0.0f &&
		!CurrentInputBuffer.IsEmpty() &&
		World->GetTimeSeconds() - LastInputTimeSeconds > InputBufferTimeoutSeconds)
	{
		CurrentInputBuffer.Reset();
	}

	PollKeyboardInput();
}

void UCheatAliasComponent::PushCheatText(const FString& Text)
{
	for (int32 CharacterIndex = 0; CharacterIndex < Text.Len(); ++CharacterIndex)
	{
		PushCheatCharacter(Text[CharacterIndex]);
	}
}

bool UCheatAliasComponent::ExecuteAliasText(const FString& Text)
{
	const FString NormalizedText = NormalizeAliasText(Text);
	if (NormalizedText.IsEmpty())
	{
		return false;
	}

	for (const FCheatAliasEntry& Entry : ResolveEntries())
	{
		if (NormalizeAliasText(Entry.Text) == NormalizedText)
		{
			return ExecuteEntry(Entry);
		}
	}

	AppendCheatAliasLog(TEXT("AliasNotFound"), FString::Printf(TEXT("text=%s"), *NormalizedText));
	return false;
}

bool UCheatAliasComponent::ExecuteAction(const ECheatAliasAction Action, FString& OutResult)
{
	OutResult.Reset();
	UWorld* World = GetWorld();
	if (!World || Action == ECheatAliasAction::None)
	{
		OutResult = TEXT("InvalidWorldOrAction");
		return false;
	}

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn().Get() : UGameplayStatics::GetPlayerPawn(this, 0);
	AMyGASPCharacter* PlayerCharacter = Cast<AMyGASPCharacter>(PlayerPawn);
	if (!PlayerCharacter)
	{
		PlayerCharacter = Cast<AMyGASPCharacter>(GetOwner());
	}

	switch (Action)
	{
	case ECheatAliasAction::DroneOlustur:
	{
		OutResult = TEXT("PoliceDroneSystemRemoved");
		return false;
	}
	case ECheatAliasAction::DronelariYokEt:
	{
		OutResult = TEXT("PoliceDroneSystemRemoved");
		return false;
	}
	case ECheatAliasAction::YildizSeviyesi1:
	case ECheatAliasAction::YildizSeviyesi2:
	case ECheatAliasAction::YildizSeviyesi3:
	case ECheatAliasAction::YildizSeviyesi4:
	case ECheatAliasAction::YildizSeviyesi5:
	{
		UCrimeSubsystem* CrimeSubsystem = World->GetSubsystem<UCrimeSubsystem>();
		if (!CrimeSubsystem)
		{
			OutResult = TEXT("WantedMissingCrimeSubsystem");
			return false;
		}

		const int32 WantedLevel =
			Action == ECheatAliasAction::YildizSeviyesi1 ? 1 :
			Action == ECheatAliasAction::YildizSeviyesi2 ? 2 :
			Action == ECheatAliasAction::YildizSeviyesi3 ? 3 :
			Action == ECheatAliasAction::YildizSeviyesi4 ? 4 : 5;
		CrimeSubsystem->CheatSetWantedLevel(WantedLevel);
		OutResult = FString::Printf(TEXT("WantedSet=%d"), WantedLevel);
		return true;
	}
	case ECheatAliasAction::YildiziTemizle:
	{
		UCrimeSubsystem* CrimeSubsystem = World->GetSubsystem<UCrimeSubsystem>();
		if (!CrimeSubsystem)
		{
			OutResult = TEXT("WantedClearMissingCrimeSubsystem");
			return false;
		}

		CrimeSubsystem->CheatClearWanted();
		OutResult = TEXT("WantedCleared");
		return true;
	}
	case ECheatAliasAction::CaniDoldur:
	{
		if (!PlayerCharacter)
		{
			OutResult = TEXT("HealMissingPlayerCharacter");
			return false;
		}

		const float AppliedHeal = PlayerCharacter->RestoreHealth(PlayerCharacter->GetMaxHealth());
		OutResult = FString::Printf(TEXT("HealApplied=%.1f"), AppliedHeal);
		return AppliedHeal > 0.0f || PlayerCharacter->GetHealthPercent() >= 1.0f;
	}
	case ECheatAliasAction::OyuncuyaOnHasarVer:
	{
		if (!PlayerCharacter)
		{
			OutResult = TEXT("DamageMissingPlayerCharacter");
			return false;
		}

		FDamageEvent DamageEvent;
		const float AppliedDamage = PlayerCharacter->TakeDamage(10.0f, DamageEvent, PlayerController, GetOwner());
		OutResult = FString::Printf(TEXT("DamageApplied=%.1f"), AppliedDamage);
		return AppliedDamage > 0.0f;
	}
	case ECheatAliasAction::AktifSilahSarjorDoldur:
	{
		UWeaponInventoryComponent* WeaponInventory = PlayerCharacter
			? PlayerCharacter->FindComponentByClass<UWeaponInventoryComponent>()
			: nullptr;
		if (!WeaponInventory)
		{
			OutResult = TEXT("ReloadMissingWeaponInventory");
			return false;
		}

		const bool bReloaded = WeaponInventory->ReloadActiveWeapon();
		OutResult = bReloaded ? TEXT("Reloaded") : TEXT("ReloadFailed");
		return bReloaded;
	}
	case ECheatAliasAction::AktifSilahMermisiniDoldur:
	{
		UWeaponInventoryComponent* WeaponInventory = PlayerCharacter
			? PlayerCharacter->FindComponentByClass<UWeaponInventoryComponent>()
			: nullptr;
		if (!WeaponInventory)
		{
			OutResult = TEXT("FullAmmoCurrentMissingWeaponInventory");
			return false;
		}

		const bool bFilled = WeaponInventory->CheatFillActiveWeaponAmmo();
		OutResult = bFilled ? TEXT("FullAmmoCurrent") : TEXT("FullAmmoCurrentFailed");
		return bFilled;
	}
	case ECheatAliasAction::TumSilahMermileriniDoldur:
	{
		UWeaponInventoryComponent* WeaponInventory = PlayerCharacter
			? PlayerCharacter->FindComponentByClass<UWeaponInventoryComponent>()
			: nullptr;
		if (!WeaponInventory)
		{
			OutResult = TEXT("FullAmmoAllMissingWeaponInventory");
			return false;
		}

		const bool bFilled = WeaponInventory->CheatFillAllWeaponAmmo();
		OutResult = bFilled ? TEXT("FullAmmoAll") : TEXT("FullAmmoAllFailed");
		return bFilled;
	}
	default:
		OutResult = TEXT("UnsupportedAction");
		return false;
	}
}

void UCheatAliasComponent::PollKeyboardInput()
{
	if (!bListenForKeyboardInput)
	{
		return;
	}

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	if (!PlayerController)
	{
		return;
	}

	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (OwnerPawn && PlayerController->GetPawn() != OwnerPawn)
	{
		return;
	}

	if (PlayerController->WasInputKeyJustPressed(EKeys::BackSpace) && CurrentInputBuffer.Len() > 0)
	{
		CurrentInputBuffer.LeftChopInline(1);
		LastInputTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : LastInputTimeSeconds;
		return;
	}

	if (PlayerController->WasInputKeyJustPressed(EKeys::Escape))
	{
		CurrentInputBuffer.Reset();
		return;
	}

	TArray<TPair<FKey, TCHAR>> KeyPairs;
	KeyPairs.Reserve(36);
	AddKeyboardPairs(KeyPairs);

	for (const TPair<FKey, TCHAR>& KeyPair : KeyPairs)
	{
		if (PlayerController->WasInputKeyJustPressed(KeyPair.Key))
		{
			PushCheatCharacter(KeyPair.Value);
		}
	}
}

void UCheatAliasComponent::PushCheatCharacter(const TCHAR Character)
{
	const FString NormalizedCharacter = NormalizeAliasText(FString::Chr(Character));
	if (NormalizedCharacter.IsEmpty())
	{
		return;
	}

	CurrentInputBuffer += NormalizedCharacter;
	const int32 ClampedMaxLength = FMath::Clamp(MaxInputBufferLength, 4, 64);
	if (CurrentInputBuffer.Len() > ClampedMaxLength)
	{
		CurrentInputBuffer = CurrentInputBuffer.Right(ClampedMaxLength);
	}

	LastInputTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : LastInputTimeSeconds;
	TryExecuteMatchingAlias();
}

bool UCheatAliasComponent::TryExecuteMatchingAlias()
{
	const FString NormalizedBuffer = NormalizeAliasText(CurrentInputBuffer);
	if (NormalizedBuffer.IsEmpty())
	{
		return false;
	}

	for (const FCheatAliasEntry& Entry : ResolveEntries())
	{
		const FString NormalizedAlias = NormalizeAliasText(Entry.Text);
		if (!NormalizedAlias.IsEmpty() && NormalizedBuffer.EndsWith(NormalizedAlias))
		{
			const bool bSucceeded = ExecuteEntry(Entry);
			CurrentInputBuffer.Reset();
			return bSucceeded;
		}
	}

	return false;
}

bool UCheatAliasComponent::ExecuteEntry(const FCheatAliasEntry& Entry)
{
	FString Result;
	const bool bSucceeded = ExecuteAction(Entry.Action, Result);
	AppendCheatAliasLog(
		bSucceeded ? TEXT("AliasExecuted") : TEXT("AliasFailed"),
		FString::Printf(
			TEXT("text=%s action=%s result=%s"),
			*Entry.Text,
			CheatAliasActionToString(Entry.Action),
			*Result));
	OnCheatAliasExecuted.Broadcast(Entry.Text, Entry.Action, bSucceeded);
	return bSucceeded;
}

const TArray<FCheatAliasEntry>& UCheatAliasComponent::ResolveEntries()
{
	if (AliasDataAsset && !AliasDataAsset->Entries.IsEmpty())
	{
		return AliasDataAsset->Entries;
	}

	return FallbackEntries;
}

void UCheatAliasComponent::BuildFallbackEntries()
{
	FallbackEntries.Reset();
	FallbackEntries.Add({ TEXT("DRONE"), ECheatAliasAction::DroneOlustur });
	FallbackEntries.Add({ TEXT("KILLDRONE"), ECheatAliasAction::DronelariYokEt });
	FallbackEntries.Add({ TEXT("COPS1"), ECheatAliasAction::YildizSeviyesi1 });
	FallbackEntries.Add({ TEXT("COPS2"), ECheatAliasAction::YildizSeviyesi2 });
	FallbackEntries.Add({ TEXT("COPS3"), ECheatAliasAction::YildizSeviyesi3 });
	FallbackEntries.Add({ TEXT("COPS4"), ECheatAliasAction::YildizSeviyesi4 });
	FallbackEntries.Add({ TEXT("COPS5"), ECheatAliasAction::YildizSeviyesi5 });
	FallbackEntries.Add({ TEXT("CLEAR"), ECheatAliasAction::YildiziTemizle });
	FallbackEntries.Add({ TEXT("HEAL"), ECheatAliasAction::CaniDoldur });
	FallbackEntries.Add({ TEXT("HURT"), ECheatAliasAction::OyuncuyaOnHasarVer });
	FallbackEntries.Add({ TEXT("RELOAD"), ECheatAliasAction::AktifSilahSarjorDoldur });
	FallbackEntries.Add({ TEXT("AMMO"), ECheatAliasAction::TumSilahMermileriniDoldur });
}

void UCheatAliasComponent::AppendCheatAliasLog(const FString& EventName, const FString& Details) const
{
	if (!bEnableCheatAliasFileLog)
	{
		return;
	}

	const FString CheatLogFilePath = ResolveCheatAliasLogPath();
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(CheatLogFilePath), true);

	if (IFileManager::Get().FileSize(*CheatLogFilePath) <= 0)
	{
		FFileHelper::SaveStringToFile(
			TEXT("time\towner\tevent\tbuffer\tdetails\n"),
			*CheatLogFilePath,
			FFileHelper::EEncodingOptions::AutoDetect,
			&IFileManager::Get(),
			0);
	}

	const float TimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	const FString Line = FString::Printf(
		TEXT("%.2f\t%s\t%s\t%s\t%s%s"),
		TimeSeconds,
		*SanitizeCheatAliasLogField(GetNameSafe(GetOwner())),
		*SanitizeCheatAliasLogField(EventName),
		*SanitizeCheatAliasLogField(CurrentInputBuffer),
		*SanitizeCheatAliasLogField(Details),
		LINE_TERMINATOR);

	FFileHelper::SaveStringToFile(
		Line,
		*CheatLogFilePath,
		FFileHelper::EEncodingOptions::AutoDetect,
		&IFileManager::Get(),
		FILEWRITE_Append);
}

FString UCheatAliasComponent::ResolveCheatAliasLogPath() const
{
	FString RelativePath = CheatAliasLogRelativePath;
	if (RelativePath.IsEmpty())
	{
		RelativePath = TEXT("AI/CheatAliases.log");
	}

	return FPaths::IsRelative(RelativePath)
		? FPaths::Combine(FPaths::ProjectSavedDir(), RelativePath)
		: RelativePath;
}

FString UCheatAliasComponent::NormalizeAliasText(const FString& Text)
{
	FString Result;
	Result.Reserve(Text.Len());

	const FString UpperText = Text.ToUpper();
	for (int32 CharacterIndex = 0; CharacterIndex < UpperText.Len(); ++CharacterIndex)
	{
		const TCHAR Character = UpperText[CharacterIndex];
		if ((Character >= TEXT('A') && Character <= TEXT('Z')) ||
			(Character >= TEXT('0') && Character <= TEXT('9')))
		{
			Result.AppendChar(Character);
		}
	}

	return Result;
}
