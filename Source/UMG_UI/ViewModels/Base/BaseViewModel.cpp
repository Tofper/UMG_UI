#include "BaseViewModel.h"
#include "UObject/NameTypes.h"
#include "Engine/Engine.h"
#include "MVVMViewModelBase.h"
#include "MVVMSubsystem.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"

UBaseViewModel::UBaseViewModel()
{
	bIsInitialized = false;
	bIsEnabled = true;
}

void UBaseViewModel::Initialize()
{
	if (!bIsInitialized)
	{
		bIsInitialized = true;
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(bIsInitialized);
		OnInitialize();
		
	}
}

void UBaseViewModel::Shutdown()
{
	if (bIsInitialized)
	{
		OnShutdown();
		bIsInitialized = false;
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(bIsInitialized);
		
	}
}

void UBaseViewModel::SetbIsEnabled(bool bNewEnabled)
{
	if (UE_MVVM_SET_PROPERTY_VALUE(bIsEnabled, bNewEnabled))
	{
	}
}