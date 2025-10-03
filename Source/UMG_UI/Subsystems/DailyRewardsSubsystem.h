// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UMG_UI/Core/Types/DailyRewardsTypes.h"
#include "UObject/ConstructorHelpers.h"
#include "DailyRewardsSubsystem.generated.h"

// Forward declarations
class UPlayerWalletModel;
class UDailyRewardsSystemModel;
class UDailyRewardsService;
class UPlayerDataService;
class UDailyRewardsViewModel;
class UWDailyRewardsMain;
class UDailyRewardsDataAsset;

/**
 * Game-wide subsystem for managing the Daily Rewards system
 * Handles initialization, coordination, and public interface for the entire system
 */
UCLASS(BlueprintType, Blueprintable)
class UMG_UI_API UDailyRewardsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UDailyRewardsSubsystem();

	// USubsystem interface
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void BeginDestroy() override;

	// UI Management
	UFUNCTION(BlueprintCallable, Category = "Daily Rewards")
	void ShowDailyRewardsUI();

	UFUNCTION(BlueprintCallable, Category = "Daily Rewards")
	void HideDailyRewardsUI();

	UFUNCTION(BlueprintPure, Category = "Daily Rewards")
	bool IsUIVisible() const;

	// System State (Read-only access for external systems)
	UFUNCTION(BlueprintPure, Category = "Daily Rewards")
	int32 GetCurrentDay() const;

	UFUNCTION(BlueprintPure, Category = "Daily Rewards")
	int32 GetRerollsUsed() const;

	UFUNCTION(BlueprintPure, Category = "Daily Rewards")
	int32 GetMaxRerolls() const;

	UFUNCTION(BlueprintPure, Category = "Daily Rewards")
	bool CanReroll() const;

	// Data Access (Read-only for external systems)
	UFUNCTION(BlueprintPure, Category = "Daily Rewards")
	FWalletData GetPlayerWalletData() const;

	UFUNCTION(BlueprintPure, Category = "Daily Rewards")
	TArray<FDailyReward> GetCurrentRewards() const;

	// Service-Level Operations (for external systems like PlayerController)
	/**
	 * Claim a reward using the service layer - proper MVVM architecture
	 * @param Day The day number to claim (1-7)
	 * @return Result of the claim operation
	 */
	UFUNCTION(BlueprintCallable, Category = "Daily Rewards Service")
	FClaimResult ClaimReward(int32 Day);

	/**
	 * Execute a reroll using the service layer - proper MVVM architecture
	 * @return Result of the reroll operation
	 */
	UFUNCTION(BlueprintCallable, Category = "Daily Rewards Service")
	FClaimResult ExecuteReroll();

	/**
	 * Check if a specific day reward can be claimed
	 * @param Day The day number to check (1-7)
	 * @return True if the reward can be claimed
	 */
	UFUNCTION(BlueprintPure, Category = "Daily Rewards Service")
	bool CanClaimReward(int32 Day) const;

	// Debug and Data Asset Management
	UFUNCTION(BlueprintCallable, Category = "Daily Rewards Debug")
	void ReloadDataAsset();

	UFUNCTION(BlueprintPure, Category = "Daily Rewards Debug")
	bool IsDataAssetLoaded() const;

	// Model Access (for advanced usage)
	UFUNCTION(BlueprintPure, Category = "Daily Rewards")
	UPlayerWalletModel* GetPlayerWalletModel() const { return PlayerWalletModel; }

	UFUNCTION(BlueprintPure, Category = "Daily Rewards")
	UDailyRewardsSystemModel* GetDailyRewardsSystemModel() const { return DailyRewardsSystemModel; }

protected:
	// Initialization methods
	void InitializeServices();
	void InitializeModels();
	void LoadPlayerData();
	void SavePlayerData();
	void CheckDailyReset();
	void LoadAndInitializeDataAsset();

	// UI Creation
	void CreateMainViewModel();
	void CreateMainWidget();

	// Cleanup methods
	void CleanupServices();
	void CleanupModels();
	void CleanupViewModels();
	void CleanupUI();

private:
	// Constants
	static constexpr int32 DEFAULT_CURRENT_DAY = 1;
	static constexpr int32 DEFAULT_REROLLS_USED = 0;
	static constexpr int32 DEFAULT_MAX_REROLLS = 3;
	static constexpr int32 UI_Z_ORDER = 100;
	static constexpr int32 MIN_DAY = 1;
	static constexpr int32 MAX_DAYS = 7;

	// Core Models
	UPROPERTY()
	TObjectPtr<UPlayerWalletModel> PlayerWalletModel;

	UPROPERTY()
	TObjectPtr<UDailyRewardsSystemModel> DailyRewardsSystemModel;

	// Services
	UPROPERTY()
	TObjectPtr<UDailyRewardsService> RewardsService;

	UPROPERTY()
	TObjectPtr<UPlayerDataService> PlayerDataService;

	// UI Components
	UPROPERTY()
	TObjectPtr<UDailyRewardsViewModel> MainViewModel;

	UPROPERTY()
	TObjectPtr<UWDailyRewardsMain> MainWidget;

	// Configuration
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UWDailyRewardsMain> MainWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Data")
	TObjectPtr<UDailyRewardsDataAsset> RewardsDataAsset;

	// State tracking
	bool bIsInitialized;
	bool bIsUIVisible;

	// Helper methods
	bool IsValidDay(int32 Day) const;
	bool IsSystemReady() const;
};
