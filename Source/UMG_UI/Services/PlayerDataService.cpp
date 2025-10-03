// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerDataService.h"
#include "Kismet/GameplayStatics.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"
#include "UMG_UI/Core/Data/DailyRewardsDataAsset.h"
#include "DailyRewardsService.h"

UDailyRewardsSaveGame::UDailyRewardsSaveGame()
{
    SaveVersion = 1;
    PlayerData = FPlayerSaveData(); // Initialize with default data
}

UPlayerDataService::UPlayerDataService()
{
    SaveSlotName = TEXT("DailyRewardsSave");
    BackupSlotName = TEXT("DailyRewardsBackup");
    UserIndex = 0;
    CurrentSaveVersion = CURRENT_SAVE_VERSION;
}

FPlayerSaveData UPlayerDataService::LoadPlayerData()
{
    DAILY_REWARDS_LOG_SERVICE(TEXT("LoadPlayerData called"));
    
    // Use the integrity check version for robust loading with fallbacks
    return LoadPlayerDataWithIntegrityCheck();
}

bool UPlayerDataService::SavePlayerData(const FPlayerSaveData& Data)
{
    DAILY_REWARDS_LOG_SERVICE(TEXT("SavePlayerData called"));
    DAILY_REWARDS_LOG_SERVICE(TEXT("Data to save - CurrentDay: %d, RerollsUsed: %d, RewardsCount: %d"), 
        Data.CurrentDay, Data.RerollsUsed, Data.DailyRewards.Num());
    DAILY_REWARDS_LOG_SERVICE(TEXT("Wallet to save - Coins: %d, Gems: %d, Tokens: %d, XP: %d"), 
        Data.WalletData.Coins, Data.WalletData.Gems, Data.WalletData.Tokens, Data.WalletData.Experience);
    
    // Log each reward being saved
    for (int32 i = 0; i < Data.DailyRewards.Num(); ++i)
    {
        const FDailyReward& Reward = Data.DailyRewards[i];
        DAILY_REWARDS_LOG_SERVICE(TEXT("Saving reward %d - Day: %d, Type: %s, Amount: %d, State: %s"), 
            i, Reward.Day, *UEnum::GetValueAsString(Reward.Type), Reward.Amount, *UEnum::GetValueAsString(Reward.State));
    }
    
    if (!IsInitialized())
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("Service not initialized"));
        return false;
    }

    if (!IsPlayerDataValid(Data))
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("Invalid player data provided for saving"));
        return false;
    }

    DAILY_REWARDS_LOG_SERVICE(TEXT("Data validation passed, proceeding with save"));

    // Create backup before saving
    CreateBackup(Data);

    UDailyRewardsSaveGame* SaveGame = CreateNewSaveGame();
    if (!SaveGame)
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("Failed to create save game object"));
        return false;
    }

    SaveGame->PlayerData = Data;
    SaveGame->SaveVersion = CurrentSaveVersion;

    DAILY_REWARDS_LOG_SERVICE(TEXT("Attempting to save to slot: %s"), *SaveSlotName);
    bool bSaveSuccess = UGameplayStatics::SaveGameToSlot(SaveGame, SaveSlotName, UserIndex);
    
    if (bSaveSuccess)
    {
        DAILY_REWARDS_LOG_SERVICE(TEXT("Successfully saved player data"));
    }
    else
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("Failed to save player data"));
    }

    return bSaveSuccess;
}

