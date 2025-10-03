#include "DailyRewardsPlayerController.h"
#include "UMG_UI/Subsystems/DailyRewardsSubsystem.h"
#include "UMG_UI/ViewModels/Main/DailyRewardsViewModel.h"
#include "UMG_UI/ViewModels/Card/DailyRewardCardViewModel.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Components/InputComponent.h"
#include "Engine/Engine.h"


ADailyRewardsPlayerController::ADailyRewardsPlayerController()
{
	// Enable input
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;
}

void ADailyRewardsPlayerController::BeginPlay()
{
	Super::BeginPlay();
}

void ADailyRewardsPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	
	// Bind input actions
	if (!InputComponent)
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("InputComponent is null!"));
		return;
	}
	
	// Bind utility keys for Daily Rewards interaction
	InputComponent->BindKey(EKeys::R, IE_Pressed, this, &ADailyRewardsPlayerController::OnToggleDailyRewardsPressed).bExecuteWhenPaused = true;
	InputComponent->BindKey(EKeys::T, IE_Pressed, this, &ADailyRewardsPlayerController::OnRerollPressed).bExecuteWhenPaused = true;
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ADailyRewardsPlayerController::OnEscapePressed).bExecuteWhenPaused = true;
	
	// Bind number keys for claiming specific day rewards (1-7)
	InputComponent->BindKey(EKeys::One, IE_Pressed, this, &ADailyRewardsPlayerController::OnClaimDayKeyPressed).bExecuteWhenPaused = true;
	InputComponent->BindKey(EKeys::Two, IE_Pressed, this, &ADailyRewardsPlayerController::OnClaimDayKeyPressed).bExecuteWhenPaused = true;
	InputComponent->BindKey(EKeys::Three, IE_Pressed, this, &ADailyRewardsPlayerController::OnClaimDayKeyPressed).bExecuteWhenPaused = true;
	InputComponent->BindKey(EKeys::Four, IE_Pressed, this, &ADailyRewardsPlayerController::OnClaimDayKeyPressed).bExecuteWhenPaused = true;
	InputComponent->BindKey(EKeys::Five, IE_Pressed, this, &ADailyRewardsPlayerController::OnClaimDayKeyPressed).bExecuteWhenPaused = true;
	InputComponent->BindKey(EKeys::Six, IE_Pressed, this, &ADailyRewardsPlayerController::OnClaimDayKeyPressed).bExecuteWhenPaused = true;
	InputComponent->BindKey(EKeys::Seven, IE_Pressed, this, &ADailyRewardsPlayerController::OnClaimDayKeyPressed).bExecuteWhenPaused = true;
	
}

void ADailyRewardsPlayerController::OnToggleDailyRewardsPressed()
{
	UDailyRewardsSubsystem* Subsystem = GetDailyRewardsSubsystem();
	if (Subsystem)
	{
		if (Subsystem->IsUIVisible())
		{
			Subsystem->HideDailyRewardsUI();
		}
		else
		{
			Subsystem->ShowDailyRewardsUI();
		}
	}
	else
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("Daily Rewards system not found - cannot toggle daily rewards UI"));
		ShowMessage(TEXT("Daily Rewards system not found!"), 3.0f);
	}
}

void ADailyRewardsPlayerController::OnRerollPressed()
{
	UDailyRewardsSubsystem* Subsystem = GetDailyRewardsSubsystem();
	if (Subsystem)
	{
		// Check if reroll is available first
		if (Subsystem->CanReroll())
		{
			// Use Subsystem to handle all business logic and model updates
			FClaimResult Result = Subsystem->ExecuteReroll();
			
			if (Result.bSuccess)
			{
				ShowMessage(TEXT("Reroll executed successfully!"), 3.0f);
				DAILY_REWARDS_LOG_INFO(TEXT("PlayerController: Successfully executed reroll"));
			}
			else
			{
				ShowMessage(FString::Printf(TEXT("Failed to execute reroll: %s"), *Result.ErrorMessage), 3.0f);
				DAILY_REWARDS_LOG_WARNING(TEXT("PlayerController: Failed to execute reroll: %s"), *Result.ErrorMessage);
			}
		}
		else
		{
			ShowMessage(TEXT("Cannot reroll - no rerolls remaining or system not ready"), 3.0f);
			DAILY_REWARDS_LOG_WARNING(TEXT("PlayerController: Cannot reroll - no rerolls remaining"));
		}
	}
	else
	{
		ShowMessage(TEXT("Daily Rewards system not found - cannot execute reroll"), 3.0f);
		DAILY_REWARDS_LOG_ERROR(TEXT("PlayerController: Daily Rewards system not found"));
	}
}

