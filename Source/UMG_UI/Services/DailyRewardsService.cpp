#include "DailyRewardsService.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"
#include "UMG_UI/Models/Player/PlayerWalletModel.h"

UDailyRewardsService::UDailyRewardsService()
{
    RewardsDataAsset = nullptr;
}

void UDailyRewardsService::InitializeWithDataAsset(UDailyRewardsDataAsset* DataAsset)
{
    
    if (!DataAsset)
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("Cannot initialize with NULL data asset"));
        return;
    }
    
    RewardsDataAsset = DataAsset;
    Initialize();
    
}

bool UDailyRewardsService::CanClaimReward(int32 Day, UDailyRewardsSystemModel* Model) const
{
    // Input validation
    if (!Model)
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("CanClaimReward called with NULL model"));
        return false;
    }
    
    if (!IsInitialized())
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("Service not initialized"));
        return false;
    }
    
    if (!IsValidDay(Day))
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("Invalid day: %d"), Day);
        return false;
    }

    // Get the reward for this day
    UDailyRewardModel* RewardModel = Model->GetRewardForDay(Day);
    if (!RewardModel)
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("No reward model found for day %d"), Day);
        return false;
    }

    // Check if reward can be claimed
    if (!RewardModel->CanBeClaimed())
    {
        return false;
    }
    return true;
}

bool UDailyRewardsService::CanReroll(UDailyRewardsSystemModel* Model) const
{
    if (!Model)
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("CanReroll called with NULL model"));
        return false;
    }
    
    if (!IsInitialized())
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("Service not initialized"));
        return false;
    }

    int32 MaxRerolls = GetMaxRerolls();
    return Model->CanReroll(MaxRerolls);
}

TArray<FDailyReward> UDailyRewardsService::GenerateNewRewardsPreservingClaimed(int32 CurrentDay, const TArray<FDailyReward>& ExistingRewards) const
{
    TArray<FDailyReward> NewRewards;

    // Input validation
    if (!IsInitialized())
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("Service not initialized"));
        return NewRewards;
    }
    
    if (!IsValidDay(CurrentDay))
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("Invalid current day: %d"), CurrentDay);
        return NewRewards;
    }

    if (!RewardsDataAsset)
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("Cannot generate rewards without data asset"));
        return NewRewards;
    }

    int32 TotalDays = RewardsDataAsset->TotalDays;
    if (TotalDays <= 0 || TotalDays > MAX_DAYS)
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("Invalid total days: %d"), TotalDays);
        return NewRewards;
    }

    // Create a map for O(1) lookup instead of O(n) linear search
    TMap<int32, FDailyReward> ExistingRewardMap;
    for (const FDailyReward& ExistingReward : ExistingRewards)
    {
        ExistingRewardMap.Add(ExistingReward.Day, ExistingReward);
    }
    
    for (int32 Day = MIN_DAY; Day <= TotalDays; ++Day)
    {
        FDailyReward NewReward;
        
        // Check if this reward was already claimed using O(1) map lookup
        if (const FDailyReward* ExistingReward = ExistingRewardMap.Find(Day))
        {
            if (ExistingReward->State == ERewardCardState::Claimed)
            {
                // Preserve the claimed reward exactly as it was
                NewReward = *ExistingReward;
            }
            else
            {
                // Generate random reward for unclaimed days
                NewReward = GenerateRandomReward(Day);
                
                // Use service logic to determine appropriate state
                NewReward.State = DetermineRewardStateWithExisting(Day, CurrentDay, *ExistingReward);
            }
        }
        else
        {
            // No existing reward found, generate one
            NewReward = GenerateRandomReward(Day);
            
            // Use service logic to determine appropriate state
            NewReward.State = DetermineRewardState(Day, CurrentDay);
        }
        
        NewRewards.Add(NewReward);
    }

    ValidateRewardData(NewRewards);
    
    return NewRewards;
}

FDailyReward UDailyRewardsService::GenerateRandomReward(int32 Day) const
{
    FDailyReward NewReward;
    
    // Input validation
    if (!IsValidDay(Day))
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("Invalid day for reward generation: %d"), Day);
        Day = FMath::Clamp(Day, MIN_DAY, MAX_DAYS);
    }
    
    NewReward.Day = Day;
    NewReward.Type = SelectRandomRewardType();
    NewReward.Amount = GenerateRewardAmount(NewReward.Type);
    NewReward.State = ERewardCardState::Locked;

    return NewReward;
}

ERewardCardState UDailyRewardsService::DetermineRewardState(int32 Day, int32 CurrentDay) const
{
    // Business logic: rewards are available if they are for the current day or earlier
    if (Day <= CurrentDay)
    {
        return ERewardCardState::Available;
    }
    else
    {
        return ERewardCardState::Locked;
    }
}

