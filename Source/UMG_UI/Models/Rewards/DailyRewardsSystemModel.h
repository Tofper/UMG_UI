#pragma once

#include "CoreMinimal.h"
#include "../BaseModel.h"
#include "DailyRewardModel.h"
#include "UMG_UI/Core/Types/DailyRewardsTypes.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"
#include "DailyRewardsSystemModel.generated.h"

/**
 * Manages the overall daily rewards system state
 * Inherits from UBaseModel
 * Contains array of UDailyRewardModel
 * Observed by UDailyRewardsViewModel
 */
UCLASS(BlueprintType, Blueprintable)
class UMG_UI_API UDailyRewardsSystemModel : public UBaseModel
{
	GENERATED_BODY()

public:
	UDailyRewardsSystemModel();

	// UObject interface
	virtual void BeginDestroy() override;

	// Initialize with system data
	UFUNCTION(BlueprintCallable, Category = "Daily Rewards System Model")
	void InitializeSystem(const FPlayerSaveData& SaveData);

	// System state getters
	UFUNCTION(BlueprintPure, Category = "Daily Rewards System Model")
	int32 GetCurrentDay() const { return CurrentDay; }

	UFUNCTION(BlueprintPure, Category = "Daily Rewards System Model")
	int32 GetRerollsUsed() const { return RerollsUsed; }

	UFUNCTION(BlueprintPure, Category = "Daily Rewards System Model")
	FDateTime GetLastClaimTime() const { return LastClaimTime; }

	UFUNCTION(BlueprintPure, Category = "Daily Rewards System Model")
	int32 GetTotalDays() const { return DailyRewards.Num(); }

	UFUNCTION(BlueprintCallable, Category = "Daily Rewards System Model")
	void SetLastClaimTime(const FDateTime& NewTime);

	// Reward management
	UFUNCTION(BlueprintPure, Category = "Daily Rewards System Model")
	UDailyRewardModel* GetRewardForDay(int32 Day);

	UFUNCTION(BlueprintPure, Category = "Daily Rewards System Model")
	TArray<UDailyRewardModel*> GetAllRewards() const { return DailyRewards; }

	/**
	 * Update existing rewards data without recreating models
	 * @param NewRewards Array of new daily rewards
	 */
	UFUNCTION(BlueprintCallable, Category = "Daily Rewards System Model")
	void UpdateRewardsData(const TArray<FDailyReward>& NewRewards);

	UFUNCTION(BlueprintCallable, Category = "Daily Rewards System Model")
	void UpdateRewardState(int32 Day, ERewardCardState NewState);

	// System checks
	UFUNCTION(BlueprintPure, Category = "Daily Rewards System Model")
	bool CanClaimDay(int32 Day) const;

	UFUNCTION(BlueprintPure, Category = "Daily Rewards System Model")
	bool CanReroll(int32 MaxRerolls) const;

	// System operations
	UFUNCTION(BlueprintCallable, Category = "Daily Rewards System Model")
	void IncrementRerollCount();

	UFUNCTION(BlueprintCallable, Category = "Daily Rewards System Model")
	void ClaimReward(int32 Day);

	// Get save data
	UFUNCTION(BlueprintPure, Category = "Daily Rewards System Model")
	FPlayerSaveData GetSaveData() const;

	// Validation
	UFUNCTION(BlueprintPure, Category = "Daily Rewards System Model")
	bool IsValidDay(int32 Day) const;

private:
	// Constants
	static constexpr int32 DEFAULT_CURRENT_DAY = 3;
	static constexpr int32 MIN_DAY = 1;
	static constexpr int32 MAX_DAYS = 7;

	// System state
	UPROPERTY(BlueprintReadOnly, Category = "Daily Rewards System Model", meta = (AllowPrivateAccess = "true"))
	int32 CurrentDay = DEFAULT_CURRENT_DAY;

	UPROPERTY(BlueprintReadOnly, Category = "Daily Rewards System Model", meta = (AllowPrivateAccess = "true"))
	int32 RerollsUsed = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Daily Rewards System Model", meta = (AllowPrivateAccess = "true"))
	FDateTime LastClaimTime;

	// Array of daily reward models
	UPROPERTY(BlueprintReadOnly, Category = "Daily Rewards System Model", meta = (AllowPrivateAccess = "true"))
	TArray<UDailyRewardModel*> DailyRewards;

	// Optimized lookup map for faster access
	UPROPERTY()
	TMap<int32, UDailyRewardModel*> RewardModelMap;

	// Helper methods
	void CreateRewardModels(const TArray<FDailyReward>& RewardData);
	void CleanupRewardModels();
	void UpdateRewardModelMap();
};
