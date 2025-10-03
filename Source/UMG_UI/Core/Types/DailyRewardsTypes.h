#pragma once

#include "CoreMinimal.h"
#include "Engine/Engine.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"
#include "DailyRewardsTypes.generated.h"

// Constants for default values
namespace DailyRewardsConstants
{
	static constexpr int32 DEFAULT_COINS = 1000;
	static constexpr int32 DEFAULT_TOKENS = 1000;
	static constexpr int32 DEFAULT_GEMS = 0;
	static constexpr int32 DEFAULT_EXPERIENCE = 0;
	static constexpr int32 DEFAULT_CURRENT_DAY = 3;
	static constexpr int32 MIN_DAY = 1;
	static constexpr int32 MAX_DAY = 7;
	static constexpr int32 MIN_AMOUNT = 0;
	static constexpr int32 MAX_AMOUNT = 999999;
}

/**
 * Enum defining the types of rewards available in the daily rewards system
 */
UENUM(BlueprintType)
enum class ERewardType : uint8
{
	None        UMETA(DisplayName = "None"),
	Coins       UMETA(DisplayName = "Coins"),
	Gems        UMETA(DisplayName = "Gems"),
	Tokens      UMETA(DisplayName = "Tokens"),
	Experience  UMETA(DisplayName = "Experience")
};

/**
 * Enum defining the state of a daily reward card
 */
UENUM(BlueprintType)
enum class ERewardCardState : uint8
{
	Locked      UMETA(DisplayName = "Locked"),
	Available   UMETA(DisplayName = "Available"),
	Claimed     UMETA(DisplayName = "Claimed")
};

/**
 * Struct containing a single daily reward's data
 */
USTRUCT(BlueprintType)
struct UMG_UI_API FDailyReward
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Daily Reward")
	int32 Day = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Daily Reward")
	ERewardType Type = ERewardType::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Daily Reward")
	int32 Amount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Daily Reward")
	ERewardCardState State = ERewardCardState::Locked;

	FDailyReward()
	{
		Day = DailyRewardsConstants::MIN_DAY;
		Type = ERewardType::None;
		Amount = DailyRewardsConstants::MIN_AMOUNT;
		State = ERewardCardState::Locked;
	}

	FDailyReward(int32 InDay, ERewardType InType, int32 InAmount, ERewardCardState InState = ERewardCardState::Locked)
	{
		Day = FMath::Clamp(InDay, DailyRewardsConstants::MIN_DAY, DailyRewardsConstants::MAX_DAY);
		Type = InType;
		Amount = FMath::Clamp(InAmount, DailyRewardsConstants::MIN_AMOUNT, DailyRewardsConstants::MAX_AMOUNT);
		State = InState;
	}

	// Helper methods
	bool CanBeClaimed() const
	{
		return State == ERewardCardState::Available;
	}

	bool IsClaimed() const
	{
		return State == ERewardCardState::Claimed;
	}

	bool IsLocked() const
	{
		return State == ERewardCardState::Locked;
	}

	void SetState(ERewardCardState NewState)
	{
		State = NewState;
	}

	// Validation methods
	bool IsValid() const
	{
		return Day >= DailyRewardsConstants::MIN_DAY && 
		       Day <= DailyRewardsConstants::MAX_DAY &&
		       Amount >= DailyRewardsConstants::MIN_AMOUNT &&
		       Amount <= DailyRewardsConstants::MAX_AMOUNT &&
		       Type != ERewardType::None;
	}

	bool ValidateAmount() const
	{
		return Amount >= DailyRewardsConstants::MIN_AMOUNT && Amount <= DailyRewardsConstants::MAX_AMOUNT;
	}

	bool ValidateDay() const
	{
		return Day >= DailyRewardsConstants::MIN_DAY && Day <= DailyRewardsConstants::MAX_DAY;
	}

	// Comparison operators
	bool operator==(const FDailyReward& Other) const
	{
		return Day == Other.Day && Type == Other.Type && Amount == Other.Amount && State == Other.State;
	}

	bool operator!=(const FDailyReward& Other) const
	{
		return !(*this == Other);
	}
};

/**
 * Struct containing player wallet/currency balances
 */