ERewardCardState UDailyRewardsService::DetermineRewardStateWithExisting(int32 Day, int32 CurrentDay, const FDailyReward& ExistingReward) const
{
    // If the existing reward is already claimed, preserve that state
    if (ExistingReward.State == ERewardCardState::Claimed)
    {
        return ERewardCardState::Claimed;
    }
    
    // Otherwise, use the standard logic
    return DetermineRewardState(Day, CurrentDay);
}

FClaimResult UDailyRewardsService::ClaimReward(int32 Day, const FDailyReward& Reward, UDailyRewardsSystemModel* Model)
{
    FClaimResult Result;

    // Validate inputs
    if (!Model)
    {
        Result.bSuccess = false;
        Result.ErrorMessage = TEXT("Invalid system model");
        DAILY_REWARDS_LOG_ERROR(TEXT("ClaimReward failed: Invalid system model"));
        return Result;
    }

    if (!CanClaimReward(Day, Model))
    {
        Result.bSuccess = false;
        Result.ErrorMessage = TEXT("Cannot claim this reward");
        DAILY_REWARDS_LOG_WARNING(TEXT("ClaimReward failed: Cannot claim reward for day %d"), Day);
        return Result;
    }

    if (!IsRewardValid(Reward))
    {
        Result.bSuccess = false;
        Result.ErrorMessage = TEXT("Invalid reward data");
        DAILY_REWARDS_LOG_ERROR(TEXT("ClaimReward failed: Invalid reward data"));
        return Result;
    }

    // Process the claim - update system model
    Model->ClaimReward(Day);
    
    // Get next unlockable day for ViewModel to handle
    int32 NextUnlockableDay = GetNextUnlockableDay(Model);

    Result.bSuccess = true;
    Result.ClaimedReward = Reward;
    Result.NextUnlockableDay = NextUnlockableDay;
    
    DAILY_REWARDS_LOG_INFO(TEXT("ClaimReward completed successfully for day %d"), Day);
    return Result;
}

FClaimResult UDailyRewardsService::ClaimRewardWithWallet(int32 Day, const FDailyReward& Reward, UDailyRewardsSystemModel* SystemModel, UPlayerWalletModel* WalletModel)
{
    FClaimResult Result;

    // Validate inputs
    if (!SystemModel)
    {
        Result.bSuccess = false;
        Result.ErrorMessage = TEXT("Invalid system model");
        DAILY_REWARDS_LOG_ERROR(TEXT("ClaimRewardWithWallet failed: Invalid system model"));
        return Result;
    }

    if (!WalletModel)
    {
        Result.bSuccess = false;
        Result.ErrorMessage = TEXT("Invalid wallet model");
        DAILY_REWARDS_LOG_ERROR(TEXT("ClaimRewardWithWallet failed: Invalid wallet model"));
        return Result;
    }

    if (!CanClaimReward(Day, SystemModel))
    {
        Result.bSuccess = false;
        Result.ErrorMessage = TEXT("Cannot claim this reward");
        DAILY_REWARDS_LOG_WARNING(TEXT("ClaimRewardWithWallet failed: Cannot claim reward for day %d"), Day);
        return Result;
    }

    if (!IsRewardValid(Reward))
    {
        Result.bSuccess = false;
        Result.ErrorMessage = TEXT("Invalid reward data");
        DAILY_REWARDS_LOG_ERROR(TEXT("ClaimRewardWithWallet failed: Invalid reward data"));
        return Result;
    }

    // Process the claim - update system model
    SystemModel->UpdateRewardState(Day, ERewardCardState::Claimed);
    
    // Update wallet with reward
    WalletModel->ApplyReward(Reward.Type, Reward.Amount);
    
    // Get next unlockable day for ViewModel to handle
    int32 NextUnlockableDay = GetNextUnlockableDay(SystemModel);

    Result.bSuccess = true;
    Result.ClaimedReward = Reward;
    Result.NextUnlockableDay = NextUnlockableDay;
    
    DAILY_REWARDS_LOG_INFO(TEXT("ClaimRewardWithWallet completed successfully for day %d"), Day);
    return Result;
}

void UDailyRewardsService::CheckAndResetDailyRewards(UDailyRewardsSystemModel* Model)
{
    if (!Model)
    {
        return;
    }

    FDateTime LastClaim = Model->GetLastClaimTime();
    
    if (IsNewDay(LastClaim))
    {
        // For demo purposes, we don't auto-advance days
        // This could be extended to auto-advance to next day
    }
}