bool UPlayerDataService::IsPlayerDataValid(const FPlayerSaveData& Data) const
{
    DAILY_REWARDS_LOG_SERVICE(TEXT("IsPlayerDataValid called"));
    DAILY_REWARDS_LOG_SERVICE(TEXT("Validating data - CurrentDay: %d, RerollsUsed: %d, RewardsCount: %d"), 
        Data.CurrentDay, Data.RerollsUsed, Data.DailyRewards.Num());
    DAILY_REWARDS_LOG_SERVICE(TEXT("Wallet - Coins: %d, Gems: %d, Tokens: %d, XP: %d"), 
        Data.WalletData.Coins, Data.WalletData.Gems, Data.WalletData.Tokens, Data.WalletData.Experience);
    
    // Basic validation checks
    if (Data.CurrentDay < 1 || Data.CurrentDay > 7)
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("Validation FAILED - Invalid CurrentDay: %d (must be 1-7)"), Data.CurrentDay);
        return false;
    }
    DAILY_REWARDS_LOG_SERVICE(TEXT("CurrentDay validation passed"));

    if (Data.RerollsUsed < 0)
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("Validation FAILED - Negative RerollsUsed: %d"), Data.RerollsUsed);
        return false;
    }
    DAILY_REWARDS_LOG_SERVICE(TEXT("RerollsUsed validation passed"));

    if (Data.WalletData.Coins < 0 || Data.WalletData.Gems < 0 || 
        Data.WalletData.Tokens < 0 || Data.WalletData.Experience < 0)
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("Validation FAILED - Negative wallet values"));
        DAILY_REWARDS_LOG_ERROR(TEXT("Coins: %d, Gems: %d, Tokens: %d, XP: %d"), 
            Data.WalletData.Coins, Data.WalletData.Gems, Data.WalletData.Tokens, Data.WalletData.Experience);
        return false;
    }
    DAILY_REWARDS_LOG_SERVICE(TEXT("Wallet validation passed"));

    // Validate daily rewards
    if (Data.DailyRewards.Num() == 0 || Data.DailyRewards.Num() > 7) // Must have rewards, max 7 days
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("Validation FAILED - Invalid rewards count: %d (must be 1-7)"), Data.DailyRewards.Num());
        return false;
    }
    DAILY_REWARDS_LOG_SERVICE(TEXT("Rewards count validation passed"));

    // Log each reward being validated
    for (int32 i = 0; i < Data.DailyRewards.Num(); ++i)
    {
        const FDailyReward& Reward = Data.DailyRewards[i];
        DAILY_REWARDS_LOG_SERVICE(TEXT("Validating reward %d - Day: %d, Type: %s, Amount: %d, State: %s"), 
            i, Reward.Day, *UEnum::GetValueAsString(Reward.Type), Reward.Amount, *UEnum::GetValueAsString(Reward.State));
        
        if (Reward.Day < 1 || Reward.Day > 7)
        {
            DAILY_REWARDS_LOG_ERROR(TEXT("Validation FAILED - Invalid reward day: %d (must be 1-7)"), Reward.Day);
            return false;
        }
        
        if (Reward.Amount <= 0)
        {
            DAILY_REWARDS_LOG_ERROR(TEXT("Validation FAILED - Invalid reward amount: %d (must be > 0)"), Reward.Amount);
            return false;
        }
        
        if (Reward.Type == ERewardType::None)
        {
            DAILY_REWARDS_LOG_ERROR(TEXT("Validation FAILED - Invalid reward type: None"));
            return false;
        }
    }
    DAILY_REWARDS_LOG_SERVICE(TEXT("All rewards validation passed"));

    DAILY_REWARDS_LOG_SERVICE(TEXT("All validation checks PASSED - data is valid"));
    return true;
}

bool UPlayerDataService::DoesSaveGameExist() const
{
    bool bExists = UGameplayStatics::DoesSaveGameExist(SaveSlotName, UserIndex);
    DAILY_REWARDS_LOG_SERVICE(TEXT("DoesSaveGameExist check for slot '%s' - Result: %s"), 
        *SaveSlotName, bExists ? TEXT("EXISTS") : TEXT("NOT FOUND"));
    return bExists;
}

