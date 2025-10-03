#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Styling/SlateColor.h"
#include "Internationalization/Text.h"
#include "UMG_UI/Core/Types/DailyRewardsTypes.h"
#include "DailyRewardsHelperLibrary.generated.h"

/**
 * Helper library for Daily Rewards system utilities
 * Contains common functions that can be used across the system and exposed to Blueprint
 */
UCLASS()
class UMG_UI_API UDailyRewardsHelperLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Get the emoji icon text for a reward type
	 * @param RewardType The type of reward
	 * @return The emoji text representation of the reward type
	 */
	UFUNCTION(BlueprintPure, Category = "Daily Rewards", meta = (DisplayName = "Get Reward Icon Text"))
	static FText GetRewardIconText(ERewardType RewardType);

	/**
	 * Get the display name text for a reward type
	 * @param RewardType The type of reward
	 * @return The display name of the reward type (e.g., "COINS", "GEMS")
	 */
	UFUNCTION(BlueprintPure, Category = "Daily Rewards", meta = (DisplayName = "Get Reward Type Text"))
	static FText GetRewardTypeText(ERewardType RewardType);

	/**
	 * Get the color associated with a reward type
	 * @param RewardType The type of reward
	 * @return The color associated with the reward type
	 */
	UFUNCTION(BlueprintPure, Category = "Daily Rewards", meta = (DisplayName = "Get Reward Type Color"))
	static FLinearColor GetRewardTypeColor(ERewardType RewardType);

	/**
	 * Get the display name for a reward card state
	 * @param CardState The state of the reward card
	 * @return The display name of the card state
	 */
	UFUNCTION(BlueprintPure, Category = "Daily Rewards", meta = (DisplayName = "Get Card State Text"))
	static FText GetCardStateText(ERewardCardState CardState);

	/**
	 * Check if a reward card state allows claiming
	 * @param CardState The state of the reward card
	 * @return True if the card can be claimed
	 */
	UFUNCTION(BlueprintPure, Category = "Daily Rewards", meta = (DisplayName = "Can Claim Reward"))
	static bool CanClaimReward(ERewardCardState CardState);

	/**
	 * Format a reward amount with proper formatting
	 * @param Amount The reward amount
	 * @param RewardType The type of reward
	 * @return Formatted text for the reward amount
	 */
	UFUNCTION(BlueprintPure, Category = "Daily Rewards", meta = (DisplayName = "Format Reward Amount"))
	static FText FormatRewardAmount(int32 Amount, ERewardType RewardType);

	/**
	 * Get the Slate color for a reward type
	 * @param RewardType The type of reward
	 * @return The Slate color for the reward type
	 */
	UFUNCTION(BlueprintPure, Category = "Daily Rewards", meta = (DisplayName = "Get Reward Type Slate Color"))
	static FSlateColor GetRewardTypeSlateColor(ERewardType RewardType);

	/**
	 * Format currency value with proper formatting
	 * @param Value The currency value
	 * @return Formatted text for the currency value
	 */
	UFUNCTION(BlueprintPure, Category = "Daily Rewards", meta = (DisplayName = "Format Currency Value"))
	static FText FormatCurrencyValue(int32 Value);
	
	// Button-specific color functions
	/**
	 * Get button background color based on reward type and state
	 * @param RewardType The type of reward
	 * @param bIsClaimable Whether the button is claimable
	 * @param bIsEnabled Whether the button is enabled
	 * @return The appropriate button background color
	 */
	UFUNCTION(BlueprintPure, Category = "Daily Rewards", meta = (DisplayName = "Get Button Color"))
	static FLinearColor GetButtonColor(ERewardType RewardType, bool bIsClaimable, bool bIsEnabled);

	/**
	 * Get button text color based on state
	 * @param bIsClaimable Whether the button is claimable
	 * @param bIsEnabled Whether the button is enabled
	 * @return The appropriate button text color
	 */
	UFUNCTION(BlueprintPure, Category = "Daily Rewards", meta = (DisplayName = "Get Button Text Color"))
	static FLinearColor GetButtonTextColor(bool bIsClaimable, bool bIsEnabled);

	/**
	 * Get button glow color based on reward type and state
	 * @param RewardType The type of reward
	 * @param bIsClaimable Whether the button is claimable
	 * @param bIsEnabled Whether the button is enabled
	 * @return The appropriate button glow color
	 */
	UFUNCTION(BlueprintPure, Category = "Daily Rewards", meta = (DisplayName = "Get Button Glow Color"))
	static FLinearColor GetButtonGlowColor(ERewardType RewardType, bool bIsClaimable, bool bIsEnabled);

private:
};
