#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "MyGame/Npc/Mass/NPCMassBehaviorTypes.h"

#include "CrimeSettings.generated.h"

UCLASS(config=Game, defaultconfig, meta=(DisplayName="Crime (Suç)"))
class CITYSAMPLE_API UCrimeSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	static UCrimeSettings* GetMutable()
	{
		return GetMutableDefault<UCrimeSettings>();
	}

	UFUNCTION(BlueprintCallable)
	static const UCrimeSettings* Get()
	{
		return GetDefault<UCrimeSettings>();
	}

	UPROPERTY(config, EditAnywhere, Category = "Crime Events (Suç Olayları)", meta = (ClampMin = "0.0", DisplayName = "Heat Decay Per Second (Suç Isısı Azalma Hızı)"))
	float HeatDecayPerSecond = 4.0f;

	UPROPERTY(config, EditAnywhere, Category = "Crime Events (Suç Olayları)", meta = (ClampMin = "0.0", DisplayName = "Recent Event Retention Seconds (Son Olay Saklama Süresi)"))
	float RecentEventRetentionSeconds = 20.0f;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy", meta = (DisplayName = "Use Configured Crime Heat"))
	bool bUseConfiguredCrimeHeat = true;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy", meta = (ClampMin = "0.0"))
	float WeaponDrawnHeat = 10.0f;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy", meta = (ClampMin = "0.0"))
	float GunshotHeat = 4.0f;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy", meta = (ClampMin = "0.0"))
	float CivilianHitHeat = 45.0f;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy", meta = (ClampMin = "0.0"))
	float CivilianKilledHeat = 90.0f;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy", meta = (ClampMin = "0.0"))
	float PoliceHitHeat = 45.0f;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy", meta = (ClampMin = "0.0"))
	float PoliceKilledHeat = 110.0f;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy", meta = (ClampMin = "0.0"))
	float PoliceVehicleHitHeat = 20.0f;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy", meta = (ClampMin = "0.0"))
	float PoliceVehicleDestroyedHeat = 80.0f;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy", meta = (ClampMin = "0.0"))
	float PoliceVehicleStolenHeat = 20.0f;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy", meta = (ClampMin = "0.0"))
	float ExplosionHeat = 95.0f;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy", meta = (ClampMin = "0.0"))
	float WitnessReportHeat = 8.0f;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy", meta = (ClampMin = "0.0", ToolTip = "Heat thresholds for stars 1..5. Keep this sorted low to high."))
	TArray<float> WantedHeatThresholds = { 10.0f, 45.0f, 110.0f, 220.0f, 360.0f };

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy", meta = (ClampMin = "0.0", ToolTip = "Extra heat buffer before a star can drop. Prevents flicker around thresholds."))
	float WantedLevelDropHysteresisHeat = 6.0f;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy|Escalation Floors", meta = (ClampMin = "0", ClampMax = "5"))
	int32 PoliceHitMinimumWantedLevel = 3;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy|Escalation Floors", meta = (ClampMin = "0", ClampMax = "5"))
	int32 PoliceKilledMinimumWantedLevel = 3;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy|Escalation Floors", meta = (ClampMin = "0", ClampMax = "5"))
	int32 PoliceVehicleHitMinimumWantedLevel = 2;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy|Escalation Floors", meta = (ClampMin = "0", ClampMax = "5"))
	int32 PoliceVehicleDestroyedMinimumWantedLevel = 4;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy|Escalation Floors", meta = (ClampMin = "0", ClampMax = "5"))
	int32 PoliceVehicleStolenMinimumWantedLevel = 2;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy|Escalation Floors", meta = (ClampMin = "0.0", Units = "s"))
	float PoliceVehicleHitCrimeCooldownSeconds = 1.5f;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy", meta = (ToolTip = "When enabled, NPC/police events still create local stimulus, but only player-controlled instigators raise wanted heat."))
	bool bOnlyPlayerInstigatedEventsAffectWantedHeat = true;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy|Police Engagement")
	bool bEnablePoliceEngagementHold = true;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy|Police Engagement", meta = (ClampMin = "0", ClampMax = "5", ToolTip = "Minimum stars while police are actively chasing, firing at, or searching for the player."))
	int32 PoliceEngagementMinimumWantedLevel = 2;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy|Police Engagement", meta = (ClampMin = "0", ClampMax = "5", ToolTip = "Temporary heat floor for distant police sight/search pressure after the player is outside full combat range. Once heat reaches this floor, distant pressure releases so low wanted can clear."))
	int32 PoliceEngagementDistantMinimumWantedLevel = 1;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy|Police Engagement", meta = (ClampMin = "0.0", Units = "cm", ToolTip = "Police engagement reports inside this 2D distance apply full wanted pressure."))
	float PoliceEngagementFullPressureDistance = 6000.0f;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy|Police Engagement", meta = (ClampMin = "0.0", Units = "cm", ToolTip = "Police engagement reports beyond this 2D distance are ignored so long range line-of-sight does not restore stars by itself."))
	float PoliceEngagementMaxRefreshDistance = 10000.0f;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy|Police Engagement", meta = (ClampMin = "0.0", Units = "s", ToolTip = "How long wanted pressure remains held after the latest active police engagement signal."))
	float PoliceEngagementHoldSeconds = 12.0f;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy|Police Engagement", meta = (ClampMin = "0.0", Units = "s"))
	float PoliceEngagementLogIntervalSeconds = 1.5f;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy|Gunshot Burst")
	bool bUseGunshotBurstHeatModel = true;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy|Gunshot Burst", meta = (ClampMin = "0.0", Units = "s"))
	float GunshotBurstResetSeconds = 2.0f;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy|Gunshot Burst", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float GunshotRepeatHeatMultiplier = 0.55f;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy|Gunshot Burst", meta = (ClampMin = "0.0"))
	float GunshotMinHeatPerShot = 1.80f;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy|Gunshot Burst", meta = (ClampMin = "0.01", Units = "s"))
	float GunshotHeatWindowSeconds = 6.0f;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy|Gunshot Burst", meta = (ClampMin = "0.0"))
	float GunshotMaxHeatPerWindow = 56.0f;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy|Debug")
	bool bEnableCrimeDebugLog = true;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy|Debug")
	bool bClearCrimeDebugLogOnInitialize = true;

	UPROPERTY(config, EditAnywhere, Category = "Wanted Economy|Debug")
	FString CrimeDebugLogRelativePath = TEXT("AI/CrimeWanted.log");

	UPROPERTY(config, EditAnywhere, Category = "Stimulus (Uyarı)", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Weapon Drawn Radius (Silah Çekme Yarıçapı)"))
	float WeaponDrawnStimulusRadius = 2500.0f;

	UPROPERTY(config, EditAnywhere, Category = "Stimulus (Uyarı)", meta = (ClampMin = "0.0", DisplayName = "Weapon Drawn Strength (Silah Çekme Şiddeti)"))
	float WeaponDrawnStimulusStrength = 1.0f;

	UPROPERTY(config, EditAnywhere, Category = "Stimulus (Uyarı)", meta = (ClampMin = "0.0", ClampMax = "1.0", DisplayName = "Weapon Drawn Affect Chance (Silah Çekme Etkileme Olasılığı)"))
	float WeaponDrawnStimulusAffectChance = 0.45f;

	UPROPERTY(config, EditAnywhere, Category = "Stimulus", meta = (DisplayName = "Weapon Drawn Always Affects Assertive Profiles", ToolTip = "Brave, Hostile, and combat-capable NPC profiles ignore Weapon Drawn Affect Chance so configured combat-ready profiles do not miss the weapon-drawn warning."))
	bool bWeaponDrawnAlwaysAffectsAssertiveProfiles = true;

	UPROPERTY(config, EditAnywhere, Category = "Stimulus (Uyarı)", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Weapon Holstered Clear Radius (Silah İndirme Temizleme Yarıçapı)"))
	float WeaponHolsteredClearRadius = 2500.0f;

	UPROPERTY(config, EditAnywhere, Category = "Combat Warning (Çatışma Uyarısı)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Combat Weapon Drawn Stand Down Seconds (Silah Çekme Uyarısı Normalleşme Süresi)"))
	float CombatWeaponDrawnStandDownSeconds = 6.0f;

	UPROPERTY(config, EditAnywhere, Category = "Stimulus (Uyarı)", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "Gunshot Radius (Silah Atışı Yarıçapı)"))
	float GunshotStimulusRadius = 4500.0f;

	UPROPERTY(config, EditAnywhere, Category = "Stimulus (Uyarı)", meta = (ClampMin = "0.0", DisplayName = "Gunshot Strength (Silah Atışı Şiddeti)"))
	float GunshotStimulusStrength = 1.0f;

	UPROPERTY(config, EditAnywhere, Category = "Reaction Timing (Tepki Süreleri)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Alert Duration (Tedirginlik Süresi)"))
	float AlertDuration = 2.0f;

	UPROPERTY(config, EditAnywhere, Category = "Reaction Timing (Tepki Süreleri)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Surrender Duration (Teslim Olma Süresi)"))
	float SurrenderDuration = 3.0f;

	UPROPERTY(config, EditAnywhere, Category = "Reaction Timing (Tepki Süreleri)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Flee Duration (Kaçış Süresi)"))
	float FleeDuration = 4.0f;

	UPROPERTY(config, EditAnywhere, Category = "Fear (Korku)", meta = (ClampMin = "0.0", DisplayName = "Initial Fear (Başlangıç Korkusu)"))
	float InitialFear = 0.0f;

	UPROPERTY(config, EditAnywhere, Category = "Fear (Korku)", meta = (ClampMin = "0.0", DisplayName = "Min Fear (Minimum Korku)"))
	float MinimumFear = 0.0f;

	UPROPERTY(config, EditAnywhere, Category = "Fear (Korku)", meta = (ClampMin = "0.0", DisplayName = "Max Fear (Maksimum Korku)"))
	float MaximumFear = 100.0f;

	UPROPERTY(config, EditAnywhere, Category = "Fear (Korku)", meta = (ClampMin = "0.0", DisplayName = "Fear Recovery Per Second (Saniye Başına Korku Azalması)"))
	float FearRecoveryPerSecond = 15.0f;

	UPROPERTY(config, EditAnywhere, Category = "Fear (Korku)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Threat Memory Seconds (Tehdit Hafızası Süresi)"))
	float ThreatMemorySeconds = 8.0f;

	UPROPERTY(config, EditAnywhere, Category = "Fear (Korku)", meta = (ClampMin = "0.0", DisplayName = "Weapon Drawn Fear Impulse (Silah Çekme Korku Darbesi)"))
	float WeaponDrawnFearImpulse = 25.0f;

	UPROPERTY(config, EditAnywhere, Category = "Fear (Korku)", meta = (ClampMin = "0.0", DisplayName = "Gunshot Fear Impulse (Silah Atışı Korku Darbesi)"))
	float GunshotFearImpulse = 60.0f;

	UPROPERTY(config, EditAnywhere, Category = "Fear (Korku)", meta = (ClampMin = "0.0", DisplayName = "Damage Taken Fear Impulse (Hasar Alma Korku Darbesi)"))
	float DamageTakenFearImpulse = 100.0f;

	UPROPERTY(config, EditAnywhere, Category = "Fear (Korku)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Weapon Drawn Threat Memory Seconds (Silah Çekme Hafıza Süresi)"))
	float WeaponDrawnThreatMemorySeconds = 0.0f;

	UPROPERTY(config, EditAnywhere, Category = "Fear (Korku)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Gunshot Threat Memory Seconds (Silah Atışı Hafıza Süresi)"))
	float GunshotThreatMemorySeconds = 0.0f;

	UPROPERTY(config, EditAnywhere, Category = "Fear (Korku)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Damage Taken Threat Memory Seconds (Hasar Alma Hafıza Süresi)"))
	float DamageTakenThreatMemorySeconds = 0.0f;

	UPROPERTY(config, EditAnywhere, Category = "Behavior (Davranış)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Decision Cooldown Seconds (Karar Bekleme Süresi)"))
	float DecisionCooldownSeconds = 0.2f;

	UPROPERTY(config, EditAnywhere, Category = "Behavior (Davranış)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "State Lock Minimum Seconds (Minimum Durum Kilidi Süresi)"))
	float StateLockMinSeconds = 0.25f;

	UPROPERTY(config, EditAnywhere, Category = "Behavior (Davranış)", meta = (DisplayName = "Weapon Drawn Response (Silah Çekme Tepkisi)"))
	ENPCMassThreatResponseMode WeaponDrawnResponse = ENPCMassThreatResponseMode::AlertThenFlee;

	UPROPERTY(config, EditAnywhere, Category = "Behavior (Davranış)", meta = (DisplayName = "Gunshot Response (Silah Atışı Tepkisi)"))
	ENPCMassThreatResponseMode GunshotResponse = ENPCMassThreatResponseMode::DirectFlee;

	UPROPERTY(config, EditAnywhere, Category = "Behavior (Davranış)", meta = (DisplayName = "Damage Taken Response (Hasar Alma Tepkisi)"))
	ENPCMassThreatResponseMode DamageTakenResponse = ENPCMassThreatResponseMode::DirectFlee;

	UPROPERTY(config, EditAnywhere, Category = "Movement (Hareket)", meta = (ClampMin = "100.0", Units = "cm", DisplayName = "Flee Distance (Kaçış Mesafesi)"))
	float FleeDistance = 1200.0f;

	UPROPERTY(config, EditAnywhere, Category = "Movement (Hareket)", meta = (ClampMin = "0.0", Units = "s", DisplayName = "Post Flee Avoidance Seconds (Kaçış Sonrası Kaçınma Süresi)"))
	float PostFleeAvoidanceSeconds = 20.0f;
};
