#include "DailyRewardsViewModel.h"
#include "UMG_UI/Models/Rewards/DailyRewardsSystemModel.h"
#include "UMG_UI/Models/Player/PlayerWalletModel.h"
#include "UMG_UI/Services/DailyRewardsService.h"
#include "UMG_UI/Services/PlayerDataService.h"
#include "UMG_UI/ViewModels/Card/DailyRewardCardViewModel.h"
#include "UMG_UI/ViewModels/Wallet/PlayerWalletViewModel.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"

UDailyRewardsViewModel::UDailyRewardsViewModel()
{
    // Initialize default values
    CurrentDay = 1;
    CurrentRerolls = 0;
    MaxRerolls = 3;
    bIsRerolling = false;
    TotalDays = 7;
    
    // Calculate initial bCanReroll value
    bCanReroll = CurrentRerolls < MaxRerolls && !bIsRerolling;
    
}

void UDailyRewardsViewModel::SetSystemModel(UDailyRewardsSystemModel* InSystemModel)
{
    DAILY_REWARDS_LOG_VIEWMODEL(TEXT("SetSystemModel called with %s"), InSystemModel ? TEXT("Valid Model") : TEXT("NULL"));
    
    if (SystemModel != InSystemModel)
    {
        DAILY_REWARDS_LOG_VIEWMODEL(TEXT("SystemModel changed, rebinding"));
        UnbindFromModels();
        SystemModel = InSystemModel;
        BindToModels();
        UpdateSystemState();
        
        // Recreate card ViewModels with system model
        UpdateAllCardViewModels();
        DAILY_REWARDS_LOG_VIEWMODEL(TEXT("SystemModel set and card ViewModels recreated"));
    }
    else
    {
        DAILY_REWARDS_LOG_VERBOSE(TEXT("SystemModel unchanged"));
    }
}

void UDailyRewardsViewModel::SetWalletModel(UPlayerWalletModel* InWalletModel)
{
    if (WalletModel != InWalletModel)
    {
        UnbindFromModels();
        WalletModel = InWalletModel;
        BindToModels();
        UpdateSystemState();
    }
}

void UDailyRewardsViewModel::SetRewardsService(UDailyRewardsService* InRewardsService)
{
    RewardsService = InRewardsService;
}

void UDailyRewardsViewModel::SetPlayerDataService(UPlayerDataService* InPlayerDataService)
{
    DAILY_REWARDS_LOG_VIEWMODEL(TEXT("SetPlayerDataService called with %s"), InPlayerDataService ? TEXT("Valid Service") : TEXT("NULL"));
    PlayerDataService = InPlayerDataService;
}

TArray<UDailyRewardCardViewModel*> UDailyRewardsViewModel::GetCardViewModels() const
{
    TArray<UDailyRewardCardViewModel*> Result;
    for (TObjectPtr<UDailyRewardCardViewModel> CardViewModel : CardViewModels)
    {
        if (CardViewModel)
        {
            Result.Add(CardViewModel);
        }
    }
    return Result;
}

UDailyRewardCardViewModel* UDailyRewardsViewModel::GetCardViewModel(int32 DayNumber) const
{
    if (!IsValidDayNumber(DayNumber))
    {
        return nullptr;
    }

    for (TObjectPtr<UDailyRewardCardViewModel> CardViewModel : CardViewModels)
    {
        if (CardViewModel && CardViewModel->GetDayNumber() == DayNumber)
        {
            return CardViewModel;
        }
    }
    return nullptr;
}

FText UDailyRewardsViewModel::GetRerollCountText() const
{
    return FText::Format(FText::FromString("{0}/{1}"), CurrentRerolls, MaxRerolls);
}

FText UDailyRewardsViewModel::GetCurrentDayText() const
{
    return FText::Format(FText::FromString("Day {0}"), CurrentDay);
}

