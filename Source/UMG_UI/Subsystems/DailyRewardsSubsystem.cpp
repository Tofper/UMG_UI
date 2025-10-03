// Fill out your copyright notice in the Description page of Project Settings.


#include "DailyRewardsSubsystem.h"
#include "UMG_UI/Models/Player/PlayerWalletModel.h"
#include "UMG_UI/Models/Rewards/DailyRewardsSystemModel.h"
#include "UMG_UI/Services/DailyRewardsService.h"
#include "UMG_UI/Services/PlayerDataService.h"
#include "UMG_UI/ViewModels/Main/DailyRewardsViewModel.h"
#include "UMG_UI/UMG/Views/WDailyRewardsMain.h"
#include "UMG_UI/Core/Data/DailyRewardsDataAsset.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "TimerManager.h"

// Constants are now defined in the header

UDailyRewardsSubsystem::UDailyRewardsSubsystem()
	: PlayerWalletModel(nullptr)
	, DailyRewardsSystemModel(nullptr)
	, RewardsService(nullptr)
	, PlayerDataService(nullptr)
	, MainViewModel(nullptr)
	, MainWidget(nullptr)
	, bIsInitialized(false)
	, bIsUIVisible(false)
{
	// Set default widget class if not configured
	if (!MainWidgetClass)
	{
		static ConstructorHelpers::FClassFinder<UWDailyRewardsMain> WidgetClassFinder(TEXT("/Game/UMG/Views/WDailyRewardsMain"));
		if (WidgetClassFinder.Succeeded())
		{
			MainWidgetClass = WidgetClassFinder.Class;
		}
		else
		{
		}
	}
	
	// Set default data asset if not configured
	if (!RewardsDataAsset)
	{
		static ConstructorHelpers::FObjectFinder<UDailyRewardsDataAsset> DataAssetFinder(TEXT("/Game/Data/DailyRewardsDataAsset"));
		if (DataAssetFinder.Succeeded())
		{
			RewardsDataAsset = DataAssetFinder.Object;
		}
	}
}

void UDailyRewardsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	
	
	// Initialize in correct order
	InitializeServices();
	InitializeModels();
	
	// Mark as initialized before checking if system is ready
	bIsInitialized = true;
	
	// Only load player data if all components are ready
	if (IsSystemReady())
	{
		LoadPlayerData();
		CheckDailyReset();
	}
	else
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("System not ready after initialization - skipping data load"));
	}
	
}

void UDailyRewardsSubsystem::Deinitialize()
{
	
	// Save data before shutdown
	SavePlayerData();
	
	// Clean up UI
	HideDailyRewardsUI();
	CleanupUI();
	
	// Clean up ViewModels
	CleanupViewModels();
	
	// Clean up models and services
	CleanupModels();
	CleanupServices();
	
	bIsInitialized = false;
	
	Super::Deinitialize();
	
}

void UDailyRewardsSubsystem::ShowDailyRewardsUI()
{
	
	if (!bIsInitialized)
	{
		return;
	}

	if (!IsSystemReady())
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("System not ready - cannot show UI. Check initialization."));
		return;
	}

	if (bIsUIVisible)
	{
		return;
	}
	
	// Create UI if needed
	if (!MainWidget)
	{
		CreateMainWidget();
	}

	// Create ViewModel if needed
	if (!MainViewModel)
	{
		CreateMainViewModel();
	}

	// Bind ViewModel to Widget
	if (MainWidget && MainViewModel)
	{
		MainWidget->SetViewModel(MainViewModel);
		
		// Bind ViewModel close event to use proper MVVM flow
		// Remove any existing binding first to prevent duplicates
		MainViewModel->OnCloseRequested.RemoveDynamic(this, &UDailyRewardsSubsystem::HideDailyRewardsUI);
		MainViewModel->OnCloseRequested.AddDynamic(this, &UDailyRewardsSubsystem::HideDailyRewardsUI);
		DAILY_REWARDS_LOG_INFO(TEXT("ViewModel close event bound successfully"));
		
		// Direct visibility toggle without animation
		MainWidget->SetVisibility(ESlateVisibility::Visible);
		bIsUIVisible = true;
		DAILY_REWARDS_LOG_INFO(TEXT("Daily Rewards UI shown (no animation)"));
	}
	else
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("MainWidget or MainViewModel is null"));
	}
}

