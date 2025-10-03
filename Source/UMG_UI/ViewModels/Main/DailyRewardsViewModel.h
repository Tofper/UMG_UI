#pragma once

#include "CoreMinimal.h"
#include "UMG_UI/ViewModels/Base/BaseViewModel.h"
#include "UMG_UI/Core/Types/DailyRewardsTypes.h"
#include "Engine/TimerHandle.h"
#include "DailyRewardsViewModel.generated.h"

class UDailyRewardsSystemModel;
class UPlayerWalletModel;
class UDailyRewardsService;
class UPlayerDataService;
class UPlayerWalletViewModel;
class UDailyRewardCardViewModel;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRerollComplete);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRewardClaimed, int32, DayNumber, FDailyReward, RewardData);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRewardClaimStateChanged, int32, DayNumber, ERewardCardState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRerollCountChanged, int32, CurrentRerolls, int32, MaxRerolls);

/**
 * Main ViewModel coordinating the entire Daily Rewards system
 * Manages child ViewModels, handles user interactions, and coordinates business logic
 */
UCLASS(BlueprintType, Blueprintable)
class UMG_UI_API UDailyRewardsViewModel : public UBaseViewModel
{
	GENERATED_BODY()

public:
	UDailyRewardsViewModel();

	// Initialization
	UFUNCTION(BlueprintCallable, Category = "DailyRewards")
	void SetSystemModel(UDailyRewardsSystemModel* InSystemModel);

	UFUNCTION(BlueprintCallable, Category = "DailyRewards")
	void SetWalletModel(UPlayerWalletModel* InWalletModel);

	UFUNCTION(BlueprintCallable, Category = "DailyRewards")
	void SetRewardsService(UDailyRewardsService* InRewardsService);

	UFUNCTION(BlueprintCallable, Category = "DailyRewards")
	void SetPlayerDataService(UPlayerDataService* InPlayerDataService);

	// Child ViewModel getters
	UFUNCTION(BlueprintPure, Category = "DailyRewards")
	UPlayerWalletViewModel* GetWalletViewModel() const { return WalletViewModel; }

	UFUNCTION(BlueprintPure, Category = "DailyRewards")
	TArray<UDailyRewardCardViewModel*> GetCardViewModels() const;

	UFUNCTION(BlueprintPure, Category = "DailyRewards")
	UDailyRewardCardViewModel* GetCardViewModel(int32 DayNumber) const;

	// System state getters (for UI binding)
	UFUNCTION(BlueprintPure, Category = "DailyRewards", FieldNotify)
	int32 GetCurrentDay() const { return CurrentDay; }

	UFUNCTION(BlueprintPure, Category = "DailyRewards", FieldNotify)
	int32 GetCurrentRerolls() const { return CurrentRerolls; }

	UFUNCTION(BlueprintPure, Category = "DailyRewards", FieldNotify)
	int32 GetMaxRerolls() const { return MaxRerolls; }

	UFUNCTION(BlueprintPure, Category = "DailyRewards", FieldNotify)
	bool GetCanReroll() const { return CurrentRerolls < MaxRerolls && !bIsRerolling; }

	UFUNCTION(BlueprintPure, Category = "DailyRewards", FieldNotify)
	bool GetIsRerolling() const { return bIsRerolling; }

	UFUNCTION(BlueprintPure, Category = "DailyRewards")
	int32 GetTotalDays() const { return TotalDays; }

	// Text getters
	UFUNCTION(BlueprintPure, Category = "DailyRewards")
	FText GetRerollCountText() const;

	UFUNCTION(BlueprintPure, Category = "DailyRewards")
	FText GetCurrentDayText() const;

	// State getters
	UFUNCTION(BlueprintPure, Category = "DailyRewards")
	bool CanReroll() const { return bCanReroll; }

	// Commands
	UFUNCTION(BlueprintCallable, Category = "DailyRewards")
	void ExecuteReroll();

	UFUNCTION(BlueprintCallable, Category = "DailyRewards")
	void HandleClaimReward(int32 DayNumber, FDailyReward RewardData);

	UFUNCTION(BlueprintCallable, Category = "DailyRewards")
	void RequestClose();

	// UI Management
	UFUNCTION(BlueprintCallable, Category = "DailyRewards")
	void RefreshUI();

