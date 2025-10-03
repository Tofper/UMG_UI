#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "UMG_UI/Core/Types/DailyRewardsTypes.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"
#include "DailyRewardsGameMode.generated.h"

// Forward declarations
class UDailyRewardsSubsystem;

/**
 * GameMode for demonstrating the Daily Rewards system
 * Handles initialization and provides a clean interface for testing the system
 */
UCLASS(BlueprintType, Blueprintable)
class UMG_UI_API ADailyRewardsGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ADailyRewardsGameMode();

	// AActor interface
	virtual void BeginPlay() override;

	// UI Management
	UFUNCTION(BlueprintCallable, Category = "Daily Rewards")
	void ShowDailyRewardsUI();

protected:
	// Configuration
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Daily Rewards")
	float UIShowDelay = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Daily Rewards")
	bool bAutoShowUIOnStart = true;

private:
	// Helper method to reduce code duplication
	UDailyRewardsSubsystem* GetDailyRewardsSubsystem() const;
};