void UDailyRewardsSubsystem::HideDailyRewardsUI()
{
	DAILY_REWARDS_LOG_INFO(TEXT("HideDailyRewardsUI called - bIsUIVisible=%s, MainWidget=%s"), 
		bIsUIVisible ? TEXT("true") : TEXT("false"),
		MainWidget ? TEXT("valid") : TEXT("null"));
		
	if (!bIsUIVisible || !MainWidget)
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("HideDailyRewardsUI: Cannot hide - UI not visible or widget null"));
		return;
	}

	// Direct visibility toggle without animation
	MainWidget->SetVisibility(ESlateVisibility::Hidden);
	bIsUIVisible = false;
	DAILY_REWARDS_LOG_INFO(TEXT("Daily Rewards UI hidden (no animation)"));
}

bool UDailyRewardsSubsystem::IsUIVisible() const
{
	// Check both our internal state and the actual widget visibility
	bool bResult = bIsUIVisible && MainWidget && MainWidget->GetVisibility() == ESlateVisibility::Visible;
	DAILY_REWARDS_LOG_VERBOSE(TEXT("IsUIVisible: bIsUIVisible=%s, MainWidget=%s, WidgetVisibility=%s, Result=%s"),
		bIsUIVisible ? TEXT("true") : TEXT("false"),
		MainWidget ? TEXT("valid") : TEXT("null"),
		MainWidget ? (MainWidget->GetVisibility() == ESlateVisibility::Visible ? TEXT("visible") : TEXT("hidden")) : TEXT("unknown"),
		bResult ? TEXT("true") : TEXT("false"));
	return bResult;
}




int32 UDailyRewardsSubsystem::GetCurrentDay() const
{
	if (DailyRewardsSystemModel)
	{
		return DailyRewardsSystemModel->GetCurrentDay();
	}
	return DEFAULT_CURRENT_DAY;
}

int32 UDailyRewardsSubsystem::GetRerollsUsed() const
{
	if (DailyRewardsSystemModel)
	{
		return DailyRewardsSystemModel->GetRerollsUsed();
	}
	return DEFAULT_REROLLS_USED;
}

int32 UDailyRewardsSubsystem::GetMaxRerolls() const
{
	if (RewardsService)
	{
		return RewardsService->GetMaxRerolls();
	}
	return DEFAULT_MAX_REROLLS;
}

bool UDailyRewardsSubsystem::CanReroll() const
{
	if (!IsSystemReady())
	{
		return false;
	}

	return RewardsService->CanReroll(DailyRewardsSystemModel);
}


FWalletData UDailyRewardsSubsystem::GetPlayerWalletData() const
{
	if (PlayerWalletModel)
	{
		return PlayerWalletModel->GetWalletData();
	}
	
	// Return default wallet data
	return FWalletData();
}

TArray<FDailyReward> UDailyRewardsSubsystem::GetCurrentRewards() const
{
	TArray<FDailyReward> Rewards;
	
	if (!DailyRewardsSystemModel)
	{
		return Rewards;
	}
	
	const TArray<UDailyRewardModel*>& RewardModels = DailyRewardsSystemModel->GetAllRewards();
	Rewards.Reserve(RewardModels.Num());
	
	for (const UDailyRewardModel* Model : RewardModels)
	{
		if (IsValid(Model))
		{
			Rewards.Add(Model->GetRewardData());
		}
	}
	
	return Rewards;
}