void UDailyRewardsViewModel::ExecuteReroll()
{
    DAILY_REWARDS_LOG_VIEWMODEL(TEXT("ExecuteReroll called - bCanReroll=%s, RewardsService=%s, SystemModel=%s, bIsRerolling=%s"), 
        bCanReroll ? TEXT("TRUE") : TEXT("FALSE"),
        RewardsService ? TEXT("Valid") : TEXT("NULL"),
        SystemModel ? TEXT("Valid") : TEXT("NULL"),
        bIsRerolling ? TEXT("TRUE") : TEXT("FALSE"));
    
    if (!bCanReroll || !RewardsService || !SystemModel || bIsRerolling)
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("Cannot execute reroll - conditions not met"));
        return;
    }

    bIsRerolling = true;
    UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(bIsRerolling);
    DAILY_REWARDS_LOG_VERBOSE(TEXT("Set bIsRerolling to TRUE"));

    // Notify UI that reroll has started
    OnRerollStarted.Broadcast();
    
    FClaimResult Result = RewardsService->ExecuteReroll(SystemModel, WalletModel);
    
    if (Result.bSuccess)
    {
        // Update ViewModel state from the updated models
        CurrentRerolls = SystemModel->GetRerollsUsed();
        UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(CurrentRerolls);
        
        DAILY_REWARDS_LOG_VIEWMODEL(TEXT("Updated reroll count to %d"), CurrentRerolls);
        
        // Save progress
        if (PlayerDataService)
        {
            FPlayerSaveData SaveData;
            SaveData.WalletData = WalletModel->GetWalletData();
            SaveData.DailyRewards = SystemModel->GetSaveData().DailyRewards;
            SaveData.CurrentDay = SystemModel->GetCurrentDay();
            SaveData.RerollsUsed = SystemModel->GetRerollsUsed();
            SaveData.SetLastClaimTime(SystemModel->GetLastClaimTime());
            PlayerDataService->SavePlayerData(SaveData);
            DAILY_REWARDS_LOG_VERBOSE(TEXT("Saved player data after reroll"));
        }

        // Notify UI that reroll data has been updated
        OnRerollDataUpdated.Broadcast();
        
        DAILY_REWARDS_LOG_VERBOSE(TEXT("Reroll completed successfully via Service"));
    }
    else
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("Reroll failed: %s"), *Result.ErrorMessage);
        bIsRerolling = false;
        UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(bIsRerolling);
    }
}

void UDailyRewardsViewModel::RefreshUI()
{
    DAILY_REWARDS_LOG_VIEWMODEL(TEXT("RefreshUI called - refreshing all child ViewModels"));
    
    // Refresh wallet ViewModel
    if (WalletViewModel)
    {
        WalletViewModel->RefreshFromModel();
    }
    
    // Refresh all card ViewModels
    for (TObjectPtr<UDailyRewardCardViewModel> CardViewModel : CardViewModels)
    {
        if (CardViewModel)
        {
            CardViewModel->RefreshFromModel();
        }
    }
    
    // Update system state
    UpdateSystemState();
    
    DAILY_REWARDS_LOG_VIEWMODEL(TEXT("RefreshUI completed"));
}

void UDailyRewardsViewModel::HandleClaimReward(int32 DayNumber, FDailyReward RewardData)
{
    if (!IsValidDayNumber(DayNumber) || !CanClaimDay(DayNumber))
    {
        return;
    }

    ValidateClaimRequest(DayNumber, RewardData);
}

void UDailyRewardsViewModel::RequestClose()
{
    DAILY_REWARDS_LOG_VIEWMODEL(TEXT("RequestClose called - broadcasting close request"));
    OnCloseRequested.Broadcast();
}

void UDailyRewardsViewModel::RefreshSystem()
{
    if (SystemModel)
    {
        UpdateSystemState();
        NotifyAllPropertiesChanged();
    }
}

