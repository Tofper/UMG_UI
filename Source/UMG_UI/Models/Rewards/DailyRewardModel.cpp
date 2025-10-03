#include "DailyRewardModel.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"

UDailyRewardModel::UDailyRewardModel()
{
    // Initialize with empty reward data
    RewardData = FDailyReward();
}

void UDailyRewardModel::InitializeReward(const FDailyReward& InitialData)
{
    RewardData = InitialData;
    Initialize();
    NotifyModelChanged();
    DAILY_REWARDS_LOG_MODEL(TEXT("Initialized Day %d reward - Type: %s, Amount: %d"), 
           RewardData.Day, 
           *UEnum::GetValueAsString(RewardData.Type), 
           RewardData.Amount);
}

void UDailyRewardModel::SetState(ERewardCardState NewState)
{
    if (RewardData.State != NewState)
    {
        ERewardCardState OldState = RewardData.State;
        RewardData.State = NewState;
        NotifyModelChanged();
        DAILY_REWARDS_LOG_MODEL(TEXT("Day %d state changed from %s to %s"), 
               RewardData.Day,
               *UEnum::GetValueAsString(OldState),
               *UEnum::GetValueAsString(NewState));
    }
}

void UDailyRewardModel::SetRewardDataSilent(const FDailyReward& NewData)
{
    if (RewardData.Day != NewData.Day || 
        RewardData.Type != NewData.Type || 
        RewardData.Amount != NewData.Amount ||
        RewardData.State != NewData.State)
    {
        RewardData = NewData;
        DAILY_REWARDS_LOG_MODEL(TEXT("Updated Day %d reward data (silent)"), RewardData.Day);
    }
}

bool UDailyRewardModel::CanBeClaimed() const
{
    return RewardData.State == ERewardCardState::Available;
}

void UDailyRewardModel::SetAmount(int32 NewAmount)
{
    if (NewAmount < 0)
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("Invalid amount for Day %d: %d (must be >= 0)"), RewardData.Day, NewAmount);
        return;
    }
    
    if (RewardData.Amount != NewAmount)
    {
        RewardData.Amount = NewAmount;
        NotifyModelChanged();
        DAILY_REWARDS_LOG_MODEL(TEXT("Day %d amount changed to %d"), RewardData.Day, NewAmount);
    }
}

void UDailyRewardModel::SetRewardType(ERewardType NewType)
{
    if (RewardData.Type != NewType)
    {
        RewardData.Type = NewType;
        NotifyModelChanged();
        DAILY_REWARDS_LOG_MODEL(TEXT("Day %d type changed to %s"), 
               RewardData.Day, 
               *UEnum::GetValueAsString(NewType));
    }
}