void UDailyRewardsSubsystem::InitializeServices()
{
	
	// Create DailyRewardsService first
	RewardsService = NewObject<UDailyRewardsService>(this);
	if (RewardsService)
	{
		RewardsService->Initialize();
		LoadAndInitializeDataAsset();
	}
	else
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("Failed to create DailyRewardsService"));
	}
	
	// Create PlayerDataService after RewardsService is ready
	PlayerDataService = NewObject<UPlayerDataService>(this);
	if (PlayerDataService)
	{
		// Set the rewards data asset reference for default configurations
		PlayerDataService->SetRewardsDataAsset(RewardsDataAsset);
		// Set the rewards service for business logic
		PlayerDataService->SetRewardsService(RewardsService);
		PlayerDataService->Initialize();
	}
	else
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("Failed to create PlayerDataService"));
	}
}

void UDailyRewardsSubsystem::InitializeModels()
{
	
	// Create PlayerWalletModel
	PlayerWalletModel = NewObject<UPlayerWalletModel>(this);
	if (PlayerWalletModel)
	{
		PlayerWalletModel->Initialize();
	}
	else
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("Failed to create PlayerWalletModel"));
	}
	
	// Create DailyRewardsSystemModel
	DailyRewardsSystemModel = NewObject<UDailyRewardsSystemModel>(this);
	if (DailyRewardsSystemModel)
	{
		DailyRewardsSystemModel->Initialize();
	}
	else
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("Failed to create DailyRewardsSystemModel"));
	}
}

void UDailyRewardsSubsystem::LoadPlayerData()
{
	if (!IsSystemReady())
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("Cannot load player data - missing components"));
		return;
	}

	
	// Load player data from service
	FPlayerSaveData SaveData = PlayerDataService->LoadPlayerData();
	
	// Check if we have valid reward data, if not use defaults
	if (SaveData.DailyRewards.Num() == 0)
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("No reward data found, using default data"));
		
		// Try to get default rewards from the service first
		if (RewardsService && RewardsService->IsDataAssetLoaded())
		{
			DAILY_REWARDS_LOG_VERBOSE(TEXT("Getting default rewards from service data asset"));
			SaveData.DailyRewards = RewardsService->GetDefaultRewards();
		}
		else
		{
			DAILY_REWARDS_LOG_WARNING(TEXT("Service not available or no data asset, using hardcoded defaults"));
			FPlayerSaveData DefaultData = PlayerDataService->GetDefaultPlayerData();
			SaveData.DailyRewards = DefaultData.DailyRewards;
		}
		
		DAILY_REWARDS_LOG_VERBOSE(TEXT("Applied default rewards - Count: %d"), SaveData.DailyRewards.Num());
	}
	
	// Log wallet data
	DAILY_REWARDS_LOG_VERBOSE(TEXT("Wallet data - Coins: %d, Gems: %d, Tokens: %d, XP: %d"), 
		SaveData.WalletData.Coins, SaveData.WalletData.Gems, SaveData.WalletData.Tokens, SaveData.WalletData.Experience);
	
	
	// Apply to models
	PlayerWalletModel->UpdateWalletData(SaveData.WalletData);
	DailyRewardsSystemModel->InitializeSystem(SaveData);
	
	DAILY_REWARDS_LOG_VERBOSE(TEXT("Player data loaded and applied to models successfully"));
}

void UDailyRewardsSubsystem::SavePlayerData()
{
	if (!IsSystemReady())
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("Cannot save player data - missing components"));
		return;
	}

	// Gather data from models
	FPlayerSaveData SaveData = DailyRewardsSystemModel->GetSaveData();
	SaveData.WalletData = PlayerWalletModel->GetWalletData();
	
	// Save through service
	PlayerDataService->SavePlayerData(SaveData);
	
}

void UDailyRewardsSubsystem::CheckDailyReset()
{
	if (!RewardsService || !DailyRewardsSystemModel)
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("Cannot check daily reset - missing components"));
		return;
	}

	
	// Check if we need to reset daily rewards
	RewardsService->CheckAndResetDailyRewards(DailyRewardsSystemModel);
	SavePlayerData();
}

