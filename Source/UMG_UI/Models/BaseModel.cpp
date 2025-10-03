#include "BaseModel.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"

UBaseModel::UBaseModel()
{
    bIsInitialized = false;
}

void UBaseModel::NotifyModelChanged()
{
    // Broadcast the change event to all observers
    OnModelChanged.Broadcast();
}

void UBaseModel::Initialize()
{
    bIsInitialized = true;
    DAILY_REWARDS_LOG_MODEL(TEXT("%s initialized"), *GetClass()->GetName());
}

void UBaseModel::Shutdown()
{
    bIsInitialized = false;
    OnModelChanged.Clear();
    DAILY_REWARDS_LOG_MODEL(TEXT("%s shutdown"), *GetClass()->GetName());
} 