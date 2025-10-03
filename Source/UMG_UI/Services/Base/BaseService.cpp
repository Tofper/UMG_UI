#include "BaseService.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"

UBaseService::UBaseService()
{
    bIsInitialized = false;
}

void UBaseService::Initialize()
{
    bIsInitialized = true;
    DAILY_REWARDS_LOG_SERVICE(TEXT("%s initialized"), *GetServiceName());
}

void UBaseService::Shutdown()
{
    bIsInitialized = false;
    DAILY_REWARDS_LOG_SERVICE(TEXT("%s shutdown"), *GetServiceName());
}


