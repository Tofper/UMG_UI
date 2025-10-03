#include "DailyRewardsSystemModel.h"
#include "Engine/Engine.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"

UDailyRewardsSystemModel::UDailyRewardsSystemModel()
{
    CurrentDay = DEFAULT_CURRENT_DAY;
    RerollsUsed = 0;
    LastClaimTime = FDateTime::Now();
}

void UDailyRewardsSystemModel::BeginDestroy()
{
    // Perform cleanup before parent
    CleanupRewardModels();
    
    Super::BeginDestroy();
}

void UDailyRewardsSystemModel::InitializeSystem(const FPlayerSaveData& SaveData)
{
    CurrentDay = SaveData.CurrentDay;
    RerollsUsed = SaveData.RerollsUsed;
    LastClaimTime = SaveData.GetLastClaimTime();
    
    DAILY_REWARDS_LOG_MODEL(TEXT("InitializeSystem called with %d rewards"), SaveData.DailyRewards.Num());
    
    // Create reward models from save data
    CreateRewardModels(SaveData.DailyRewards);
    
    Initialize();
    NotifyModelChanged();
    DAILY_REWARDS_LOG_MODEL(TEXT("Initialized system - Current Day: %d, Rerolls Used: %d"), CurrentDay, RerollsUsed);
}

void UDailyRewardsSystemModel::SetLastClaimTime(const FDateTime& NewTime)
{
    LastClaimTime = NewTime;
    NotifyModelChanged();
}

UDailyRewardModel* UDailyRewardsSystemModel::GetRewardForDay(int32 Day)
{
    if (!IsValidDay(Day))
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("Invalid day: %d"), Day);
        return nullptr;
    }
    
    if (UDailyRewardModel* const* FoundModel = RewardModelMap.Find(Day))
    {
        return *FoundModel;
    }
    
    return nullptr;
}

void UDailyRewardsSystemModel::UpdateRewardsData(const TArray<FDailyReward>& NewRewards)
{
    DAILY_REWARDS_LOG_MODEL(TEXT("UpdateRewardsData called with %d rewards"), NewRewards.Num());
    
    // Update existing models
    for (const FDailyReward& NewReward : NewRewards)
    {
        if (UDailyRewardModel* ExistingModel = GetRewardForDay(NewReward.Day))
        {
            DAILY_REWARDS_LOG_MODEL(TEXT("Updating existing model for Day %d - Type: %s, Amount: %d, State: %s"), 
                NewReward.Day,
                *UEnum::GetValueAsString(NewReward.Type),
                NewReward.Amount,
                *UEnum::GetValueAsString(NewReward.State));
            
            // Update the existing model's data silently to avoid multiple notifications
            ExistingModel->SetRewardDataSilent(NewReward);
        }
        else
        {
            DAILY_REWARDS_LOG_WARNING(TEXT("No existing model found for Day %d, creating new one"), NewReward.Day);
            // Create a model if one doesn't exist
            UDailyRewardModel* NewModel = NewObject<UDailyRewardModel>(this);
            NewModel->InitializeReward(NewReward);
            DailyRewards.Add(NewModel);
        }
    }
    
    // Single notification after all models have been updated
    NotifyModelChanged();
    DAILY_REWARDS_LOG_MODEL(TEXT("Updated existing rewards data with %d rewards"), NewRewards.Num());
}

void UDailyRewardsSystemModel::UpdateRewardState(int32 Day, ERewardCardState NewState)
{
    UDailyRewardModel* RewardModel = GetRewardForDay(Day);
    if (RewardModel)
    {
        RewardModel->SetState(NewState);
        NotifyModelChanged();
    }
    else
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("Could not find reward for day %d"), Day);
    }
}

bool UDailyRewardsSystemModel::CanClaimDay(int32 Day) const
{
    if (!IsValidDay(Day))
    {
        return false;
    }
    
    UDailyRewardModel* RewardModel = const_cast<UDailyRewardsSystemModel*>(this)->GetRewardForDay(Day);
    return RewardModel && RewardModel->CanBeClaimed();
}

bool UDailyRewardsSystemModel::CanReroll(int32 MaxRerolls) const
{
    return RerollsUsed < MaxRerolls;
}

void UDailyRewardsSystemModel::IncrementRerollCount()
{
    RerollsUsed++;
    NotifyModelChanged();
    DAILY_REWARDS_LOG_MODEL(TEXT("Reroll count incremented to %d"), RerollsUsed);
}

