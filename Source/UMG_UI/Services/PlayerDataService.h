// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Base/BaseService.h"
#include "UMG_UI/Core/Types/DailyRewardsTypes.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"
#include "Engine/GameInstance.h"
#include "GameFramework/SaveGame.h"
#include "PlayerDataService.generated.h"

/**
 * Save game class for daily rewards player data
 */
UCLASS()
class UMG_UI_API UDailyRewardsSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UDailyRewardsSaveGame();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save Data")
	FPlayerSaveData PlayerData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save Data")
	int32 SaveVersion = 1;
};

/**
 * Handles saving/loading player data
 * Base: UBaseService
 * Used by UDailyRewardsSubsystem
 */
UCLASS(BlueprintType, Blueprintable)
class UMG_UI_API UPlayerDataService : public UBaseService
{
	GENERATED_BODY()

public:
	UPlayerDataService();

	// Save/Load operations
	UFUNCTION(BlueprintCallable, Category = "Player Data Service")
	FPlayerSaveData LoadPlayerData();

	UFUNCTION(BlueprintCallable, Category = "Player Data Service")
	bool SavePlayerData(const FPlayerSaveData& Data);

	// Data validation
	UFUNCTION(BlueprintPure, Category = "Player Data Service")
	bool IsPlayerDataValid(const FPlayerSaveData& Data) const;

	// Save game management
	UFUNCTION(BlueprintCallable, Category = "Player Data Service")
	bool DoesSaveGameExist() const;

	// Get default player data
	UFUNCTION(BlueprintPure, Category = "Player Data Service")
	FPlayerSaveData GetDefaultPlayerData() const;

	// Clear all save files (useful for development)
	UFUNCTION(BlueprintCallable, Category = "Player Data Service")
	void ClearAllSaveFiles();

	// Console command to clear save files
	UFUNCTION(Exec, Category = "Player Data Service")
	void ClearSaveFiles();

	// Console command to force clear all save files (for development)
	UFUNCTION(Exec, Category = "Player Data Service")
	void ForceClearAllSaves();

	// Backup functionality
	UFUNCTION(BlueprintCallable, Category = "Player Data Service")
	bool CreateBackup(const FPlayerSaveData& Data);

	UFUNCTION(BlueprintCallable, Category = "Player Data Service")
	FPlayerSaveData LoadBackup();

	// Data corruption recovery
	UFUNCTION(BlueprintCallable, Category = "Player Data Service")
	bool AttemptDataRecovery();

	// Serialization validation
	UFUNCTION(BlueprintCallable, Category = "Player Data Service")
	bool ValidateSerializedData(const FPlayerSaveData& Data) const;

	// Configuration
	UFUNCTION(BlueprintCallable, Category = "Player Data Service")
	void SetRewardsDataAsset(class UDailyRewardsDataAsset* InRewardsDataAsset);

	// Set the rewards service for business logic
	UFUNCTION(BlueprintCallable, Category = "Player Data Service")
	void SetRewardsService(class UDailyRewardsService* InRewardsService);

private:
	// Internal loading with integrity checks and fallbacks
	FPlayerSaveData LoadPlayerDataWithIntegrityCheck();
	// Constants
	static constexpr int32 DEFAULT_CURRENT_DAY = 3;
	static constexpr int32 MIN_DAY = 1;
	static constexpr int32 MAX_DAYS = 7;
	static constexpr int32 DEFAULT_COINS = 1000;
	static constexpr int32 DEFAULT_GEMS = 0;
	static constexpr int32 DEFAULT_TOKENS = 1000;
	static constexpr int32 DEFAULT_EXPERIENCE = 0;
	static constexpr int32 DEFAULT_REROLLS_USED = 0;
	static constexpr int32 CURRENT_SAVE_VERSION = 1;

	// Save game slot name
	UPROPERTY(BlueprintReadOnly, Category = "Player Data Service", meta = (AllowPrivateAccess = "true"))
	FString SaveSlotName = TEXT("DailyRewardsSave");

	// Backup save slot name
	UPROPERTY(BlueprintReadOnly, Category = "Player Data Service", meta = (AllowPrivateAccess = "true"))
	FString BackupSlotName = TEXT("DailyRewardsBackup");

	// Reference to rewards data asset for default configurations
	UPROPERTY()
	TObjectPtr<class UDailyRewardsDataAsset> RewardsDataAsset;

	// Reference to rewards service for business logic
	UPROPERTY()
	TObjectPtr<class UDailyRewardsService> RewardsService;

	// User index for save game
	UPROPERTY(BlueprintReadOnly, Category = "Player Data Service", meta = (AllowPrivateAccess = "true"))
	int32 UserIndex = 0;

	// Current save version
	UPROPERTY(BlueprintReadOnly, Category = "Player Data Service", meta = (AllowPrivateAccess = "true"))
	int32 CurrentSaveVersion = CURRENT_SAVE_VERSION;

	// Helper methods
	UDailyRewardsSaveGame* CreateNewSaveGame() const;
	bool ValidateLoadedData(const UDailyRewardsSaveGame* SaveGame) const;
	void FixCorruptedData(FPlayerSaveData& Data) const;
	void ClearSaveFile();
};