USTRUCT(BlueprintType)
struct UMG_UI_API FWalletData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wallet")
	int32 Coins = DailyRewardsConstants::DEFAULT_COINS;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wallet")
	int32 Gems = DailyRewardsConstants::DEFAULT_GEMS;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wallet")
	int32 Tokens = DailyRewardsConstants::DEFAULT_TOKENS;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wallet")
	int32 Experience = DailyRewardsConstants::DEFAULT_EXPERIENCE;

	FWalletData()
	{
		Coins = DailyRewardsConstants::DEFAULT_COINS;
		Gems = DailyRewardsConstants::DEFAULT_GEMS;
		Tokens = DailyRewardsConstants::DEFAULT_TOKENS;
		Experience = DailyRewardsConstants::DEFAULT_EXPERIENCE;
	}

	// Helper methods for currency operations
	void AddCurrency(ERewardType Type, int32 Amount)
	{
		// Validate amount
		if (Amount < 0)
		{
			DAILY_REWARDS_LOG_WARNING(TEXT("Cannot add negative amount %d"), Amount);
			return;
		}

		// Check for overflow
		int32 MaxSafeAmount = DailyRewardsConstants::MAX_AMOUNT;
		
		switch (Type)
		{
		case ERewardType::Coins:
			if (Coins > MaxSafeAmount - Amount)
			{
				DAILY_REWARDS_LOG_WARNING(TEXT("Coins overflow prevented"));
				Coins = MaxSafeAmount;
			}
			else
			{
				Coins += Amount;
			}
			break;
		case ERewardType::Gems:
			if (Gems > MaxSafeAmount - Amount)
			{
				DAILY_REWARDS_LOG_WARNING(TEXT("Gems overflow prevented"));
				Gems = MaxSafeAmount;
			}
			else
			{
				Gems += Amount;
			}
			break;
		case ERewardType::Tokens:
			if (Tokens > MaxSafeAmount - Amount)
			{
				DAILY_REWARDS_LOG_WARNING(TEXT("Tokens overflow prevented"));
				Tokens = MaxSafeAmount;
			}
			else
			{
				Tokens += Amount;
			}
			break;
		case ERewardType::Experience:
			if (Experience > MaxSafeAmount - Amount)
			{
				DAILY_REWARDS_LOG_WARNING(TEXT("Experience overflow prevented"));
				Experience = MaxSafeAmount;
			}
			else
			{
				Experience += Amount;
			}
			break;
		default:
				DAILY_REWARDS_LOG_WARNING(TEXT("Invalid reward type"));
			break;
		}
	}

	int32 GetCurrency(ERewardType Type) const
	{
		switch (Type)
		{
		case ERewardType::Coins:
			return Coins;
		case ERewardType::Gems:
			return Gems;
		case ERewardType::Tokens:
			return Tokens;
		case ERewardType::Experience:
			return Experience;
		default:
			return 0;
		}
	}

	// Validation methods
	bool ValidateBalances() const
	{
		return Coins >= 0 && Gems >= 0 && Tokens >= 0 && Experience >= 0 &&
		       Coins <= DailyRewardsConstants::MAX_AMOUNT &&
		       Gems <= DailyRewardsConstants::MAX_AMOUNT &&
		       Tokens <= DailyRewardsConstants::MAX_AMOUNT &&
		       Experience <= DailyRewardsConstants::MAX_AMOUNT;
	}

	bool CanAfford(ERewardType Type, int32 Amount) const
	{
		if (Amount < 0) return false;
		
		int32 CurrentAmount = GetCurrency(Type);
		return CurrentAmount >= Amount;
	}

	bool IsEmpty() const
	{
		return Coins == 0 && Gems == 0 && Tokens == 0 && Experience == 0;
	}

	// Comparison operators
	bool operator==(const FWalletData& Other) const
	{
		return Coins == Other.Coins && Gems == Other.Gems && 
		       Tokens == Other.Tokens && Experience == Other.Experience;
	}

	bool operator!=(const FWalletData& Other) const
	{
		return !(*this == Other);
	}
};

/**
 * Struct containing the result of a claim operation
 */
