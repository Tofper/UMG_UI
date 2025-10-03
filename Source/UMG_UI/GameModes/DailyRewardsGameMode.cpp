#include "DailyRewardsGameMode.h"
#include "UMG_UI/Subsystems/DailyRewardsSubsystem.h"
#include "UMG_UI/Controllers/DailyRewardsPlayerController.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "TimerManager.h"

ADailyRewardsGameMode::ADailyRewardsGameMode()
{
	// Set default player controller class
	PlayerControllerClass = ADailyRewardsPlayerController::StaticClass();
	
	// Set default pawn class to None since this is a UI-focused demo
	DefaultPawnClass = nullptr;
	
	// Disable tick since we don't need per-frame updates
	PrimaryActorTick.bCanEverTick = false;
}

void ADailyRewardsGameMode::BeginPlay()
{
	Super::BeginPlay();
	
	// Show the Daily Rewards UI after configured delay if auto-show is enabled
	if (bAutoShowUIOnStart)
	{
		FTimerHandle TimerHandle;
		GetWorldTimerManager().SetTimer(TimerHandle, this, &ADailyRewardsGameMode::ShowDailyRewardsUI, UIShowDelay, false);
	}
}

UDailyRewardsSubsystem* ADailyRewardsGameMode::GetDailyRewardsSubsystem() const
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		return GameInstance->GetSubsystem<UDailyRewardsSubsystem>();
	}
	return nullptr;
}

void ADailyRewardsGameMode::ShowDailyRewardsUI()
{
	
	UDailyRewardsSubsystem* RewardsSubsystem = GetDailyRewardsSubsystem();
	if (!RewardsSubsystem)
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("Failed to get DailyRewardsSubsystem"));
		return;
	}	
	// Show the Daily Rewards UI
	RewardsSubsystem->ShowDailyRewardsUI();
	
}