FPlayerSaveData UPlayerDataService::GetDefaultPlayerData() const
{
    DAILY_REWARDS_LOG_SERVICE(TEXT("GetDefaultPlayerData called"));
    
    FPlayerSaveData DefaultData;
    
    // Set up default wallet data using constants
    DefaultData.WalletData.Coins = DEFAULT_COINS;
    DefaultData.WalletData.Gems = DEFAULT_GEMS;
    DefaultData.WalletData.Tokens = DEFAULT_TOKENS;
    DefaultData.WalletData.Experience = DEFAULT_EXPERIENCE;
    
    // Set up default system state using constants
    DefaultData.CurrentDay = DEFAULT_CURRENT_DAY;
    DefaultData.RerollsUsed = DEFAULT_REROLLS_USED;
    DefaultData.SetLastClaimTime(FDateTime::Now());
    
    // Set up default daily rewards using service business logic
    DefaultData.DailyRewards.Empty();
    
    // Use the rewards service to generate default rewards with proper states
    if (RewardsService && RewardsService->IsInitialized())
    {
        DefaultData.DailyRewards = RewardsService->GenerateDefaultRewardsWithStates(DefaultData.CurrentDay);
        DAILY_REWARDS_LOG_SERVICE(TEXT("Generated default rewards using service business logic"));
    }
    else if (RewardsDataAsset)
    {
        // Fallback: Use data asset directly if service is not available
        DAILY_REWARDS_LOG_WARNING(TEXT("RewardsService not available, using data asset fallback"));
        const TArray<FRewardConfiguration>& Configurations = RewardsDataAsset->DefaultRewardConfigurations;
        
        for (const FRewardConfiguration& Config : Configurations)
        {
            // Apply business logic: Days 1-3 are available, 4-7 are locked
            ERewardCardState State = (Config.Day <= 3) ? ERewardCardState::Available : ERewardCardState::Locked;
            DefaultData.DailyRewards.Add(Config.ToDailyReward(State));
        }
    }
    else
    {
        // Final fallback: Create hardcoded default rewards
        DAILY_REWARDS_LOG_WARNING(TEXT("No service or data asset available, using hardcoded fallback rewards"));
        
        // Day 1-3: Available for claim
        DefaultData.DailyRewards.Add(FDailyReward(1, ERewardType::Coins, 100, ERewardCardState::Available));
        DefaultData.DailyRewards.Add(FDailyReward(2, ERewardType::Tokens, 50, ERewardCardState::Available));
        DefaultData.DailyRewards.Add(FDailyReward(3, ERewardType::Gems, 25, ERewardCardState::Available));
        
        // Day 4-7: Locked
        DefaultData.DailyRewards.Add(FDailyReward(4, ERewardType::Experience, 200, ERewardCardState::Locked));
        DefaultData.DailyRewards.Add(FDailyReward(5, ERewardType::Coins, 150, ERewardCardState::Locked));
        DefaultData.DailyRewards.Add(FDailyReward(6, ERewardType::Tokens, 75, ERewardCardState::Locked));
        DefaultData.DailyRewards.Add(FDailyReward(7, ERewardType::Gems, 100, ERewardCardState::Locked));
    }
    
    DAILY_REWARDS_LOG_SERVICE(TEXT("Created default data with %d rewards"), DefaultData.DailyRewards.Num());
    DAILY_REWARDS_LOG_SERVICE(TEXT("Default wallet - Coins: %d, Gems: %d, Tokens: %d, XP: %d"), 
        DefaultData.WalletData.Coins, DefaultData.WalletData.Gems, DefaultData.WalletData.Tokens, DefaultData.WalletData.Experience);
    DAILY_REWARDS_LOG_SERVICE(TEXT("Default system - CurrentDay: %d, RerollsUsed: %d"), 
        DefaultData.CurrentDay, DefaultData.RerollsUsed);
    
    // Log each default reward
    for (const FDailyReward& Reward : DefaultData.DailyRewards)
    {
        DAILY_REWARDS_LOG_SERVICE(TEXT("Default Reward Day %d - Type: %s, Amount: %d, State: %s"), 
            Reward.Day, 
            *UEnum::GetValueAsString(Reward.Type),
            Reward.Amount,
            *UEnum::GetValueAsString(Reward.State));
    }
    
    return DefaultData;
}

void UPlayerDataService::SetRewardsDataAsset(UDailyRewardsDataAsset* InRewardsDataAsset)
{
    RewardsDataAsset = InRewardsDataAsset;
    DAILY_REWARDS_LOG_SERVICE(TEXT("RewardsDataAsset set to %s"), 
        RewardsDataAsset ? TEXT("Valid") : TEXT("NULL"));
}

void UPlayerDataService::SetRewardsService(UDailyRewardsService* InRewardsService)
{
    RewardsService = InRewardsService;
    DAILY_REWARDS_LOG_SERVICE(TEXT("RewardsService set to %s"), 
        RewardsService ? TEXT("Valid") : TEXT("NULL"));
}

