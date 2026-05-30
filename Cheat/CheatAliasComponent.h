#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MyGame/Cheat/CheatAliasTypes.h"

#include "CheatAliasComponent.generated.h"

class UCheatAliasDataAsset;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(
	FCheatAliasExecutedSignature,
	const FString&,
	AliasText,
	ECheatAliasAction,
	Action,
	bool,
	bSucceeded);

UCLASS(ClassGroup = (Custom), BlueprintType, Blueprintable, meta = (BlueprintSpawnableComponent))
class CITYSAMPLE_API UCheatAliasComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCheatAliasComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Cheat Alias")
	void PushCheatText(const FString& Text);

	UFUNCTION(BlueprintCallable, Category = "Cheat Alias")
	bool ExecuteAliasText(const FString& Text);

	UFUNCTION(BlueprintCallable, Category = "Cheat Alias")
	bool ExecuteAction(ECheatAliasAction Action, FString& OutResult);

	UFUNCTION(BlueprintPure, Category = "Cheat Alias")
	FString GetCurrentInputBuffer() const { return CurrentInputBuffer; }

	UPROPERTY(BlueprintAssignable, Category = "Cheat Alias")
	FCheatAliasExecutedSignature OnCheatAliasExecuted;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cheat Alias")
	bool bEnableCheatAliases = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cheat Alias")
	bool bListenForKeyboardInput = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cheat Alias")
	TObjectPtr<UCheatAliasDataAsset> AliasDataAsset = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cheat Alias")
	TSoftObjectPtr<UCheatAliasDataAsset> DefaultAliasDataAsset;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cheat Alias", meta = (ClampMin = "4", ClampMax = "64"))
	int32 MaxInputBufferLength = 24;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cheat Alias", meta = (ClampMin = "0.0", Units = "s"))
	float InputBufferTimeoutSeconds = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cheat Alias|Debug")
	bool bEnableCheatAliasFileLog = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cheat Alias|Debug")
	FString CheatAliasLogRelativePath = TEXT("AI/CheatAliases.log");

private:
	void PollKeyboardInput();
	void PushCheatCharacter(TCHAR Character);
	bool TryExecuteMatchingAlias();
	bool ExecuteEntry(const FCheatAliasEntry& Entry);
	const TArray<FCheatAliasEntry>& ResolveEntries();
	void BuildFallbackEntries();
	void AppendCheatAliasLog(const FString& EventName, const FString& Details) const;
	FString ResolveCheatAliasLogPath() const;
	static FString NormalizeAliasText(const FString& Text);

	UPROPERTY(Transient)
	TArray<FCheatAliasEntry> FallbackEntries;

	FString CurrentInputBuffer;
	float LastInputTimeSeconds = -1000.0f;
	bool bLogInitialized = false;
};