TArray<FDailyReward> UDailyRewardsService::GetDefaultRewards() const
{
    if (RewardsDataAsset)
    {
        TArray<FDailyReward> DefaultRewards;
        const TArray<FRewardConfiguration>& Configurations = RewardsDataAsset->DefaultRewardConfigurations;
        
        for (const FRewardConfiguration& Config : Configurations)
        {
            DefaultRewards.Add(Config.ToDailyReward(ERewardCardState::Locked));
        }
        
        return DefaultRewards;
    }
    
    DAILY_REWARDS_LOG_CRITICAL(TEXT("No data asset available for default rewards! Returning empty array!"));
    return TArray<FDailyReward>();
}

TArray<FDailyReward> UDailyRewardsService::GenerateDefaultRewardsWithStates(int32 CurrentDay) const
{
    TArray<FDailyReward> DefaultRewards;
    
    if (!IsInitialized())
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("Service not initialized"));
        return DefaultRewards;
    }
    
    if (!IsValidDay(CurrentDay))
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("Invalid current day: %d"), CurrentDay);
        return DefaultRewards;
    }
    
    if (!RewardsDataAsset)
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("Cannot generate default rewards without data asset"));
        return DefaultRewards;
    }
    
    const TArray<FRewardConfiguration>& Configurations = RewardsDataAsset->DefaultRewardConfigurations;
    
    for (const FRewardConfiguration& Config : Configurations)
    {
        // Apply business logic: Days 1-3 are available, 4-7 are locked
        // This is the centralized business rule that was previously in PlayerDataService
        ERewardCardState State = DetermineRewardState(Config.Day, CurrentDay);
        DefaultRewards.Add(Config.ToDailyReward(State));
    }
    
    DAILY_REWARDS_LOG_SERVICE(TEXT("Generated %d default rewards with states for current day %d"), 
        DefaultRewards.Num(), CurrentDay);
    
    return DefaultRewards;
}

int32 UDailyRewardsService::GetMaxRerolls() const
{
    if (RewardsDataAsset && RewardsDataAsset->MaxRerolls > 0)
    {
        return RewardsDataAsset->MaxRerolls;
    }
    
    return DEFAULT_MAX_REROLLS; // Default fallback
}

bool UDailyRewardsService::IsDataAssetLoaded() const
{
    return (RewardsDataAsset != nullptr);
}

int32 UDailyRewardsService::GetNextUnlockableDay(UDailyRewardsSystemModel* Model) const
{
    if (!Model)
    {
        return -1;
    }

    int32 CurrentDay = Model->GetCurrentDay();
    int32 NextDay = CurrentDay + 1;

    if (Model->IsValidDay(NextDay))
    {
        UDailyRewardModel* NextReward = Model->GetRewardForDay(NextDay);
        if (NextReward && NextReward->IsLocked())
        {
            return NextDay;
        }
    }
    
    return -1; // No unlockable day found
}

bool UDailyRewardsService::IsRewardValid(const FDailyReward& Reward) const
{
    return Reward.Day >= 1 && 
           Reward.Amount > 0 && 
           Reward.Type != ERewardType::None;
}

bool UDailyRewardsService::HasPlayerClaimedPreviousDays(int32 Day, UDailyRewardsSystemModel* Model) const
{
    if (!Model)
    {
        return false;
    }

    for (int32 PreviousDay = 1; PreviousDay < Day; ++PreviousDay)
    {
        UDailyRewardModel* PreviousReward = Model->GetRewardForDay(PreviousDay);
        if (PreviousReward && !PreviousReward->IsClaimed())
        {
            return false;
        }
    }

    return true;
}

ERewardType UDailyRewardsService::SelectRandomRewardType() const
{
    if (!RewardsDataAsset || RewardsDataAsset->RewardProbabilities.Num() == 0)
    {
        // Fallback to simple random selection using valid reward types
        TArray<ERewardType> ValidTypes = {ERewardType::Coins, ERewardType::Gems, ERewardType::Tokens, ERewardType::Experience};
        int32 RandomIndex = FMath::RandRange(0, ValidTypes.Num() - 1);
        return ValidTypes[RandomIndex];
    }

    // Use weighted random selection based on probabilities
    float RandomValue = FMath::FRand();
    float CumulativeProbability = 0.0f;

    for (const auto& Pair : RewardsDataAsset->RewardProbabilities)
    {
        if (!IsValidRewardType(Pair.Key))
        {
            continue; // Skip invalid reward types
        }
        
        CumulativeProbability += Pair.Value;
        if (RandomValue <= CumulativeProbability)
        {
            return Pair.Key;
        }
    }

    // Fallback to coins if no valid type found
    return ERewardType::Coins;
}