bool UPlayerDataService::CreateBackup(const FPlayerSaveData& Data)
{
    UDailyRewardsSaveGame* BackupSave = CreateNewSaveGame();
    if (!BackupSave)
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("Failed to create backup save game object"));
        return false;
    }

    BackupSave->PlayerData = Data;
    BackupSave->SaveVersion = CurrentSaveVersion;

    bool bBackupSuccess = UGameplayStatics::SaveGameToSlot(BackupSave, BackupSlotName, UserIndex);
    
    if (bBackupSuccess)
    {
        DAILY_REWARDS_LOG_SERVICE(TEXT("Successfully created backup"));
    }
    else
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("Failed to create backup"));
    }

    return bBackupSuccess;
}

FPlayerSaveData UPlayerDataService::LoadBackup()
{
    if (!UGameplayStatics::DoesSaveGameExist(BackupSlotName, UserIndex))
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("No backup save game found"));
        return GetDefaultPlayerData();
    }

    UDailyRewardsSaveGame* BackupSave = Cast<UDailyRewardsSaveGame>(
        UGameplayStatics::LoadGameFromSlot(BackupSlotName, UserIndex));

    if (!BackupSave)
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("Failed to load backup save game"));
        return GetDefaultPlayerData();
    }

    DAILY_REWARDS_LOG_SERVICE(TEXT("Successfully loaded backup data"));
    return BackupSave->PlayerData;
}

UDailyRewardsSaveGame* UPlayerDataService::CreateNewSaveGame() const
{
    return Cast<UDailyRewardsSaveGame>(
        UGameplayStatics::CreateSaveGameObject(UDailyRewardsSaveGame::StaticClass()));
}

bool UPlayerDataService::ValidateLoadedData(const UDailyRewardsSaveGame* SaveGame) const
{
    if (!SaveGame)
    {
        return false;
    }

    return IsPlayerDataValid(SaveGame->PlayerData);
}

void UPlayerDataService::FixCorruptedData(FPlayerSaveData& Data) const
{
    // Fix invalid day using constants
    if (Data.CurrentDay < MIN_DAY || Data.CurrentDay > MAX_DAYS)
    {
        Data.CurrentDay = DEFAULT_CURRENT_DAY;
        DAILY_REWARDS_LOG_WARNING(TEXT("Fixed invalid current day"));
    }

    // Fix negative rerolls
    if (Data.RerollsUsed < 0)
    {
        Data.RerollsUsed = DEFAULT_REROLLS_USED;
        DAILY_REWARDS_LOG_WARNING(TEXT("Fixed negative rerolls"));
    }

    // Fix negative wallet values using constants
    if (Data.WalletData.Coins < 0) Data.WalletData.Coins = DEFAULT_COINS;
    if (Data.WalletData.Gems < 0) Data.WalletData.Gems = DEFAULT_GEMS;
    if (Data.WalletData.Tokens < 0) Data.WalletData.Tokens = DEFAULT_TOKENS;
    if (Data.WalletData.Experience < 0) Data.WalletData.Experience = DEFAULT_EXPERIENCE;

    // Fix invalid rewards
    for (FDailyReward& Reward : Data.DailyRewards)
    {
        if (Reward.Day < MIN_DAY || Reward.Day > MAX_DAYS)
        {
            Reward.Day = FMath::Clamp(Reward.Day, MIN_DAY, MAX_DAYS);
        }
        
        if (Reward.Amount <= 0)
        {
            Reward.Amount = 1; // Minimum valid amount
        }
        
        if (Reward.Type == ERewardType::None)
        {
            Reward.Type = ERewardType::Coins;
        }
    }

    DAILY_REWARDS_LOG_SERVICE(TEXT("Completed fixing corrupted data"));
}

void UPlayerDataService::ClearSaveFile()
{
    DAILY_REWARDS_LOG_SERVICE(TEXT("ClearSaveFile called"));
    
    if (UGameplayStatics::DoesSaveGameExist(SaveSlotName, UserIndex))
    {
        DAILY_REWARDS_LOG_SERVICE(TEXT("Deleting existing save file: %s"), *SaveSlotName);
        UGameplayStatics::DeleteGameInSlot(SaveSlotName, UserIndex);
        DAILY_REWARDS_LOG_SERVICE(TEXT("Save file deleted successfully"));
    }
    else
    {
        DAILY_REWARDS_LOG_SERVICE(TEXT("No save file to delete"));
    }
}