	UFUNCTION(BlueprintCallable, Category = "DailyRewards")
	void RefreshSystem();

	// External notifications (for Subsystem service calls)
	/**
	 * Called when an external system (like PlayerController) successfully claims a reward
	 * Updates the UI to reflect the changes made by the service layer
	 * @param DayNumber The day that was claimed
	 * @param RewardData The reward that was claimed
	 */
	UFUNCTION(BlueprintCallable, Category = "DailyRewards")
	void OnExternalClaimSuccess(int32 DayNumber, const FDailyReward& RewardData);

	/**
	 * Called when an external system (like PlayerController) successfully executes a reroll
	 * Updates the UI to reflect the changes made by the service layer
	 */
	UFUNCTION(BlueprintCallable, Category = "DailyRewards")
	void OnExternalRerollSuccess();

	// Events
	UPROPERTY(BlueprintAssignable, Category = "DailyRewards")
	FOnRerollComplete OnRerollComplete;

	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRerollStarted);
	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRerollDataUpdated);
	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCloseRequested);
	
	UPROPERTY(BlueprintAssignable, Category = "DailyRewards")
	FOnRerollStarted OnRerollStarted;
	
	UPROPERTY(BlueprintAssignable, Category = "DailyRewards")
	FOnRerollDataUpdated OnRerollDataUpdated;

	UPROPERTY(BlueprintAssignable, Category = "DailyRewards")
	FOnRewardClaimed OnRewardClaimed;

	UPROPERTY(BlueprintAssignable, Category = "DailyRewards")
	FOnRewardClaimStateChanged OnRewardClaimStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "DailyRewards")
	FOnRerollCountChanged OnRerollCountChanged;

	UPROPERTY(BlueprintAssignable, Category = "DailyRewards")
	FOnCloseRequested OnCloseRequested;

	// Animation completion notification
	UFUNCTION(BlueprintCallable, Category = "Daily Rewards")
	void NotifyRerollAnimationComplete();

protected:
	virtual void OnInitialize() override;
	virtual void OnShutdown() override;

private:
	// Model references
	UPROPERTY()
	TObjectPtr<UDailyRewardsSystemModel> SystemModel;

	UPROPERTY()
	TObjectPtr<UPlayerWalletModel> WalletModel;

	UPROPERTY()
	TObjectPtr<UDailyRewardsService> RewardsService;

	UPROPERTY()
	TObjectPtr<UPlayerDataService> PlayerDataService;

	// Child ViewModels
	UPROPERTY()
	TObjectPtr<UPlayerWalletViewModel> WalletViewModel;

	UPROPERTY()
	TArray<TObjectPtr<UDailyRewardCardViewModel>> CardViewModels;

	// System state
	UPROPERTY(FieldNotify)
	int32 CurrentDay = 1;

	UPROPERTY(FieldNotify)
	int32 CurrentRerolls = 0;

	UPROPERTY(FieldNotify)
	int32 MaxRerolls = 3;

	UPROPERTY(FieldNotify)
	bool bIsRerolling = false;

	UPROPERTY(FieldNotify)
	bool bCanReroll = false;

	UPROPERTY(EditAnywhere, Category = "Settings")
	int32 TotalDays = 7;

	// Initialization methods
	void CreateChildViewModels();
	void CreateWalletViewModel();
	void CreateCardViewModels();
	void BindToModels();
	void UnbindFromModels();

	// Model event handlers
	UFUNCTION()
	void OnSystemModelChanged();

	UFUNCTION()
	void OnWalletModelChanged();

	// Card event handlers
	UFUNCTION()
	void OnCardClaimPressed(int32 DayNumber, FDailyReward RewardData);

	UFUNCTION()
	void OnCardAnimationComplete(int32 DayNumber);

	// Reroll methods
	void UpdateCardViewModelsWithNewRewards();
	
	// Updates all card ViewModels with current reward data from the system model
	void UpdateAllCardViewModels();

	// Helper methods
	void UpdateSystemState();
	void ValidateClaimRequest(int32 DayNumber, const FDailyReward& RewardData);
	void ProcessSuccessfulClaim(int32 DayNumber, const FDailyReward& RewardData);
	void NotifyAllPropertiesChanged();

	// Validation
	bool IsValidDayNumber(int32 DayNumber) const;
	bool CanClaimDay(int32 DayNumber) const;
};