void UDailyRewardsViewModel::OnExternalClaimSuccess(int32 DayNumber, const FDailyReward& RewardData)
{
    DAILY_REWARDS_LOG_VIEWMODEL(TEXT("OnExternalClaimSuccess called for Day %d - Reward: %s x%d"), 
        DayNumber, *UEnum::GetValueAsString(RewardData.Type), RewardData.Amount);
    
    // Update card ViewModel with the updated reward model
    if (UDailyRewardCardViewModel* CardViewModel = GetCardViewModel(DayNumber))
    {
        DAILY_REWARDS_LOG_VERBOSE(TEXT("Updating card ViewModel from external claim"));
        CardViewModel->SetRewardModel(SystemModel->GetRewardForDay(DayNumber));
    }
    else
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("No card ViewModel found for Day %d"), DayNumber);
    }
    
    // Broadcast events for UI updates
    DAILY_REWARDS_LOG_VERBOSE(TEXT("Broadcasting external claim events"));
    OnRewardClaimed.Broadcast(DayNumber, RewardData);
    OnRewardClaimStateChanged.Broadcast(DayNumber, ERewardCardState::Claimed);
    
    // Update system state
    UpdateSystemState();
    NotifyAllPropertiesChanged();
}

void UDailyRewardsViewModel::OnExternalRerollSuccess()
{
    DAILY_REWARDS_LOG_VIEWMODEL(TEXT("OnExternalRerollSuccess called"));
    
    // Update all card ViewModels with reward data
    for (int32 Day = 1; Day <= 7; ++Day)
    {
        if (UDailyRewardCardViewModel* CardViewModel = GetCardViewModel(Day))
        {
            CardViewModel->SetRewardModel(SystemModel->GetRewardForDay(Day));
        }
    }
    
    // Broadcast reroll complete event
    OnRerollComplete.Broadcast();
    
    // Update system state
    UpdateSystemState();
    NotifyAllPropertiesChanged();
}

void UDailyRewardsViewModel::OnInitialize()
{
    DAILY_REWARDS_LOG_VIEWMODEL(TEXT("OnInitialize called - SystemModel=%s, WalletModel=%s"), 
        SystemModel ? TEXT("Valid") : TEXT("NULL"),
        WalletModel ? TEXT("Valid") : TEXT("NULL"));
    
    CreateChildViewModels();
    BindToModels();
    UpdateSystemState();
    
    DAILY_REWARDS_LOG_VIEWMODEL(TEXT("OnInitialize completed"));
}

void UDailyRewardsViewModel::OnShutdown()
{
    UnbindFromModels();
    
    // Clean up card view models
    for (UDailyRewardCardViewModel* CardViewModel : CardViewModels)
    {
        if (CardViewModel)
        {
            CardViewModel->OnClaimPressed.RemoveDynamic(this, &UDailyRewardsViewModel::OnCardClaimPressed);
        }
    }
    CardViewModels.Empty();

    // Clean up wallet view model
    if (WalletViewModel)
    {
        WalletViewModel->Shutdown();
    }

    // Clear references
    SystemModel = nullptr;
    WalletModel = nullptr;
    RewardsService = nullptr;
    PlayerDataService = nullptr;
}

void UDailyRewardsViewModel::CreateChildViewModels()
{
    CreateWalletViewModel();
    UpdateAllCardViewModels();
}

void UDailyRewardsViewModel::CreateWalletViewModel()
{
    if (WalletModel)
    {
        WalletViewModel = NewObject<UPlayerWalletViewModel>(this);
        WalletViewModel->SetWalletModel(WalletModel);
    }
}


void UDailyRewardsViewModel::BindToModels()
{
    // Always unbind first to prevent duplicate bindings
    UnbindFromModels();
    
    if (SystemModel)
    {
        SystemModel->OnModelChanged.AddDynamic(this, &UDailyRewardsViewModel::OnSystemModelChanged);
        DAILY_REWARDS_LOG_VERBOSE(TEXT("Bound to SystemModel OnModelChanged"));
    }

    if (WalletModel)
    {
        WalletModel->OnModelChanged.AddDynamic(this, &UDailyRewardsViewModel::OnWalletModelChanged);
        DAILY_REWARDS_LOG_VERBOSE(TEXT("Bound to WalletModel OnModelChanged"));
    }
}

