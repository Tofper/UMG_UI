#pragma once

#include "CoreMinimal.h"
#include "Base/BaseService.h"
#include "UMG_UI/Core/Types/DailyRewardsTypes.h"
#include "UMG_UI/Core/Data/DailyRewardsDataAsset.h"
#include "UMG_UI/Models/Rewards/DailyRewardsSystemModel.h"
#include "DailyRewardsService.generated.h"

// Forward declarations
class UPlayerWalletModel;

/**
 * Contains core business logic for daily rewards system
 * Base: UBaseService
 * Used by UDailyRewardsViewModel
 * Modifies models
 */
UCLASS(BlueprintType, Blueprintable)
class UMG_UI_API UDailyRewardsService : public UBaseService
{
	GENERATED_BODY()

public:
	UDailyRewardsService();

	// Initialize with data asset
	UFUNCTION(BlueprintCallable, Category = "Daily Rewards Service")
	void InitializeWithDataAsset(UDailyRewardsDataAsset* DataAsset);

	// Validation methods
	UFUNCTION(BlueprintPure, Category = "Daily Rewards Service")
	bool CanClaimReward(int32 Day, UDailyRewardsSystemModel* Model) const;

	UFUNCTION(BlueprintPure, Category = "Daily Rewards Service")
	bool CanReroll(UDailyRewardsSystemModel* Model) const;

	/**
	 * Generate new random rewards while preserving claimed rewards
	 * @param CurrentDay The current day number
	 * @param ExistingRewards Current rewards to preserve claimed states from
	 * @return Array of new daily rewards with claimed rewards preserved
	 */
	UFUNCTION(BlueprintCallable, Category = "Daily Rewards Service")
	TArray<FDailyReward> GenerateNewRewardsPreservingClaimed(int32 CurrentDay, const TArray<FDailyReward>& ExistingRewards) const;

	UFUNCTION(BlueprintCallable, Category = "Daily Rewards Service")
	FDailyReward GenerateRandomReward(int32 Day) const;
	
	/**
	 * Determine the appropriate state for a reward based on business logic
	 * @param Day The day number for the reward
	 * @param CurrentDay The current day in the system
	 * @return The appropriate reward state
	 */
	UFUNCTION(BlueprintCallable, Category = "Daily Rewards Service")
	ERewardCardState DetermineRewardState(int32 Day, int32 CurrentDay) const;
	
	/**
	 * Determine the appropriate state for a reward based on business logic with existing reward
	 * @param Day The day number for the reward
	 * @param CurrentDay The current day in the system
	 * @param ExistingReward Existing reward to preserve claimed state
	 * @return The appropriate reward state
	 */
	UFUNCTION(BlueprintCallable, Category = "Daily Rewards Service")
	ERewardCardState DetermineRewardStateWithExisting(int32 Day, int32 CurrentDay, const FDailyReward& ExistingReward) const;

	// Claim processing
	UFUNCTION(BlueprintCallable, Category = "Daily Rewards Service")
	FClaimResult ClaimReward(int32 Day, const FDailyReward& Reward, UDailyRewardsSystemModel* Model);

	/**
	 * Claim a reward with wallet update - handles all business logic and model updates
	 * @param Day The day number to claim
	 * @param Reward The reward data
	 * @param SystemModel The system model to update
	 * @param WalletModel The wallet model to update
	 * @return Result of the claim operation
	 */
	UFUNCTION(BlueprintCallable, Category = "Daily Rewards Service")
	FClaimResult ClaimRewardWithWallet(int32 Day, const FDailyReward& Reward, UDailyRewardsSystemModel* SystemModel, UPlayerWalletModel* WalletModel);

	/**
	 * Execute a reroll operation - handles all business logic and model updates
	 * @param SystemModel The system model to update
	 * @param WalletModel The wallet model to update (if needed)
	 * @return Result of the reroll operation
	 */
	UFUNCTION(BlueprintCallable, Category = "Daily Rewards Service")
	FClaimResult ExecuteReroll(UDailyRewardsSystemModel* SystemModel, UPlayerWalletModel* WalletModel = nullptr);

	// Daily reset functionality
	UFUNCTION(BlueprintCallable, Category = "Daily Rewards Service")
	void CheckAndResetDailyRewards(UDailyRewardsSystemModel* Model);

	// Get default rewards from data asset
	UFUNCTION(BlueprintPure, Category = "Daily Rewards Service")
	TArray<FDailyReward> GetDefaultRewards() const;

	/**
	 * Generate default rewards with appropriate states based on business logic
	 * This centralizes the logic for determining which rewards should be available vs locked
	 * @param CurrentDay The current day in the system
	 * @return Array of default rewards with proper states
	 */
	UFUNCTION(BlueprintCallable, Category = "Daily Rewards Service")
	TArray<FDailyReward> GenerateDefaultRewardsWithStates(int32 CurrentDay) const;

	// Get max rerolls
	UFUNCTION(BlueprintPure, Category = "Daily Rewards Service")
	int32 GetMaxRerolls() const;

	// Check if data asset is loaded
	UFUNCTION(BlueprintPure, Category = "Daily Rewards Service")
	bool IsDataAssetLoaded() const;

	// Unlock next day's reward
	UFUNCTION(BlueprintCallable, Category = "Daily Rewards Service")
	int32 GetNextUnlockableDay(UDailyRewardsSystemModel* Model) const;

	// Validation helpers
	UFUNCTION(BlueprintPure, Category = "Daily Rewards Service")
	bool IsRewardValid(const FDailyReward& Reward) const;

	UFUNCTION(BlueprintPure, Category = "Daily Rewards Service")
	bool HasPlayerClaimedPreviousDays(int32 Day, UDailyRewardsSystemModel* Model) const;

private:
	// Constants
	static constexpr int32 DEFAULT_MAX_REROLLS = 3;
	static constexpr int32 MIN_DAY = 1;
	static constexpr int32 MAX_DAYS = 7;
	static constexpr int32 MIN_REWARD_AMOUNT = 1;
	static constexpr int32 DEFAULT_COINS_RANGE_MIN = 50;
	static constexpr int32 DEFAULT_COINS_RANGE_MAX = 200;
	static constexpr int32 DEFAULT_GEMS_RANGE_MIN = 10;
	static constexpr int32 DEFAULT_GEMS_RANGE_MAX = 50;
	static constexpr int32 DEFAULT_TOKENS_RANGE_MIN = 25;
	static constexpr int32 DEFAULT_TOKENS_RANGE_MAX = 100;
	static constexpr int32 DEFAULT_XP_RANGE_MIN = 100;
	static constexpr int32 DEFAULT_XP_RANGE_MAX = 500;

	// Reference to data asset containing configuration
	UPROPERTY(BlueprintReadOnly, Category = "Daily Rewards Service", meta = (AllowPrivateAccess = "true"))
	UDailyRewardsDataAsset* RewardsDataAsset;

	// Helper methods
	ERewardType SelectRandomRewardType() const;
	int32 GenerateRewardAmount(ERewardType Type) const;
	bool IsNewDay(const FDateTime& LastClaimTime) const;
	void ValidateRewardData(TArray<FDailyReward>& Rewards) const;
	bool IsValidDay(int32 Day) const;
	bool IsValidRewardType(ERewardType Type) const;
};
