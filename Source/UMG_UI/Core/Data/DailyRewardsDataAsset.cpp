#include "DailyRewardsDataAsset.h"
#include "UMG_UI/Core/Types/DailyRewardsTypes.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"
#include "Engine/Engine.h"

UDailyRewardsDataAsset::UDailyRewardsDataAsset()
{
    InitializeDefaultValues();
}

void UDailyRewardsDataAsset::PostLoad()
{
    Super::PostLoad();
    
    // Ensure we have default values
    if (DefaultRewardConfigurations.Num() == 0 || RewardAmountRanges.Num() == 0 || !bDefaultValuesInitialized)
    {
        InitializeDefaultValues();
    }
    
    // Validate data asset integrity
    if (!ValidateDataAsset())
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("Data validation failed, reinitializing defaults"));
        InitializeDefaultValues();
    }
}

#if WITH_EDITOR
void UDailyRewardsDataAsset::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
    Super::PostEditChangeProperty(PropertyChangedEvent);
    
    // Validate ranges and probabilities when edited
    for (auto& Pair : RewardProbabilities)
    {
        Pair.Value = FMath::Clamp(Pair.Value, 0.0f, 1.0f);
    }
    
    // Validate ranges
    for (auto& Pair : RewardAmountRanges)
    {
        if (Pair.Value.GetLowerBoundValue() > Pair.Value.GetUpperBoundValue())
        {
            Pair.Value = FInt32Range(Pair.Value.GetUpperBoundValue(), Pair.Value.GetLowerBoundValue());
        }
    }
    
    // Validate total days consistency
    if (TotalDays != DefaultRewardConfigurations.Num())
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("TotalDays (%d) doesn't match DefaultRewardConfigurations count (%d)"), TotalDays, DefaultRewardConfigurations.Num());
    }
}
#endif

void UDailyRewardsDataAsset::InitializeDefaultValues()
{
    // Prevent multiple initialization
    if (bDefaultValuesInitialized)
    {
        return;
    }
    
    // Initialize default 7-day reward cycle for demo (day 3 is current)
    DefaultRewardConfigurations.Empty();
    
    // Day 1 - Coins reward
    DefaultRewardConfigurations.Add(FRewardConfiguration(1, ERewardType::Coins, 100));
    
    // Day 2 - Tokens reward
    DefaultRewardConfigurations.Add(FRewardConfiguration(2, ERewardType::Tokens, 50));
    
    // Day 3 - Gems reward
    DefaultRewardConfigurations.Add(FRewardConfiguration(3, ERewardType::Gems, 25));
    
    // Day 4 - Experience reward
    DefaultRewardConfigurations.Add(FRewardConfiguration(4, ERewardType::Experience, 200));
    
    // Day 5 - Coins reward
    DefaultRewardConfigurations.Add(FRewardConfiguration(5, ERewardType::Coins, 150));
    
    // Day 6 - Tokens reward
    DefaultRewardConfigurations.Add(FRewardConfiguration(6, ERewardType::Tokens, 75));
    
    // Day 7 - Gems reward (big reward)
    DefaultRewardConfigurations.Add(FRewardConfiguration(7, ERewardType::Gems, 100));
    
    // Initialize reward amount ranges
    RewardAmountRanges.Empty();
    RewardAmountRanges.Add(ERewardType::Coins, FInt32Range(50, 200));
    RewardAmountRanges.Add(ERewardType::Gems, FInt32Range(10, 50));
    RewardAmountRanges.Add(ERewardType::Tokens, FInt32Range(25, 100));
    RewardAmountRanges.Add(ERewardType::Experience, FInt32Range(100, 500));
    
    // Initialize reward probabilities
    RewardProbabilities.Empty();
    RewardProbabilities.Add(ERewardType::Coins, 0.35f);
    RewardProbabilities.Add(ERewardType::Gems, 0.20f);
    RewardProbabilities.Add(ERewardType::Tokens, 0.30f);
    RewardProbabilities.Add(ERewardType::Experience, 0.15f);
    
    MaxRerolls = 3;
    TotalDays = 7;
    
    // Mark as initialized
    bDefaultValuesInitialized = true;
    
    DAILY_REWARDS_LOG_INFO(TEXT("Default values initialized successfully"));
}

bool UDailyRewardsDataAsset::ValidateDataAsset() const
{
    bool bIsValid = true;
    
    // Check if we have rewards
    if (DefaultRewardConfigurations.Num() == 0)
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("No default rewards configured"));
        bIsValid = false;
    }
    
    // Check if we have ranges
    if (RewardAmountRanges.Num() == 0)
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("No reward amount ranges configured"));
        bIsValid = false;
    }
    
    // Check if we have probabilities
    if (RewardProbabilities.Num() == 0)
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("No reward probabilities configured"));
        bIsValid = false;
    }
    
    // Validate that all reward types have ranges and probabilities
    if (!ValidateAllRewardTypes())
    {
        bIsValid = false;
    }
    
    // Validate ranges
    if (!ValidateRanges())
    {
        bIsValid = false;
    }
    
    // Validate probabilities
    if (!ValidateProbabilities())
    {
        bIsValid = false;
    }
    
    // Check total days consistency
    if (TotalDays != DefaultRewardConfigurations.Num())
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("TotalDays (%d) doesn't match DefaultRewardConfigurations count (%d)"), TotalDays, DefaultRewardConfigurations.Num());
        bIsValid = false;
    }
    
    // Validate default rewards integrity
    if (!ValidateDefaultRewards())
    {
        bIsValid = false;
    }
    
    return bIsValid;
}