void UDailyRewardsViewModel::UnbindFromModels()
{
    if (SystemModel)
    {
        SystemModel->OnModelChanged.RemoveDynamic(this, &UDailyRewardsViewModel::OnSystemModelChanged);
        DAILY_REWARDS_LOG_VERBOSE(TEXT("Unbound from SystemModel OnModelChanged"));
    }

    if (WalletModel)
    {
        WalletModel->OnModelChanged.RemoveDynamic(this, &UDailyRewardsViewModel::OnWalletModelChanged);
        DAILY_REWARDS_LOG_VERBOSE(TEXT("Unbound from WalletModel OnModelChanged"));
    }
}

void UDailyRewardsViewModel::OnSystemModelChanged()
{
    DAILY_REWARDS_LOG_VIEWMODEL(TEXT("OnSystemModelChanged called - updating system state and card ViewModels"));
    
    // Update system state (current day, rerolls, etc.)
    UpdateSystemState();
    
    // Update all card ViewModels with reward data from the models
    UpdateCardViewModelsWithNewRewards();
}

void UDailyRewardsViewModel::OnWalletModelChanged()
{
    UpdateSystemState();
}

void UDailyRewardsViewModel::OnCardClaimPressed(int32 DayNumber, FDailyReward RewardData)
{
    HandleClaimReward(DayNumber, RewardData);
}

void UDailyRewardsViewModel::OnCardAnimationComplete(int32 DayNumber)
{
    OnRewardClaimStateChanged.Broadcast(DayNumber, ERewardCardState::Claimed);
}

void UDailyRewardsViewModel::NotifyRerollAnimationComplete()
{
    DAILY_REWARDS_LOG_VIEWMODEL(TEXT("NotifyRerollAnimationComplete called"));
    
    bIsRerolling = false;
    UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(bIsRerolling);
    
    // Update system state to ensure bCanReroll is recalculated
    UpdateSystemState();
    
    // Broadcast reroll count change to update button
    OnRerollCountChanged.Broadcast(CurrentRerolls, MaxRerolls);
    
    OnRerollComplete.Broadcast();
    
    DAILY_REWARDS_LOG_VIEWMODEL(TEXT("Reroll animation completed, bCanReroll: %s"), 
        bCanReroll ? TEXT("TRUE") : TEXT("FALSE"));
}

void UDailyRewardsViewModel::UpdateCardViewModelsWithNewRewards()
{
    // Use the unified method to update all card ViewModels with current model data
    UpdateAllCardViewModels();
}

