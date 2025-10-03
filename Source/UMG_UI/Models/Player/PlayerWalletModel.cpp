#include "PlayerWalletModel.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"

UPlayerWalletModel::UPlayerWalletModel()
{
    // Initialize with default wallet data
    WalletData = FWalletData();
}

void UPlayerWalletModel::InitializeWallet(const FWalletData& InitialData)
{
    DAILY_REWARDS_LOG_MODEL(TEXT("InitializeWallet called"));
    DAILY_REWARDS_LOG_MODEL(TEXT("Initial data - Coins: %d, Gems: %d, Tokens: %d, XP: %d"), 
        InitialData.Coins, InitialData.Gems, InitialData.Tokens, InitialData.Experience);
    
    WalletData = InitialData;
    Initialize();
    NotifyModelChanged();
    
    DAILY_REWARDS_LOG_MODEL(TEXT("Wallet initialized successfully"));
}

void UPlayerWalletModel::SetCoins(int32 Amount)
{
    if (Amount < 0)
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("Invalid coin amount: %d (must be >= 0)"), Amount);
        return;
    }
    
    if (WalletData.Coins != Amount)
    {
        WalletData.Coins = Amount;
        NotifyModelChanged();
    }
}

void UPlayerWalletModel::SetGems(int32 Amount)
{
    if (Amount < 0)
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("Invalid gem amount: %d (must be >= 0)"), Amount);
        return;
    }
    
    if (WalletData.Gems != Amount)
    {
        WalletData.Gems = Amount;
        NotifyModelChanged();
    }
}

void UPlayerWalletModel::SetTokens(int32 Amount)
{
    if (Amount < 0)
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("Invalid token amount: %d (must be >= 0)"), Amount);
        return;
    }
    
    if (WalletData.Tokens != Amount)
    {
        WalletData.Tokens = Amount;
        NotifyModelChanged();
    }
}

void UPlayerWalletModel::SetExperience(int32 Amount)
{
    if (Amount < 0)
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("Invalid experience amount: %d (must be >= 0)"), Amount);
        return;
    }
    
    if (WalletData.Experience != Amount)
    {
        WalletData.Experience = Amount;
        NotifyModelChanged();
    }
}

void UPlayerWalletModel::AddCoins(int32 Amount)
{
    if (Amount > 0)
    {
        WalletData.Coins += Amount;
        NotifyModelChanged();
        DAILY_REWARDS_LOG_MODEL(TEXT("Added %d coins. New total: %d"), Amount, WalletData.Coins);
    }
    else if (Amount < 0)
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("Cannot add negative coins: %d"), Amount);
    }
}

void UPlayerWalletModel::AddGems(int32 Amount)
{
    if (Amount > 0)
    {
        WalletData.Gems += Amount;
        NotifyModelChanged();
        DAILY_REWARDS_LOG_MODEL(TEXT("Added %d gems. New total: %d"), Amount, WalletData.Gems);
    }
    else if (Amount < 0)
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("Cannot add negative gems: %d"), Amount);
    }
}

void UPlayerWalletModel::AddTokens(int32 Amount)
{
    if (Amount > 0)
    {
        WalletData.Tokens += Amount;
        NotifyModelChanged();
        DAILY_REWARDS_LOG_MODEL(TEXT("Added %d tokens. New total: %d"), Amount, WalletData.Tokens);
    }
    else if (Amount < 0)
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("Cannot add negative tokens: %d"), Amount);
    }
}

void UPlayerWalletModel::AddExperience(int32 Amount)
{
    if (Amount > 0)
    {
        WalletData.Experience += Amount;
        NotifyModelChanged();
        DAILY_REWARDS_LOG_MODEL(TEXT("Added %d XP. New total: %d"), Amount, WalletData.Experience);
    }
    else if (Amount < 0)
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("Cannot add negative experience: %d"), Amount);
    }
}

void UPlayerWalletModel::ApplyReward(ERewardType Type, int32 Amount)
{
    switch (Type)
    {
        case ERewardType::Coins:
            AddCoins(Amount);
            break;
        case ERewardType::Gems:
            AddGems(Amount);
            break;
        case ERewardType::Tokens:
            AddTokens(Amount);
            break;
        case ERewardType::Experience:
            AddExperience(Amount);
            break;
        default:
            DAILY_REWARDS_LOG_WARNING(TEXT("Unknown reward type for ApplyReward"));
            break;
    }
}

bool UPlayerWalletModel::CanAfford(ERewardType Type, int32 Amount) const
{
    return GetCurrencyAmount(Type) >= Amount;
}

bool UPlayerWalletModel::SpendCurrency(ERewardType Type, int32 Amount)
{
    if (!CanAfford(Type, Amount))
    {
        return false;
    }

    switch (Type)
    {
        case ERewardType::Coins:
            SetCoins(WalletData.Coins - Amount);
            break;
        case ERewardType::Gems:
            SetGems(WalletData.Gems - Amount);
            break;
        case ERewardType::Tokens:
            SetTokens(WalletData.Tokens - Amount);
            break;
        case ERewardType::Experience:
            SetExperience(WalletData.Experience - Amount);
            break;
        default:
            return false;
    }

    return true;
}

int32 UPlayerWalletModel::GetCurrencyAmount(ERewardType Type) const
{
    switch (Type)
    {
        case ERewardType::Coins:
            return WalletData.Coins;
        case ERewardType::Gems:
            return WalletData.Gems;
        case ERewardType::Tokens:
            return WalletData.Tokens;
        case ERewardType::Experience:
            return WalletData.Experience;
        default:
            return 0;
    }
}

void UPlayerWalletModel::UpdateWalletData(const FWalletData& NewData)
{
    // Validate all amounts before updating
    if (NewData.Coins < 0 || NewData.Gems < 0 || NewData.Tokens < 0 || NewData.Experience < 0)
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("Invalid wallet data - negative values detected"));
        return;
    }

    WalletData = NewData;
    NotifyModelChanged();
}