void UPlayerDataService::ClearAllSaveFiles()
{
    DAILY_REWARDS_LOG_SERVICE(TEXT("ClearAllSaveFiles called"));
    
    // Clear main save file
    if (UGameplayStatics::DoesSaveGameExist(SaveSlotName, UserIndex))
    {
        DAILY_REWARDS_LOG_SERVICE(TEXT("Deleting main save file: %s"), *SaveSlotName);
        UGameplayStatics::DeleteGameInSlot(SaveSlotName, UserIndex);
    }
    
    // Clear backup save file
    if (UGameplayStatics::DoesSaveGameExist(BackupSlotName, UserIndex))
    {
        DAILY_REWARDS_LOG_SERVICE(TEXT("Deleting backup save file: %s"), *BackupSlotName);
        UGameplayStatics::DeleteGameInSlot(BackupSlotName, UserIndex);
    }
    
    DAILY_REWARDS_LOG_SERVICE(TEXT("All save files cleared"));
}

void UPlayerDataService::ClearSaveFiles()
{
    DAILY_REWARDS_LOG_WARNING(TEXT("ClearSaveFiles console command executed"));
    ClearAllSaveFiles();
}

void UPlayerDataService::ForceClearAllSaves()
{
    DAILY_REWARDS_LOG_WARNING(TEXT("ForceClearAllSaves console command executed"));
    DAILY_REWARDS_LOG_WARNING(TEXT("This will clear ALL save files including backups"));
    ClearAllSaveFiles();
}

FPlayerSaveData UPlayerDataService::LoadPlayerDataWithIntegrityCheck()
{
    DAILY_REWARDS_LOG_SERVICE(TEXT("LoadPlayerDataWithIntegrityCheck called"));

    if (!IsInitialized())
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("Service not initialized"));
        return GetDefaultPlayerData();
    }

    if (!DoesSaveGameExist())
    {
        DAILY_REWARDS_LOG_SERVICE(TEXT("No save game found, returning default data"));
        return GetDefaultPlayerData();
    }

    // Load with multiple fallback strategies
    FPlayerSaveData LoadedData;
    bool bLoadSuccess = false;

    // Strategy 1: Load main save file
    USaveGame* LoadedSaveGame = UGameplayStatics::LoadGameFromSlot(SaveSlotName, UserIndex);
    if (LoadedSaveGame)
    {
        UDailyRewardsSaveGame* SaveGame = Cast<UDailyRewardsSaveGame>(LoadedSaveGame);
        if (SaveGame && ValidateSerializedData(SaveGame->PlayerData))
        {
            LoadedData = SaveGame->PlayerData;
            bLoadSuccess = true;
            DAILY_REWARDS_LOG_SERVICE(TEXT("Successfully loaded main save file"));
        }
        else
        {
            DAILY_REWARDS_LOG_WARNING(TEXT("Main save file failed validation"));
        }
    }

    // Strategy 2: If main save failed, try backup
    if (!bLoadSuccess && UGameplayStatics::DoesSaveGameExist(BackupSlotName, UserIndex))
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("Attempting to load from backup"));
        FPlayerSaveData BackupData = LoadBackup();
        if (ValidateSerializedData(BackupData))
        {
            LoadedData = BackupData;
            bLoadSuccess = true;
            DAILY_REWARDS_LOG_SERVICE(TEXT("Successfully loaded backup data"));
            
            // Try to restore the backup as the main save
            if (SavePlayerData(BackupData))
            {
                DAILY_REWARDS_LOG_SERVICE(TEXT("Successfully restored backup as main save"));
            }
        }
        else
        {
            DAILY_REWARDS_LOG_WARNING(TEXT("Backup data also failed validation"));
        }
    }

    // Strategy 3: If all else fails, attempt data recovery
    if (!bLoadSuccess)
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("All load strategies failed, attempting data recovery"));
        if (AttemptDataRecovery())
        {
            // Try loading again after recovery
            USaveGame* RecoveredSave = UGameplayStatics::LoadGameFromSlot(SaveSlotName, UserIndex);
            if (RecoveredSave)
            {
                UDailyRewardsSaveGame* RecoveredSaveGame = Cast<UDailyRewardsSaveGame>(RecoveredSave);
                if (RecoveredSaveGame && ValidateSerializedData(RecoveredSaveGame->PlayerData))
                {
                    LoadedData = RecoveredSaveGame->PlayerData;
                    bLoadSuccess = true;
                    DAILY_REWARDS_LOG_SERVICE(TEXT("Successfully loaded recovered data"));
                }
            }
        }
    }

    // Final fallback: return default data
    if (!bLoadSuccess)
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("All recovery attempts failed, returning default data"));
        LoadedData = GetDefaultPlayerData();
    }

    return LoadedData;
}

