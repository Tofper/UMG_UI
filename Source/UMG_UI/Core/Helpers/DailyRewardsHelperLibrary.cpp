#include "DailyRewardsHelperLibrary.h"
#include "UMG_UI/Core/Types/DailyRewardsTypes.h"
#include "DailyRewardsLogging.h"

FText UDailyRewardsHelperLibrary::GetRewardIconText(ERewardType RewardType)
{
	switch (RewardType)
	{
	case ERewardType::Coins:
		return NSLOCTEXT("DailyRewards", "CoinIcon", "💰");
	case ERewardType::Gems:
		return NSLOCTEXT("DailyRewards", "GemIcon", "💎");
	case ERewardType::Tokens:
		return NSLOCTEXT("DailyRewards", "TokenIcon", "🪙");
	case ERewardType::Experience:
		return NSLOCTEXT("DailyRewards", "XPIcon", "⭐");
	default:
		return NSLOCTEXT("DailyRewards", "UnknownIcon", "❓");
	}
}

FText UDailyRewardsHelperLibrary::GetRewardTypeText(ERewardType RewardType)
{
	switch (RewardType)
	{
	case ERewardType::Coins:
		return NSLOCTEXT("DailyRewards", "Coins", "COINS");
	case ERewardType::Gems:
		return NSLOCTEXT("DailyRewards", "Gems", "GEMS");
	case ERewardType::Tokens:
		return NSLOCTEXT("DailyRewards", "Tokens", "TOKENS");
	case ERewardType::Experience:
		return NSLOCTEXT("DailyRewards", "Experience", "XP");
	default:
		return NSLOCTEXT("DailyRewards", "Unknown", "UNKNOWN");
	}
}

FLinearColor UDailyRewardsHelperLibrary::GetRewardTypeColor(ERewardType RewardType)
{
	switch (RewardType)
	{
	case ERewardType::Coins:
		return FLinearColor(1.0f, 0.84f, 0.0f, 1.0f); // Gold
	case ERewardType::Gems:
		return FLinearColor(0.5f, 0.0f, 1.0f, 1.0f); // Purple/Magenta
	case ERewardType::Tokens:
		return FLinearColor(0.0f, 0.8f, 1.0f, 1.0f); // Cyan
	case ERewardType::Experience:
		return FLinearColor(0.0f, 1.0f, 0.0f, 1.0f); // Green
	default:
		return FLinearColor::White;
	}
}

FText UDailyRewardsHelperLibrary::GetCardStateText(ERewardCardState CardState)
{
	switch (CardState)
	{
	case ERewardCardState::Locked:
		return NSLOCTEXT("DailyRewards", "Locked", "LOCKED");
	case ERewardCardState::Available:
		return NSLOCTEXT("DailyRewards", "Available", "AVAILABLE");
	case ERewardCardState::Claimed:
		return NSLOCTEXT("DailyRewards", "Claimed", "CLAIMED");
	default:
		return NSLOCTEXT("DailyRewards", "UnknownState", "UNKNOWN");
	}
}

bool UDailyRewardsHelperLibrary::CanClaimReward(ERewardCardState CardState)
{
	return CardState == ERewardCardState::Available;
}

FText UDailyRewardsHelperLibrary::FormatRewardAmount(int32 Amount, ERewardType RewardType)
{
	// Format large numbers with K, M suffixes
	FText FormattedAmount;
	
	if (Amount >= 1000000)
	{
		float Millions = Amount / 1000000.0f;
		if (FMath::IsNearlyEqual(Millions, FMath::RoundToFloat(Millions), 0.01f))
		{
			FormattedAmount = FText::Format(NSLOCTEXT("DailyRewards", "MillionFormat", "{0}M"), FText::AsNumber(FMath::RoundToInt(Millions)));
		}
		else
		{
			FNumberFormattingOptions FormattingOptions = FNumberFormattingOptions::DefaultWithGrouping();
			FormattingOptions.SetMaximumFractionalDigits(1);
			FormattedAmount = FText::Format(NSLOCTEXT("DailyRewards", "MillionDecimalFormat", "{0}M"), FText::AsNumber(Millions, &FormattingOptions));
		}
	}
	else if (Amount >= 1000)
	{
		float Thousands = Amount / 1000.0f;
		if (FMath::IsNearlyEqual(Thousands, FMath::RoundToFloat(Thousands), 0.01f))
		{
			FormattedAmount = FText::Format(NSLOCTEXT("DailyRewards", "ThousandFormat", "{0}K"), FText::AsNumber(FMath::RoundToInt(Thousands)));
		}
		else
		{
			FNumberFormattingOptions FormattingOptions = FNumberFormattingOptions::DefaultWithGrouping();
			FormattingOptions.SetMaximumFractionalDigits(1);
			FormattedAmount = FText::Format(NSLOCTEXT("DailyRewards", "ThousandDecimalFormat", "{0}K"), FText::AsNumber(Thousands, &FormattingOptions));
		}
	}
	else
	{
		FormattedAmount = FText::AsNumber(Amount);
	}
	
	// Add reward type prefix for certain types
	switch (RewardType)
	{
	case ERewardType::Coins:
		return FText::Format(NSLOCTEXT("DailyRewards", "CoinsFormat", "{0} Coins"), FormattedAmount);
	case ERewardType::Gems:
		return FText::Format(NSLOCTEXT("DailyRewards", "GemsFormat", "{0} Gems"), FormattedAmount);
	case ERewardType::Tokens:
		return FText::Format(NSLOCTEXT("DailyRewards", "TokensFormat", "{0} Tokens"), FormattedAmount);
	case ERewardType::Experience:
		return FText::Format(NSLOCTEXT("DailyRewards", "XPFormat", "{0} XP"), FormattedAmount);
	default:
		return FormattedAmount;
	}
}

