#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "UMG_UI/Core/Types/DailyRewardsTypes.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"
#include "DailyRewardsDataAsset.generated.h"

/**
 * Data asset containing configuration for daily rewards system
 * Base: UDataAsset
 */
UCLASS(BlueprintType, Blueprintable)
class UMG_UI_API UDailyRewardsDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UDailyRewardsDataAsset();

	// Default reward configurations for the 7-day cycle (without state)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rewards Configuration")
	TArray<FRewardConfiguration> DefaultRewardConfigurations;

	// Maximum number of rerolls allowed
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rewards Configuration")
	int32 MaxRerolls = 3;

	// Reward amount ranges for each type
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rewards Configuration")
	TMap<ERewardType, FInt32Range> RewardAmountRanges;

	// Reward probabilities for random generation
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rewards Configuration")
	TMap<ERewardType, float> RewardProbabilities;

	// Total number of days in the cycle
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rewards Configuration")
	int32 TotalDays = 7;

	// Initialize default values
	virtual void PostLoad() override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	// Validation methods
	UFUNCTION(BlueprintCallable, Category = "Validation")
	bool ValidateDataAsset() const;

	UFUNCTION(BlueprintCallable, Category = "Validation")
	bool ValidateProbabilities() const;

	UFUNCTION(BlueprintCallable, Category = "Validation")
	bool ValidateRanges() const;

	UFUNCTION(BlueprintCallable, Category = "Validation")
	bool ValidateAllRewardTypes() const;

	UFUNCTION(BlueprintCallable, Category = "Validation")
	bool ValidateDefaultRewards() const;

private:
	void InitializeDefaultValues();
	
	// Protection against multiple initialization
	UPROPERTY()
	bool bDefaultValuesInitialized = false;
};