void ADailyRewardsPlayerController::OnEscapePressed()
{
	// Hide Daily Rewards UI if visible
	UDailyRewardsSubsystem* Subsystem = GetDailyRewardsSubsystem();
	if (Subsystem)
	{
		Subsystem->HideDailyRewardsUI();
	}
	else
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("Daily Rewards system not found - cannot hide daily rewards UI"));
	}
}

void ADailyRewardsPlayerController::OnClaimDay(int32 Day)
{
	// Validate day range
	if (Day < 1 || Day > 7)
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("Invalid day %d for claim. Must be between 1-7."), Day);
		ShowMessage(FString::Printf(TEXT("Invalid day %d"), Day));
		return;
	}

	ClaimDayReward(Day);
}

void ADailyRewardsPlayerController::OnClaimDayKeyPressed(FKey Key)
{
	FName KeyName = Key.GetFName();
	int32 Day = ConvertKeyNameToDay(KeyName);
	
	if (Day == 0)
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("Unexpected key pressed for claim day: %s"), *Key.ToString());
		return;
	}
	
	OnClaimDay(Day);
}

void ADailyRewardsPlayerController::ClaimDayReward(int32 Day)
{
	// Validate input
	if (Day < 1 || Day > 7)
	{
		ShowMessage(FString::Printf(TEXT("Invalid day: %d. Must be between 1-7"), Day), 3.0f);
		return;
	}
	
	UDailyRewardsSubsystem* Subsystem = GetDailyRewardsSubsystem();
	if (Subsystem)
	{
		// Check if reward can be claimed first
		if (Subsystem->CanClaimReward(Day))
		{
			// Use Subsystem to handle all business logic and model updates
			FClaimResult Result = Subsystem->ClaimReward(Day);
			
			if (Result.bSuccess)
			{
				ShowMessage(FString::Printf(TEXT("Day %d reward claimed successfully!"), Day), 3.0f);
				DAILY_REWARDS_LOG_INFO(TEXT("PlayerController: Successfully claimed Day %d reward"), Day);
			}
			else
			{
				ShowMessage(FString::Printf(TEXT("Failed to claim Day %d reward: %s"), Day, *Result.ErrorMessage), 3.0f);
				DAILY_REWARDS_LOG_WARNING(TEXT("PlayerController: Failed to claim Day %d reward: %s"), Day, *Result.ErrorMessage);
			}
		}
		else
		{
			ShowMessage(FString::Printf(TEXT("Cannot claim Day %d reward - not available or already claimed"), Day), 3.0f);
			DAILY_REWARDS_LOG_WARNING(TEXT("PlayerController: Cannot claim Day %d reward - not available"), Day);
		}
	}
	else
	{
		ShowMessage(TEXT("Daily Rewards system not found - cannot claim reward"), 3.0f);
		DAILY_REWARDS_LOG_ERROR(TEXT("PlayerController: Daily Rewards system not found"));
	}
}

void ADailyRewardsPlayerController::ShowDailyRewardsUI()
{
	UDailyRewardsSubsystem* Subsystem = GetDailyRewardsSubsystem();
	if (Subsystem)
	{
		Subsystem->ShowDailyRewardsUI();
	}
	else
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("Daily Rewards system not found - cannot show daily rewards UI"));
	}
}

void ADailyRewardsPlayerController::HideDailyRewardsUI()
{
	UDailyRewardsSubsystem* Subsystem = GetDailyRewardsSubsystem();
	if (Subsystem)
	{
		Subsystem->HideDailyRewardsUI();
	}
	else
	{
		ShowMessage(TEXT("Daily Rewards system not found - cannot hide UI"), 3.0f);
	}
}

