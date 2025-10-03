#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "UMG_UI/Core/Types/DailyRewardsTypes.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"
#include "DailyRewardsPlayerController.generated.h"

// Forward declarations
class UDailyRewardsSubsystem;

/**
 * PlayerController for handling Daily Rewards system input and interactions
 * Provides input bindings and user interface for the Daily Rewards system
 */
UCLASS(BlueprintType, Blueprintable)
class UMG_UI_API ADailyRewardsPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ADailyRewardsPlayerController();

	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	// UI Management
	UFUNCTION(BlueprintCallable, Category = "Daily Rewards")
	void ShowDailyRewardsUI();

	UFUNCTION(BlueprintCallable, Category = "Daily Rewards")
	void HideDailyRewardsUI();

	// Reward Management
	UFUNCTION(BlueprintCallable, Category = "Daily Rewards")
	void RefreshRewards();

	UFUNCTION(BlueprintCallable, Category = "Daily Rewards")
	void ClaimDayReward(int32 Day);

	UFUNCTION(BlueprintCallable, Category = "Daily Rewards")
	bool ExecuteReroll();

	// Data Access
	UFUNCTION(BlueprintPure, Category = "Daily Rewards")
	FWalletData GetPlayerWalletData() const;

	UFUNCTION(BlueprintPure, Category = "Daily Rewards")
	TArray<FDailyReward> GetCurrentRewards() const;

	UFUNCTION(BlueprintPure, Category = "Daily Rewards")
	int32 GetCurrentDay() const;

	UFUNCTION(BlueprintPure, Category = "Daily Rewards")
	int32 GetRerollsUsed() const;

	UFUNCTION(BlueprintPure, Category = "Daily Rewards")
	bool CanReroll() const;

	// User Feedback
	UFUNCTION(BlueprintCallable, Category = "Daily Rewards")
	void ShowMessage(const FString& Message, float DisplayTime = 3.0f);

protected:
	// Input handlers
	void OnToggleDailyRewardsPressed();
	void OnRerollPressed();
	void OnEscapePressed();
	
	// Generic claim handler for any day
	void OnClaimDay(int32 Day);
	
	// Single handler that receives the key pressed
	void OnClaimDayKeyPressed(FKey Key);

	// Configuration
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Daily Rewards")
	bool bEnableKeyboardInput;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Daily Rewards")
	float MessageDisplayTime;

private:
	// Helper methods
	UDailyRewardsSubsystem* GetDailyRewardsSubsystem() const;
	int32 ConvertKeyNameToDay(FName KeyName) const;
};