FSlateColor UDailyRewardsHelperLibrary::GetRewardTypeSlateColor(ERewardType RewardType)
{
	return FSlateColor(GetRewardTypeColor(RewardType));
}

FText UDailyRewardsHelperLibrary::FormatCurrencyValue(int32 Value)
{
	// Format large numbers with K, M suffixes (same logic as FormatRewardAmount)
	if (Value >= 1000000)
	{
		float Millions = Value / 1000000.0f;
		if (FMath::IsNearlyEqual(Millions, FMath::RoundToFloat(Millions), 0.01f))
		{
			return FText::Format(NSLOCTEXT("DailyRewards", "MillionFormat", "{0}M"), FText::AsNumber(FMath::RoundToInt(Millions)));
		}
		else
		{
			FNumberFormattingOptions FormattingOptions = FNumberFormattingOptions::DefaultWithGrouping();
			FormattingOptions.SetMaximumFractionalDigits(1);
			return FText::Format(NSLOCTEXT("DailyRewards", "MillionDecimalFormat", "{0}M"), FText::AsNumber(Millions, &FormattingOptions));
		}
	}
	else if (Value >= 1000)
	{
		float Thousands = Value / 1000.0f;
		if (FMath::IsNearlyEqual(Thousands, FMath::RoundToFloat(Thousands), 0.01f))
		{
			return FText::Format(NSLOCTEXT("DailyRewards", "ThousandFormat", "{0}K"), FText::AsNumber(FMath::RoundToInt(Thousands)));
		}
		else
		{
			FNumberFormattingOptions FormattingOptions = FNumberFormattingOptions::DefaultWithGrouping();
			FormattingOptions.SetMaximumFractionalDigits(1);
			return FText::Format(NSLOCTEXT("DailyRewards", "ThousandDecimalFormat", "{0}K"), FText::AsNumber(Thousands, &FormattingOptions));
		}
	}
	else
	{
		return FText::AsNumber(Value);
	}
}

FLinearColor UDailyRewardsHelperLibrary::GetButtonColor(ERewardType RewardType, bool bIsClaimable, bool bIsEnabled)
{
	if (!bIsClaimable || !bIsEnabled)
	{
		// Disabled/claimed - gray
		return FLinearColor(0.3f, 0.3f, 0.3f, 1.0f);
	}
	else
	{
		// Use reward type color with reduced intensity for button background
		FLinearColor RewardColor = GetRewardTypeColor(RewardType);
		return FLinearColor(RewardColor.R * 0.7f, RewardColor.G * 0.7f, RewardColor.B * 0.7f, 1.0f);
	}
}

FLinearColor UDailyRewardsHelperLibrary::GetButtonTextColor(bool bIsClaimable, bool bIsEnabled)
{
	if (!bIsClaimable || !bIsEnabled)
	{
		// Disabled text - light gray
		return FLinearColor(0.6f, 0.6f, 0.6f, 1.0f);
	}
	else
	{
		// Available text - white for contrast
		return FLinearColor::White;
	}
}

FLinearColor UDailyRewardsHelperLibrary::GetButtonGlowColor(ERewardType RewardType, bool bIsClaimable, bool bIsEnabled)
{
	if (!bIsClaimable || !bIsEnabled)
	{
		// No glow for disabled buttons
		return FLinearColor::Transparent;
	}
	else
	{
		// Use full reward type color for glow
		return GetRewardTypeColor(RewardType);
	}
}