void UDailyRewardsSystemModel::ClaimReward(int32 Day)
{
    UDailyRewardModel* RewardModel = GetRewardForDay(Day);
    if (RewardModel && RewardModel->CanBeClaimed())
    {
        RewardModel->SetState(ERewardCardState::Claimed);
        LastClaimTime = FDateTime::Now();
        NotifyModelChanged();
        DAILY_REWARDS_LOG_MODEL(TEXT("Claimed reward for day %d"), Day);
    }
}

FPlayerSaveData UDailyRewardsSystemModel::GetSaveData() const
{
    DAILY_REWARDS_LOG_MODEL(TEXT("GetSaveData called"));
    DAILY_REWARDS_LOG_MODEL(TEXT("DailyRewards array has %d models"), DailyRewards.Num());
    
    FPlayerSaveData SaveData;
    SaveData.CurrentDay = CurrentDay;
    SaveData.RerollsUsed = RerollsUsed;
    SaveData.SetLastClaimTime(LastClaimTime);
    
    DAILY_REWARDS_LOG_MODEL(TEXT("System data - CurrentDay: %d, RerollsUsed: %d"), CurrentDay, RerollsUsed);
    
    // Convert reward models to FDailyReward structs
    for (int32 i = 0; i < DailyRewards.Num(); ++i)
    {
        UDailyRewardModel* RewardModel = DailyRewards[i];
        if (RewardModel)
        {
            FDailyReward RewardData = RewardModel->GetRewardData();
            SaveData.DailyRewards.Add(RewardData);
            DAILY_REWARDS_LOG_MODEL(TEXT("Added reward %d - Day: %d, Type: %s, Amount: %d, State: %s"), 
                i, RewardData.Day, *UEnum::GetValueAsString(RewardData.Type), RewardData.Amount, *UEnum::GetValueAsString(RewardData.State));
        }
        else
        {
            DAILY_REWARDS_LOG_WARNING(TEXT("Reward model %d is NULL"), i);
        }
    }
    
    DAILY_REWARDS_LOG_MODEL(TEXT("GetSaveData returning %d rewards"), SaveData.DailyRewards.Num());
    return SaveData;
}

bool UDailyRewardsSystemModel::IsValidDay(int32 Day) const
{
    return Day >= MIN_DAY && Day <= MAX_DAYS;
}

void UDailyRewardsSystemModel::CreateRewardModels(const TArray<FDailyReward>& RewardData)
{
    DAILY_REWARDS_LOG_MODEL(TEXT("CreateRewardModels called with %d rewards"), RewardData.Num());
    
    CleanupRewardModels();
    
    for (const FDailyReward& Reward : RewardData)
    {
        DAILY_REWARDS_LOG_MODEL(TEXT("Creating model for Day %d - Type: %s, Amount: %d, State: %s"), 
            Reward.Day,
            *UEnum::GetValueAsString(Reward.Type),
            Reward.Amount,
            *UEnum::GetValueAsString(Reward.State));
            
        UDailyRewardModel* RewardModel = NewObject<UDailyRewardModel>(this);
        if (RewardModel)
        {
            RewardModel->InitializeReward(Reward);
            DailyRewards.Add(RewardModel);
            DAILY_REWARDS_LOG_MODEL(TEXT("Successfully created and added model for Day %d"), Reward.Day);
        }
        else
        {
            DAILY_REWARDS_LOG_ERROR(TEXT("Failed to create model for Day %d"), Reward.Day);
        }
    }
    
    // Update the lookup map
    UpdateRewardModelMap();
    
    DAILY_REWARDS_LOG_MODEL(TEXT("Created %d reward models total"), DailyRewards.Num());
}

void UDailyRewardsSystemModel::CleanupRewardModels()
{
    // Clear the map first to avoid dangling references
    RewardModelMap.Empty();
    
    // Only call Shutdown if the object is still valid (not garbage collected)
    for (UDailyRewardModel* RewardModel : DailyRewards)
    {
        if (IsValid(RewardModel))
        {
            RewardModel->Shutdown();
        }
    }
    
    // Clear the array
    DailyRewards.Empty();
}

void UDailyRewardsSystemModel::UpdateRewardModelMap()
{
    RewardModelMap.Empty();
    for (UDailyRewardModel* RewardModel : DailyRewards)
    {
        if (IsValid(RewardModel))
        {
            RewardModelMap.Add(RewardModel->GetDay(), RewardModel);
        }
    }
}
