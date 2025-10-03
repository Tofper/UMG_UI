#pragma once

#include "CoreMinimal.h"
#include "UMG_UI/ViewModels/Base/BaseViewModel.h"
#include "UMG_UI/Core/Types/DailyRewardsTypes.h"
#include "DailyRewardCardViewModel.generated.h"

class UDailyRewardModel;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnClaimPressed, int32, DayNumber, FDailyReward, RewardData);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCardAnimationStart, int32, DayNumber);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCardAnimationComplete, int32, DayNumber);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRewardSwapRequested, const FDailyReward&, PendingReward);

/**
 * ViewModel for managing individual daily reward card presentation logic
 * Handles card state, animations, and user interactions
 */
UCLASS(BlueprintType, Blueprintable)
class UMG_UI_API UDailyRewardCardViewModel : public UBaseViewModel
{
	GENERATED_BODY()

public:
	UDailyRewardCardViewModel();

	// Initialization
	UFUNCTION(BlueprintCallable, Category = "Card")
	void SetRewardModel(UDailyRewardModel* InRewardModel);

	UFUNCTION(BlueprintCallable, Category = "Card")
	void SetDayNumber(int32 InDayNumber);

	// Manual refresh method
	UFUNCTION(BlueprintCallable, Category = "Card")
	void RefreshFromModel();

	bool HasPendingRewardData() const { return bHasPendingRewardData; }
	const FDailyReward& GetPendingReward() const { return PendingRewardData; }

	// Core data getters (for UI binding)
	UFUNCTION(BlueprintPure, Category = "Card", FieldNotify)
	int32 GetDayNumber() const { return DayNumber; }

	UFUNCTION(BlueprintPure, Category = "Card", FieldNotify)
	FDailyReward GetRewardData() const { return RewardData; }

	UFUNCTION(BlueprintPure, Category = "Card")
	ERewardType GetRewardType() const { return RewardData.Type; }

	UFUNCTION(BlueprintPure, Category = "Card")
	int32 GetRewardAmount() const { return RewardData.Amount; }

	UFUNCTION(BlueprintPure, Category = "Card")
	ERewardCardState GetCardState() const { return RewardData.State; }

	// Visual state getters
	UFUNCTION(BlueprintPure, Category = "Card", FieldNotify)
	bool GetShowClaimButton() const { return RewardData.State == ERewardCardState::Available; }

	UFUNCTION(BlueprintPure, Category = "Card", FieldNotify)
	bool GetIsLocked() const { return RewardData.State == ERewardCardState::Locked; }

	UFUNCTION(BlueprintPure, Category = "Card", FieldNotify)
	bool GetIsClaimed() const { return RewardData.State == ERewardCardState::Claimed; }

	UFUNCTION(BlueprintPure, Category = "Card", FieldNotify)
	bool GetCanClaim() const { return RewardData.State == ERewardCardState::Available && !bIsAnimating; }

	UFUNCTION(BlueprintPure, Category = "Card", FieldNotify)
	float GetGlowIntensity() const { return GlowIntensity; }

	UFUNCTION(BlueprintPure, Category = "Card", FieldNotify)
	bool GetIsAnimating() const { return bIsAnimating; }

	UFUNCTION(BlueprintPure, Category = "Card")
	bool GetIsInitialized() const { return bIsInitialized; }

	// Color getters for different reward types
	UFUNCTION(BlueprintPure, Category = "Card")
	FLinearColor GetGlowColor() const;

	UFUNCTION(BlueprintPure, Category = "Card")
	FLinearColor GetCardBackgroundColor() const;

	UFUNCTION(BlueprintPure, Category = "Card")
	FLinearColor GetRewardTypeColor() const;

	// Text getters
	UFUNCTION(BlueprintPure, Category = "Card")
	FText GetDayText() const;

	UFUNCTION(BlueprintPure, Category = "Card")
	FText GetRewardAmountText() const;

	UFUNCTION(BlueprintPure, Category = "Card")
	FText GetRewardTypeText() const;

	// Commands
	UFUNCTION(BlueprintCallable, Category = "Card")
	void ExecuteClaim();

	// Animation control
	UFUNCTION(BlueprintCallable, Category = "Card")
	void PlayRevealAnimation();

	UFUNCTION(BlueprintCallable, Category = "Card")
	void PlayClaimAnimation();

	UFUNCTION(BlueprintCallable, Category = "Card")
	void PlayPulseAnimation();

	UFUNCTION(BlueprintCallable, Category = "Card")
	void StopAllAnimations();

	// Called by UI when animations complete
	UFUNCTION(BlueprintCallable, Category = "Card")
	void NotifyAnimationComplete();

	// Bind to Widget animation events
	UFUNCTION(BlueprintCallable, Category = "Card")
	void BindToWidget(class UWDailyRewardCard* Widget);

	// Events
	UPROPERTY(BlueprintAssignable, Category = "Card")
	FOnClaimPressed OnClaimPressed;

	UPROPERTY(BlueprintAssignable, Category = "Card")
	FOnCardAnimationStart OnCardAnimationStart;

	UPROPERTY(BlueprintAssignable, Category = "Card")
	FOnCardAnimationComplete OnCardAnimationComplete;

	UPROPERTY(BlueprintAssignable, Category = "Card")
	FOnRewardSwapRequested OnRewardSwapRequested;

protected:
	virtual void OnInitialize() override;
	virtual void OnShutdown() override;

private:
	// Model reference
	UPROPERTY()
	TObjectPtr<UDailyRewardModel> RewardModel;

	// Core data used for binding
	UPROPERTY(FieldNotify)
	int32 DayNumber = 1;

	UPROPERTY(FieldNotify)
	FDailyReward RewardData;

	// Visual state
	UPROPERTY(FieldNotify)
	float GlowIntensity = 0.0f;

	UPROPERTY(FieldNotify)
	bool bIsAnimating = false;

	// Model event handlers
	UFUNCTION()
	void OnRewardModelChanged();

	// Widget event handlers
	UFUNCTION()
	void OnWidgetAnimationComplete(int32 InDayNumber);

	// Helper methods
	void HandleIncomingRewardData(const FDailyReward& NewRewardData);
	void UpdateVisualState();
	void NotifyAllPropertiesChanged();

	bool bHasPendingRewardData = false;
	FDailyReward PendingRewardData;
};