bool UDailyRewardsDataAsset::ValidateProbabilities() const
{
    float TotalProbability = 0.0f;
    
    for (const auto& Pair : RewardProbabilities)
    {
        if (Pair.Value < 0.0f || Pair.Value > 1.0f)
        {
            DAILY_REWARDS_LOG_ERROR(TEXT("Invalid probability for %s: %f (must be 0.0-1.0)"), 
                *UEnum::GetValueAsString(Pair.Key), Pair.Value);
            return false;
        }
        TotalProbability += Pair.Value;
    }
    
    // Allow some tolerance for floating point precision
    if (FMath::Abs(TotalProbability - 1.0f) > 0.01f)
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("Total probability is %f, should be 1.0"), TotalProbability);
        return false;
    }
    
    return true;
}

bool UDailyRewardsDataAsset::ValidateRanges() const
{
    for (const auto& Pair : RewardAmountRanges)
    {
        if (Pair.Value.GetLowerBoundValue() < 0)
        {
            DAILY_REWARDS_LOG_ERROR(TEXT("Invalid range for %s: minimum value cannot be negative"), 
                *UEnum::GetValueAsString(Pair.Key));
            return false;
        }
        
        if (Pair.Value.GetLowerBoundValue() > Pair.Value.GetUpperBoundValue())
        {
            DAILY_REWARDS_LOG_ERROR(TEXT("Invalid range for %s: minimum (%d) > maximum (%d)"), 
                *UEnum::GetValueAsString(Pair.Key), Pair.Value.GetLowerBoundValue(), Pair.Value.GetUpperBoundValue());
            return false;
        }
    }
    
    return true;
}

bool UDailyRewardsDataAsset::ValidateAllRewardTypes() const
{
    bool bIsValid = true;
    
    // Define all valid reward types (excluding None)
    TArray<ERewardType> ValidRewardTypes = {
        ERewardType::Coins,
        ERewardType::Gems,
        ERewardType::Tokens,
        ERewardType::Experience
    };
    
    // Check that all reward types have ranges configured
    for (ERewardType RewardType : ValidRewardTypes)
    {
        if (!RewardAmountRanges.Contains(RewardType))
        {
            DAILY_REWARDS_LOG_ERROR(TEXT("Missing reward amount range for %s"), 
                *UEnum::GetValueAsString(RewardType));
            bIsValid = false;
        }
        
        if (!RewardProbabilities.Contains(RewardType))
        {
            DAILY_REWARDS_LOG_ERROR(TEXT("Missing reward probability for %s"), 
                *UEnum::GetValueAsString(RewardType));
            bIsValid = false;
        }
    }
    
    // Check for invalid reward types in ranges
    for (const auto& Pair : RewardAmountRanges)
    {
        if (Pair.Key == ERewardType::None)
        {
            DAILY_REWARDS_LOG_ERROR(TEXT("Invalid reward type 'None' found in reward amount ranges"));
            bIsValid = false;
        }
        else if (!ValidRewardTypes.Contains(Pair.Key))
        {
            DAILY_REWARDS_LOG_ERROR(TEXT("Unknown reward type %s found in reward amount ranges"), 
                *UEnum::GetValueAsString(Pair.Key));
            bIsValid = false;
        }
    }
    
    // Check for invalid reward types in probabilities
    for (const auto& Pair : RewardProbabilities)
    {
        if (Pair.Key == ERewardType::None)
        {
            DAILY_REWARDS_LOG_ERROR(TEXT("Invalid reward type 'None' found in reward probabilities"));
            bIsValid = false;
        }
        else if (!ValidRewardTypes.Contains(Pair.Key))
        {
            DAILY_REWARDS_LOG_ERROR(TEXT("Unknown reward type %s found in reward probabilities"), 
                *UEnum::GetValueAsString(Pair.Key));
            bIsValid = false;
        }
    }
    
    return bIsValid;
}

bool UDailyRewardsDataAsset::ValidateDefaultRewards() const
{
    bool bIsValid = true;
    
    for (int32 i = 0; i < DefaultRewardConfigurations.Num(); ++i)
    {
        const FRewardConfiguration& Config = DefaultRewardConfigurations[i];
        
        // Check day number consistency
        if (Config.Day != (i + 1))
        {
            DAILY_REWARDS_LOG_ERROR(TEXT("Default reward configuration at index %d has incorrect day number %d (expected %d)"), 
                i, Config.Day, i + 1);
            bIsValid = false;
        }
        
        // Check for invalid reward types
        if (Config.Type == ERewardType::None)
        {
            DAILY_REWARDS_LOG_ERROR(TEXT("Default reward configuration for day %d has invalid reward type 'None'"), Config.Day);
            bIsValid = false;
        }
        
        // Check for negative amounts
        if (Config.Amount < 0)
        {
            DAILY_REWARDS_LOG_ERROR(TEXT("Default reward configuration for day %d has negative amount %d"), 
                Config.Day, Config.Amount);
            bIsValid = false;
        }
        
        // Check if amount is within configured range
        const FInt32Range* Range = RewardAmountRanges.Find(Config.Type);
        if (Range)
        {
            if (Config.Amount < Range->GetLowerBoundValue() || Config.Amount > Range->GetUpperBoundValue())
            {
                DAILY_REWARDS_LOG_WARNING(TEXT("Default reward configuration for day %d amount %d is outside configured range [%d, %d] for %s"), 
                    Config.Day, Config.Amount, Range->GetLowerBoundValue(), Range->GetUpperBoundValue(), 
                    *UEnum::GetValueAsString(Config.Type));
            }
        }
    }
    
    return bIsValid;
}