void UDailyRewardsSubsystem::CreateMainViewModel()
{
	if (MainViewModel)
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("MainViewModel already exists"));
		return;
	}

	if (!IsSystemReady())
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("Cannot create ViewModel - missing models"));
		return;
	}


	MainViewModel = NewObject<UDailyRewardsViewModel>(this);
	if (MainViewModel)
	{
		// Initialize with models and services
		MainViewModel->SetSystemModel(DailyRewardsSystemModel);
		
		MainViewModel->SetWalletModel(PlayerWalletModel);
		
		MainViewModel->SetRewardsService(RewardsService);
		
		MainViewModel->SetPlayerDataService(PlayerDataService);
		
		// Manually call Initialize to ensure proper setup
		MainViewModel->Initialize();
		
	}
	else
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("Failed to create MainViewModel"));
	}
}

void UDailyRewardsSubsystem::CreateMainWidget()
{
	if (MainWidget)
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("MainWidget already exists"));
		return;
	}

	if (!MainWidgetClass)
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("MainWidgetClass not configured. Please set it in the Blueprint or Editor."));
		return;
	}

	// Get the world context
	UWorld* World = GetWorld();
	if (!World)
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("No valid world context"));
		return;
	}

	// Create the widget using the configured class
	MainWidget = CreateWidget<UWDailyRewardsMain>(World, MainWidgetClass);
	if (MainWidget)
	{
		// Add to viewport
		MainWidget->AddToViewport(UI_Z_ORDER);
		MainWidget->InitializeWidget();		
	}
	else
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("Failed to create MainWidget from class: %s"), 
			MainWidgetClass ? *MainWidgetClass->GetName() : TEXT("NULL"));
	}
}

void UDailyRewardsSubsystem::CleanupServices()
{
	if (PlayerDataService)
	{
		PlayerDataService->Shutdown();
		PlayerDataService = nullptr;
	}
	
	if (RewardsService)
	{
		RewardsService->Shutdown();
		RewardsService = nullptr;
	}
	
}

void UDailyRewardsSubsystem::CleanupModels()
{
	if (PlayerWalletModel)
	{
		PlayerWalletModel->Shutdown();
		PlayerWalletModel = nullptr;
	}
	
	if (DailyRewardsSystemModel)
	{
		DailyRewardsSystemModel->Shutdown();
		DailyRewardsSystemModel = nullptr;
	}
	
}

void UDailyRewardsSubsystem::CleanupViewModels()
{
	if (MainViewModel)
	{
		MainViewModel->Shutdown();
		MainViewModel = nullptr;
	}
	
}

void UDailyRewardsSubsystem::CleanupUI()
{
	if (MainWidget)
	{
		MainWidget->ShutdownWidget();
		MainWidget->RemoveFromParent();
		MainWidget = nullptr;
	}
	
	// Unbind ViewModel delegate before cleanup
	if (MainViewModel)
	{
		MainViewModel->OnCloseRequested.RemoveDynamic(this, &UDailyRewardsSubsystem::HideDailyRewardsUI);
	}
	
	bIsUIVisible = false;
	
}

void UDailyRewardsSubsystem::LoadAndInitializeDataAsset()
{
	
	if (!RewardsService)
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("Cannot load data asset - RewardsService is NULL"));
		return;
	}
	
	// Use the configured data asset reference
	if (RewardsDataAsset)
	{
		RewardsService->InitializeWithDataAsset(RewardsDataAsset);
	}
	else
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("No data asset configured. Please set RewardsDataAsset in the Blueprint or Editor."));
		DAILY_REWARDS_LOG_WARNING(TEXT("Service will use hardcoded defaults."));
	}
}

void UDailyRewardsSubsystem::ReloadDataAsset()
{
	LoadAndInitializeDataAsset();
}