bool UPlayerDataService::AttemptDataRecovery()
{
    DAILY_REWARDS_LOG_SERVICE(TEXT("AttemptDataRecovery called"));

    // Try to load the corrupted save file
    USaveGame* CorruptedSave = UGameplayStatics::LoadGameFromSlot(SaveSlotName, UserIndex);
    if (!CorruptedSave)
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("No corrupted save file found to recover"));
        return false;
    }

    UDailyRewardsSaveGame* CorruptedSaveGame = Cast<UDailyRewardsSaveGame>(CorruptedSave);
    if (!CorruptedSaveGame)
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("Corrupted save file is not of expected type"));
        return false;
    }

    // Fix corrupted data
    FPlayerSaveData RecoveredData = CorruptedSaveGame->PlayerData;
    FixCorruptedData(RecoveredData);

    // Validate the recovered data
    if (!ValidateSerializedData(RecoveredData))
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("Recovered data still fails validation"));
        return false;
    }

    // Save the recovered data
    if (SavePlayerData(RecoveredData))
    {
        DAILY_REWARDS_LOG_SERVICE(TEXT("Successfully saved recovered data"));
        return true;
    }
    else
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("Failed to save recovered data"));
        return false;
    }
}

bool UPlayerDataService::ValidateSerializedData(const FPlayerSaveData& Data) const
{
    DAILY_REWARDS_LOG_SERVICE(TEXT("ValidateSerializedData called"));

    // Basic validation (reuse existing validation)
    if (!IsPlayerDataValid(Data))
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("Basic validation failed"));
        return false;
    }

    // Additional serialization-specific checks
    
    // Check for reasonable value ranges
    if (Data.WalletData.Coins > 999999 || Data.WalletData.Gems > 999999 || 
        Data.WalletData.Tokens > 999999 || Data.WalletData.Experience > 999999)
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("Wallet values exceed reasonable maximum"));
        return false;
    }

    // Check for consistent day progression
    for (int32 i = 0; i < Data.DailyRewards.Num(); ++i)
    {
        const FDailyReward& Reward = Data.DailyRewards[i];
        if (Reward.Day != (i + 1))
        {
            DAILY_REWARDS_LOG_ERROR(TEXT("Inconsistent day numbering in rewards array"));
            return false;
        }
    }

    // Check for duplicate reward types in a single day (shouldn't happen but good to verify)
    TSet<ERewardType> UsedTypes;
    for (const FDailyReward& Reward : Data.DailyRewards)
    {
        if (UsedTypes.Contains(Reward.Type))
        {
            DAILY_REWARDS_LOG_WARNING(TEXT("Duplicate reward type %s found in rewards"), 
                *UEnum::GetValueAsString(Reward.Type));
        }
        UsedTypes.Add(Reward.Type);
    }

    // Check last claim time is reasonable (not in the future, not too far in the past)
    FDateTime Now = FDateTime::Now();
    FDateTime LastClaim = Data.GetLastClaimTime();
    
    if (LastClaim > Now)
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("Last claim time is in the future"));
        return false;
    }
    
    // Allow up to 1 year in the past (for long-term players)
    FDateTime OneYearAgo = Now - FTimespan::FromDays(365);
    if (LastClaim < OneYearAgo)
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("Last claim time is very old (%s), but allowing it"), 
            *LastClaim.ToString());
    }

    DAILY_REWARDS_LOG_SERVICE(TEXT("Serialization validation passed"));
    return true;
}
