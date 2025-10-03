#pragma once

#include "CoreMinimal.h"
#include "../BaseModel.h"
#include "UMG_UI/Core/Types/DailyRewardsTypes.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"
#include "DailyRewardModel.generated.h"

/**
 * Represents a single daily reward's data
 * Inherits from UBaseModel
 * Contained within UDailyRewardsSystemModel
 * Read by UDailyRewardCardViewModel
 */
UCLASS(BlueprintType, Blueprintable)
class UMG_UI_API UDailyRewardModel : public UBaseModel
{
	GENERATED_BODY()

public:
	UDailyRewardModel();

	// Initialize with reward data
	UFUNCTION(BlueprintCallable, Category = "Daily Reward Model")
	void InitializeReward(const FDailyReward& InitialData);

	// Get reward data
	UFUNCTION(BlueprintPure, Category = "Daily Reward Model")
	FDailyReward GetRewardData() const { return RewardData; }

	// Get individual properties
	UFUNCTION(BlueprintPure, Category = "Daily Reward Model")
	int32 GetDay() const { return RewardData.Day; }

	UFUNCTION(BlueprintPure, Category = "Daily Reward Model")
	ERewardType GetRewardType() const { return RewardData.Type; }

	UFUNCTION(BlueprintPure, Category = "Daily Reward Model")
	int32 GetAmount() const { return RewardData.Amount; }

	UFUNCTION(BlueprintPure, Category = "Daily Reward Model")
	ERewardCardState GetState() const { return RewardData.State; }

	// State management
	UFUNCTION(BlueprintCallable, Category = "Daily Reward Model")
	void SetState(ERewardCardState NewState);

	// Batch update without notification (for parent model to handle)
	void SetRewardDataSilent(const FDailyReward& NewData);

	// State checks
	UFUNCTION(BlueprintPure, Category = "Daily Reward Model")
	bool CanBeClaimed() const;

	UFUNCTION(BlueprintPure, Category = "Daily Reward Model")
	bool IsLocked() const { return RewardData.State == ERewardCardState::Locked; }

	UFUNCTION(BlueprintPure, Category = "Daily Reward Model")
	bool IsAvailable() const { return RewardData.State == ERewardCardState::Available; }

	UFUNCTION(BlueprintPure, Category = "Daily Reward Model")
	bool IsClaimed() const { return RewardData.State == ERewardCardState::Claimed; }

	// Update specific properties
	UFUNCTION(BlueprintCallable, Category = "Daily Reward Model")
	void SetAmount(int32 NewAmount);

	UFUNCTION(BlueprintCallable, Category = "Daily Reward Model")
	void SetRewardType(ERewardType NewType);

private:
	// Encapsulates FDailyReward data
	UPROPERTY(BlueprintReadOnly, Category = "Daily Reward Model", meta = (AllowPrivateAccess = "true"))
	FDailyReward RewardData;
};