USTRUCT(BlueprintType)
struct UMG_UI_API FClaimResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Claim Result")
	bool bSuccess = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Claim Result")
	FString ErrorMessage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Claim Result")
	FDailyReward ClaimedReward;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Claim Result")
	int32 NextUnlockableDay = -1;

	FClaimResult()
	{
		bSuccess = false;
		ErrorMessage = TEXT("");
		NextUnlockableDay = -1;
	}

	FClaimResult(bool bInSuccess, const FString& InErrorMessage = TEXT(""))
	{
		bSuccess = bInSuccess;
		ErrorMessage = InErrorMessage;
	}

	FClaimResult(bool bInSuccess, const FDailyReward& InClaimedReward, const FString& InErrorMessage = TEXT(""))
	{
		bSuccess = bInSuccess;
		ClaimedReward = InClaimedReward;
		ErrorMessage = InErrorMessage;
	}

	// Validation methods
	bool IsValid() const
	{
		if (bSuccess)
		{
			return ClaimedReward.IsValid() && ErrorMessage.IsEmpty();
		}
		else
		{
			return !ErrorMessage.IsEmpty();
		}
	}

	// Comparison operators
	bool operator==(const FClaimResult& Other) const
	{
		return bSuccess == Other.bSuccess && 
		       ErrorMessage == Other.ErrorMessage && 
		       ClaimedReward == Other.ClaimedReward;
	}

	bool operator!=(const FClaimResult& Other) const
	{
		return !(*this == Other);
	}
};

/**
 * Struct for reward configuration without state (used in data assets)
 * This separates configuration data from runtime state
 */
USTRUCT(BlueprintType)
struct UMG_UI_API FRewardConfiguration
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reward Configuration")
	int32 Day = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reward Configuration")
	ERewardType Type = ERewardType::Coins;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reward Configuration")
	int32 Amount = 100;

	// Default constructor
	FRewardConfiguration() = default;

	// Constructor with parameters
	FRewardConfiguration(int32 InDay, ERewardType InType, int32 InAmount)
		: Day(InDay), Type(InType), Amount(InAmount)
	{
	}

	// Convert to FDailyReward with specified state
	FDailyReward ToDailyReward(ERewardCardState State = ERewardCardState::Locked) const
	{
		return FDailyReward(Day, Type, Amount, State);
	}

	// Validation
	bool IsValid() const
	{
		return Day >= DailyRewardsConstants::MIN_DAY && 
		       Day <= DailyRewardsConstants::MAX_DAY &&
		       Amount >= DailyRewardsConstants::MIN_AMOUNT &&
		       Amount <= DailyRewardsConstants::MAX_AMOUNT &&
		       Type != ERewardType::None;
	}
};

/**
 * Struct for player save data
 */
USTRUCT(BlueprintType)
struct UMG_UI_API FPlayerSaveData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save Data")
	FWalletData WalletData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save Data")
	TArray<FDailyReward> DailyRewards;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save Data")
	int32 CurrentDay = DailyRewardsConstants::DEFAULT_CURRENT_DAY;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save Data")
	int32 RerollsUsed = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save Data")
	int64 LastClaimTimeTicks = 0;

	FPlayerSaveData()
	{
		CurrentDay = DailyRewardsConstants::DEFAULT_CURRENT_DAY;
		RerollsUsed = 0;
		LastClaimTimeTicks = FDateTime::Now().GetTicks();
	}

	// Helper methods for FDateTime conversion
	FDateTime GetLastClaimTime() const
	{
		return FDateTime(LastClaimTimeTicks);
	}

	void SetLastClaimTime(const FDateTime& DateTime)
	{
		LastClaimTimeTicks = DateTime.GetTicks();
	}

	// Validation methods
	bool IsValid() const
	{
		return CurrentDay >= DailyRewardsConstants::MIN_DAY && 
		       CurrentDay <= DailyRewardsConstants::MAX_DAY &&
		       RerollsUsed >= 0 &&
		       WalletData.ValidateBalances() &&
		       LastClaimTimeTicks > 0;
	}

	bool ValidateDailyRewards() const
	{
		if (DailyRewards.Num() == 0) return false;
		
		for (const FDailyReward& Reward : DailyRewards)
		{
			if (!Reward.IsValid())
			{
				return false;
			}
		}
		return true;
	}

	// Comparison operators
	bool operator==(const FPlayerSaveData& Other) const
	{
		return WalletData == Other.WalletData &&
		       DailyRewards == Other.DailyRewards &&
		       CurrentDay == Other.CurrentDay &&
		       RerollsUsed == Other.RerollsUsed &&
		       LastClaimTimeTicks == Other.LastClaimTimeTicks;
	}

	bool operator!=(const FPlayerSaveData& Other) const
	{
		return !(*this == Other);
	}

	// Serialization helpers
	FString ToJsonString() const;
	bool FromJsonString(const FString& JsonString);
};