void UDailyRewardsViewModel::UpdateAllCardViewModels()
{
    DAILY_REWARDS_LOG_VIEWMODEL(TEXT("UpdateAllCardViewModels called - SystemModel=%s"), SystemModel ? TEXT("Valid") : TEXT("NULL"));
    
    if (!SystemModel)
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("SystemModel is null, cannot update card ViewModels"));
        return;
    }

    const TArray<UDailyRewardModel*>& AllRewards = SystemModel->GetAllRewards();
    DAILY_REWARDS_LOG_VERBOSE(TEXT("SystemModel has %d reward models"), AllRewards.Num());
    
    // Log all available reward models in the system
    for (int32 i = 0; i < AllRewards.Num(); ++i)
    {
        if (AllRewards[i])
        {
            DAILY_REWARDS_LOG_VERBOSE(TEXT("SystemModel Reward %d - Day: %d, Type: %s, Amount: %d, State: %s"), 
                i,
                AllRewards[i]->GetDay(),
                *UEnum::GetValueAsString(AllRewards[i]->GetRewardType()),
                AllRewards[i]->GetAmount(),
                *UEnum::GetValueAsString(AllRewards[i]->GetState()));
        }
        else
        {
            DAILY_REWARDS_LOG_CRITICAL(TEXT("SystemModel Reward %d is NULL!"), i);
        }
    }
    
    DAILY_REWARDS_LOG_VERBOSE(TEXT("Updating %d card ViewModels"), TotalDays);
    
    // Ensure we have the right number of card ViewModels
    while (CardViewModels.Num() < TotalDays)
    {
        UDailyRewardCardViewModel* NewCardViewModel = NewObject<UDailyRewardCardViewModel>(this);
        NewCardViewModel->OnClaimPressed.AddDynamic(this, &UDailyRewardsViewModel::OnCardClaimPressed);
        CardViewModels.Add(NewCardViewModel);
        DAILY_REWARDS_LOG_VERBOSE(TEXT("Created new card ViewModel at index %d"), CardViewModels.Num() - 1);
    }
    
    // Remove excess card ViewModels if we have too many
    while (CardViewModels.Num() > TotalDays)
    {
        CardViewModels.RemoveAt(CardViewModels.Num() - 1);
        DAILY_REWARDS_LOG_VERBOSE(TEXT("Removed excess card ViewModel, now have %d"), CardViewModels.Num());
    }
    
    // Update all existing card ViewModels with their corresponding reward models
    for (int32 Day = 1; Day <= TotalDays; ++Day)
    {
        int32 Index = Day - 1; // Convert to 0-based index
        if (Index < CardViewModels.Num() && CardViewModels[Index])
        {
            DAILY_REWARDS_LOG_VERBOSE(TEXT("Setting up card ViewModel for Day %d"), Day);
            
            CardViewModels[Index]->SetDayNumber(Day);
            
            if (UDailyRewardModel* RewardModel = SystemModel->GetRewardForDay(Day))
            {
                DAILY_REWARDS_LOG_VERBOSE(TEXT("Found RewardModel for Day %d - Type: %s, Amount: %d, State: %s"), 
                    Day,
                    *UEnum::GetValueAsString(RewardModel->GetRewardType()),
                    RewardModel->GetAmount(),
                    *UEnum::GetValueAsString(RewardModel->GetState()));
                
                CardViewModels[Index]->SetRewardModel(RewardModel);
            }
            else
            {
                DAILY_REWARDS_LOG_CRITICAL(TEXT("No RewardModel found for Day %d! This will cause empty cards!"), Day);
            }
        }
    }
    
    DAILY_REWARDS_LOG_VIEWMODEL(TEXT("Updated %d card ViewModels successfully"), CardViewModels.Num());
}

void UDailyRewardsViewModel::UpdateSystemState()
{
    DAILY_REWARDS_LOG_VERBOSE(TEXT("UpdateSystemState called - SystemModel=%s"), SystemModel ? TEXT("Valid") : TEXT("NULL"));
    
    if (SystemModel)
    {
        int32 PreviousCurrentDay = CurrentDay;
        int32 PreviousCurrentRerolls = CurrentRerolls;
        bool PreviousCanReroll = bCanReroll;
        
        CurrentDay = SystemModel->GetCurrentDay();
        CurrentRerolls = SystemModel->GetRerollsUsed();
        bCanReroll = CurrentRerolls < MaxRerolls && !bIsRerolling;

        DAILY_REWARDS_LOG_VERBOSE(TEXT("System State Update: CurrentDay=%d->%d, CurrentRerolls=%d->%d, bCanReroll=%s->%s"), 
            PreviousCurrentDay, CurrentDay,
            PreviousCurrentRerolls, CurrentRerolls,
            PreviousCanReroll ? TEXT("TRUE") : TEXT("FALSE"),
            bCanReroll ? TEXT("TRUE") : TEXT("FALSE"));

        UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(CurrentDay);
        UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(CurrentRerolls);
        UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(bCanReroll);
        
        DAILY_REWARDS_LOG_VERBOSE(TEXT("Field value change notifications broadcasted"));
    }
    else
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("Cannot update system state - SystemModel is NULL"));
    }
}