int32 UDailyRewardsService::GenerateRewardAmount(ERewardType Type) const
{
    // Input validation
    if (!IsValidRewardType(Type))
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("Invalid reward type for amount generation"));
        return MIN_REWARD_AMOUNT;
    }
    
    if (!RewardsDataAsset)
    {
        // Fallback ranges if data asset is not available
        switch (Type)
        {
            case ERewardType::Coins: return FMath::RandRange(DEFAULT_COINS_RANGE_MIN, DEFAULT_COINS_RANGE_MAX);
            case ERewardType::Gems: return FMath::RandRange(DEFAULT_GEMS_RANGE_MIN, DEFAULT_GEMS_RANGE_MAX);
            case ERewardType::Tokens: return FMath::RandRange(DEFAULT_TOKENS_RANGE_MIN, DEFAULT_TOKENS_RANGE_MAX);
            case ERewardType::Experience: return FMath::RandRange(DEFAULT_XP_RANGE_MIN, DEFAULT_XP_RANGE_MAX);
            default: return MIN_REWARD_AMOUNT;
        }
    }

    // Use a safer approach to get the range
    const FInt32Range* Range = RewardsDataAsset->RewardAmountRanges.Find(Type);
    if (Range)
    {
        int32 MinValue = Range->GetLowerBoundValue();
        int32 MaxValue = Range->GetUpperBoundValue();
        
        // Validate range values
        if (MinValue < MIN_REWARD_AMOUNT || MaxValue < MinValue)
        {
            DAILY_REWARDS_LOG_WARNING(TEXT("Invalid range for reward type %s"), *UEnum::GetValueAsString(Type));
            return MIN_REWARD_AMOUNT;
        }
        
        return FMath::RandRange(MinValue, MaxValue);
    }
    
    // Fallback if range not found
    return MIN_REWARD_AMOUNT;
}

bool UDailyRewardsService::IsNewDay(const FDateTime& LastClaimTime) const
{
    FDateTime Now = FDateTime::Now();
    FTimespan TimeDifference = Now - LastClaimTime;
    
    return TimeDifference.GetTotalDays() >= 1.0;
}

void UDailyRewardsService::ValidateRewardData(TArray<FDailyReward>& Rewards) const
{
    for (FDailyReward& Reward : Rewards)
    {
        // Ensure valid day
        if (!IsValidDay(Reward.Day))
        {
            Reward.Day = FMath::Clamp(Reward.Day, MIN_DAY, MAX_DAYS);
        }

        // Ensure valid amount
        if (Reward.Amount < MIN_REWARD_AMOUNT)
        {
            Reward.Amount = MIN_REWARD_AMOUNT;
        }

        // Ensure valid type
        if (!IsValidRewardType(Reward.Type))
        {
            Reward.Type = ERewardType::Coins;
        }
    }
}

bool UDailyRewardsService::IsValidDay(int32 Day) const
{
    return Day >= MIN_DAY && Day <= MAX_DAYS;
}

bool UDailyRewardsService::IsValidRewardType(ERewardType Type) const
{
    return Type != ERewardType::None && 
           Type >= ERewardType::Coins && 
           Type <= ERewardType::Experience;
}

FClaimResult UDailyRewardsService::ExecuteReroll(UDailyRewardsSystemModel* SystemModel, UPlayerWalletModel* WalletModel)
{
    FClaimResult Result;
    
    // Validate inputs
    if (!SystemModel)
    {
        Result.bSuccess = false;
        Result.ErrorMessage = TEXT("Invalid system model");
        DAILY_REWARDS_LOG_ERROR(TEXT("ExecuteReroll failed: Invalid system model"));
        return Result;
    }
    
    if (!CanReroll(SystemModel))
    {
        Result.bSuccess = false;
        Result.ErrorMessage = TEXT("Cannot reroll - conditions not met");
        DAILY_REWARDS_LOG_WARNING(TEXT("ExecuteReroll failed: Cannot reroll"));
        return Result;
    }
    
    // Increment reroll count in model
    SystemModel->IncrementRerollCount();
    
    // Get current rewards to preserve claimed states
    TArray<FDailyReward> CurrentRewards = SystemModel->GetSaveData().DailyRewards;
    
    // Generate rewards while preserving claimed ones
    TArray<FDailyReward> NewRewards = GenerateNewRewardsPreservingClaimed(SystemModel->GetCurrentDay(), CurrentRewards);
    
    // Update system model with rewards
    SystemModel->UpdateRewardsData(NewRewards);
    
    Result.bSuccess = true;
    Result.ErrorMessage = TEXT("Reroll executed successfully");
    
    DAILY_REWARDS_LOG_INFO(TEXT("ExecuteReroll completed successfully"));
    return Result;
}