void ADailyRewardsPlayerController::RefreshRewards()
{
	UDailyRewardsSubsystem* Subsystem = GetDailyRewardsSubsystem();
	if (Subsystem)
	{
		Subsystem->ReloadDataAsset();
		ShowMessage(TEXT("Daily rewards refreshed!"), 3.0f);
	}
	else
	{
		ShowMessage(TEXT("Daily Rewards system not found - cannot refresh rewards"), 3.0f);
	}
}

bool ADailyRewardsPlayerController::ExecuteReroll()
{
	UDailyRewardsSubsystem* Subsystem = GetDailyRewardsSubsystem();
	if (Subsystem)
	{
		// Check if reroll is available first
		if (Subsystem->CanReroll())
		{
			// Use Subsystem to handle all business logic and model updates
			FClaimResult Result = Subsystem->ExecuteReroll();
			
			if (Result.bSuccess)
			{
				DAILY_REWARDS_LOG_INFO(TEXT("PlayerController: Successfully executed reroll"));
				return true;
			}
			else
			{
				DAILY_REWARDS_LOG_WARNING(TEXT("PlayerController: Failed to execute reroll: %s"), *Result.ErrorMessage);
			}
		}
		else
		{
			DAILY_REWARDS_LOG_WARNING(TEXT("PlayerController: Cannot reroll - no rerolls remaining"));
		}
	}
	else
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("PlayerController: Daily Rewards system not found"));
	}
	
	return false;
}

FWalletData ADailyRewardsPlayerController::GetPlayerWalletData() const
{
	UDailyRewardsSubsystem* Subsystem = GetDailyRewardsSubsystem();
	if (Subsystem)
	{
		return Subsystem->GetPlayerWalletData();
	}
	
	return FWalletData();
}

TArray<FDailyReward> ADailyRewardsPlayerController::GetCurrentRewards() const
{
	UDailyRewardsSubsystem* Subsystem = GetDailyRewardsSubsystem();
	if (Subsystem)
	{
		return Subsystem->GetCurrentRewards();
	}
	
	return TArray<FDailyReward>();
}

int32 ADailyRewardsPlayerController::GetCurrentDay() const
{
	UDailyRewardsSubsystem* Subsystem = GetDailyRewardsSubsystem();
	if (Subsystem)
	{
		return Subsystem->GetCurrentDay();
	}
	
	return 1;
}

int32 ADailyRewardsPlayerController::GetRerollsUsed() const
{
	UDailyRewardsSubsystem* Subsystem = GetDailyRewardsSubsystem();
	if (Subsystem)
	{
		return Subsystem->GetRerollsUsed();
	}
	
	return 0;
}

bool ADailyRewardsPlayerController::CanReroll() const
{
	UDailyRewardsSubsystem* Subsystem = GetDailyRewardsSubsystem();
	if (Subsystem)
	{
		return Subsystem->CanReroll();
	}
	
	return false;
}

void ADailyRewardsPlayerController::ShowMessage(const FString& Message, float DisplayTime)
{
	// Show on-screen message
	if (GEngine)
	{
		static constexpr int32 DEBUG_MESSAGE_KEY = -1;
		GEngine->AddOnScreenDebugMessage(DEBUG_MESSAGE_KEY, DisplayTime, FColor::Yellow, Message);
	}
}


UDailyRewardsSubsystem* ADailyRewardsPlayerController::GetDailyRewardsSubsystem() const
{
	return GetWorld()->GetGameInstance()->GetSubsystem<UDailyRewardsSubsystem>();
}

int32 ADailyRewardsPlayerController::ConvertKeyNameToDay(FName KeyName) const
{
	// Convert key name to day number
	if (KeyName == EKeys::One)
	{
		return 1;
	}
	else if (KeyName == EKeys::Two)
	{
		return 2;
	}
	else if (KeyName == EKeys::Three)
	{
		return 3;
	}
	else if (KeyName == EKeys::Four)
	{
		return 4;
	}
	else if (KeyName == EKeys::Five)
	{
		return 5;
	}
	else if (KeyName == EKeys::Six)
	{
		return 6;
	}
	else if (KeyName == EKeys::Seven)
	{
		return 7;
	}
	return 0;
}