void UDailyRewardsViewModel::ValidateClaimRequest(int32 DayNumber, const FDailyReward& RewardData)
{
    DAILY_REWARDS_LOG_VIEWMODEL(TEXT("ValidateClaimRequest called for Day %d - RewardsService=%s, SystemModel=%s, WalletModel=%s"), 
        DayNumber,
        RewardsService ? TEXT("Valid") : TEXT("NULL"),
        SystemModel ? TEXT("Valid") : TEXT("NULL"),
        WalletModel ? TEXT("Valid") : TEXT("NULL"));
    
    if (!RewardsService || !SystemModel || !WalletModel)
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("Cannot validate claim - missing required components"));
        return;
    }

    bool bCanClaim = RewardsService->CanClaimReward(DayNumber, SystemModel);
    DAILY_REWARDS_LOG_VERBOSE(TEXT("CanClaimReward result: %s"), bCanClaim ? TEXT("TRUE") : TEXT("FALSE"));
    
    if (bCanClaim)
    {
        DAILY_REWARDS_LOG_VIEWMODEL(TEXT("Proceeding to ProcessSuccessfulClaim"));
        ProcessSuccessfulClaim(DayNumber, RewardData);
    }
    else
    {
        DAILY_REWARDS_LOG_WARNING(TEXT("Cannot claim reward for Day %d"), DayNumber);
    }
}

void UDailyRewardsViewModel::ProcessSuccessfulClaim(int32 DayNumber, const FDailyReward& RewardData)
{
    DAILY_REWARDS_LOG_VIEWMODEL(TEXT("ProcessSuccessfulClaim called for Day %d - Reward: %s x%d"), 
        DayNumber, *UEnum::GetValueAsString(RewardData.Type), RewardData.Amount);
    
    // Use Service to handle all business logic and model updates
    FClaimResult Result = RewardsService->ClaimRewardWithWallet(DayNumber, RewardData, SystemModel, WalletModel);
    
    if (Result.bSuccess)
    {
        // Update card ViewModel with the updated reward model
        if (UDailyRewardCardViewModel* CardViewModel = GetCardViewModel(DayNumber))
        {
            DAILY_REWARDS_LOG_VERBOSE(TEXT("Updating card ViewModel"));
            CardViewModel->SetRewardModel(SystemModel->GetRewardForDay(DayNumber));
        }
        else
        {
            DAILY_REWARDS_LOG_WARNING(TEXT("No card ViewModel found for Day %d"), DayNumber);
        }
        
        // Broadcast events
        DAILY_REWARDS_LOG_VERBOSE(TEXT("Broadcasting claim events"));
        OnRewardClaimed.Broadcast(DayNumber, RewardData);
        OnRewardClaimStateChanged.Broadcast(DayNumber, ERewardCardState::Claimed);        
        DAILY_REWARDS_LOG_VIEWMODEL(TEXT("Successfully claimed reward for Day %d via Service"), DayNumber);
    }
    else
    {
        DAILY_REWARDS_LOG_ERROR(TEXT("Claim failed: %s"), *Result.ErrorMessage);
    }
}

void UDailyRewardsViewModel::NotifyAllPropertiesChanged()
{
    UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(CurrentDay);
    UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(CurrentRerolls);
    UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(bCanReroll);
    UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(bIsRerolling);
}

bool UDailyRewardsViewModel::IsValidDayNumber(int32 DayNumber) const
{
    return DayNumber >= 1 && DayNumber <= TotalDays;
}

bool UDailyRewardsViewModel::CanClaimDay(int32 DayNumber) const
{
    if (!SystemModel || !IsValidDayNumber(DayNumber))
    {
        return false;
    }

    return SystemModel->CanClaimDay(DayNumber);
}