bool UDailyRewardsSubsystem::IsDataAssetLoaded() const
{
	if (RewardsService)
	{
		return RewardsService->IsDataAssetLoaded();
	}
	return false;
}

// Service-Level Operations
FClaimResult UDailyRewardsSubsystem::ClaimReward(int32 Day)
{
	FClaimResult Result;
	
	// Validate inputs
	if (!IsSystemReady())
	{
		Result.bSuccess = false;
		Result.ErrorMessage = TEXT("System not ready");
		DAILY_REWARDS_LOG_ERROR(TEXT("ClaimReward failed: System not ready"));
		return Result;
	}
	
	if (!IsValidDay(Day))
	{
		Result.bSuccess = false;
		Result.ErrorMessage = FString::Printf(TEXT("Invalid day: %d"), Day);
		DAILY_REWARDS_LOG_ERROR(TEXT("ClaimReward failed: Invalid day %d"), Day);
		return Result;
	}
	
	// Get the reward data for this day
	UDailyRewardModel* RewardModel = DailyRewardsSystemModel->GetRewardForDay(Day);
	if (!RewardModel)
	{
		Result.bSuccess = false;
		Result.ErrorMessage = FString::Printf(TEXT("No reward found for day %d"), Day);
		DAILY_REWARDS_LOG_ERROR(TEXT("ClaimReward failed: No reward model for day %d"), Day);
		return Result;
	}
	
	FDailyReward RewardData = RewardModel->GetRewardData();
	
	// Use service to handle all business logic and model updates
	Result = RewardsService->ClaimRewardWithWallet(Day, RewardData, DailyRewardsSystemModel, PlayerWalletModel);
	
	if (Result.bSuccess)
	{
		// Save progress after successful claim
		SavePlayerData();		
		DAILY_REWARDS_LOG_INFO(TEXT("ClaimReward completed successfully for day %d"), Day);
	}
	else
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("ClaimReward failed for day %d: %s"), Day, *Result.ErrorMessage);
	}
	
	return Result;
}

FClaimResult UDailyRewardsSubsystem::ExecuteReroll()
{
	FClaimResult Result;
	
	// Validate system state
	if (!IsSystemReady())
	{
		Result.bSuccess = false;
		Result.ErrorMessage = TEXT("System not ready");
		DAILY_REWARDS_LOG_ERROR(TEXT("ExecuteReroll failed: System not ready"));
		return Result;
	}
	
	// Use service to handle all business logic and model updates
	Result = RewardsService->ExecuteReroll(DailyRewardsSystemModel, PlayerWalletModel);
	
	if (Result.bSuccess)
	{
		// Save progress after successful reroll
		SavePlayerData();
		DAILY_REWARDS_LOG_INFO(TEXT("ExecuteReroll completed successfully"));
	}
	else
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("ExecuteReroll failed: %s"), *Result.ErrorMessage);
	}
	
	return Result;
}

bool UDailyRewardsSubsystem::CanClaimReward(int32 Day) const
{
	// Validate inputs
	if (!IsSystemReady())
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("CanClaimReward: System not ready"));
		return false;
	}
	
	if (!IsValidDay(Day))
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("CanClaimReward: Invalid day %d"), Day);
		return false;
	}
	
	// Use service to check if reward can be claimed
	return RewardsService->CanClaimReward(Day, DailyRewardsSystemModel);
}

// Helper method implementations
bool UDailyRewardsSubsystem::IsValidDay(int32 Day) const
{
	return Day >= MIN_DAY && Day <= MAX_DAYS;
}

bool UDailyRewardsSubsystem::IsSystemReady() const
{
	return bIsInitialized && RewardsService && PlayerDataService && DailyRewardsSystemModel && PlayerWalletModel;
}

void UDailyRewardsSubsystem::BeginDestroy()
{
	// Cleanup resources before garbage collection
	CleanupUI();
	CleanupViewModels();
	CleanupModels();
	CleanupServices();
	Super::BeginDestroy();
}
