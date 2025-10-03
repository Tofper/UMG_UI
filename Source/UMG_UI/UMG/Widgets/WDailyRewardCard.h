#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UMG_UI/Core/Types/DailyRewardsTypes.h"
#include "MVVMViewModelBase.h"
#include "WDailyRewardCard.generated.h"

class UDailyRewardCardViewModel;
class UWClaimButton;
class UButton;
class UTextBlock;
class UImage;
class UBorder;
class UWidgetAnimation;

// Forward declaration for friend access
class UDailyRewardCardViewModel;

// Widget animation events
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWidgetAnimationComplete, int32, DayNumber);

/**
 * Individual daily reward card widget
 * Displays reward information and handles claim interactions
 * Binds to DailyRewardCardViewModel for data and state management
 */
UCLASS(BlueprintType, Blueprintable)
class UMG_UI_API UWDailyRewardCard : public UUserWidget
{
	GENERATED_BODY()

	friend class UDailyRewardCardViewModel;

public:
	UWDailyRewardCard(const FObjectInitializer& ObjectInitializer);

	// ViewModel binding
	UFUNCTION(BlueprintCallable, Category = "Card")
	void SetViewModel(UDailyRewardCardViewModel* InViewModel);

	UFUNCTION(BlueprintPure, Category = "Card")
	UDailyRewardCardViewModel* GetViewModel() const { return ViewModel; }


	// Animation control
	UFUNCTION(BlueprintCallable, Category = "Card")
	void PlayRevealAnimation();

	UFUNCTION(BlueprintCallable, Category = "Card")
	void PlayClaimAnimation();

	UFUNCTION(BlueprintCallable, Category = "Card")
	void PlayPulseAnimation();

	UFUNCTION(BlueprintCallable, Category = "Card")
	void UpdateVisualState();

	// Widget lifecycle
	UFUNCTION(BlueprintCallable, Category = "Widget")
	void InitializeWidget();
	
	UFUNCTION(BlueprintCallable, Category = "Widget")
	void ShutdownWidget();

	// Widget events
	UPROPERTY(BlueprintAssignable, Category = "Widget")
	FOnWidgetAnimationComplete OnWidgetAnimationComplete;

protected:
	// Native overrides
	virtual void NativeConstruct() override;
	virtual void NativePreConstruct() override;
	virtual void NativeDestruct() override;
	virtual void OnAnimationFinishedPlaying(UUMGSequencePlayer& Player) override;

	// Widget components (set in Blueprint)
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UBorder> CardBorder;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UImage> BackgroundImage;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UImage> GlowImage;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UTextBlock> DayText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UTextBlock> RewardAmountText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UTextBlock> RewardTypeText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UTextBlock> RewardIconText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UWClaimButton> ClaimButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UTextBlock> ClaimedCheckmarkText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UTextBlock> LockedIconText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UImage> LockedOverlay;

	// Animations (set in Blueprint)
	UPROPERTY(BlueprintReadOnly, Transient, meta = (BindWidgetAnim), Category = "Animations")
	TObjectPtr<UWidgetAnimation> RevealAnimation;

	UPROPERTY(BlueprintReadOnly, Transient, meta = (BindWidgetAnim), Category = "Animations")
	TObjectPtr<UWidgetAnimation> ClaimAnimation;

	UPROPERTY(BlueprintReadOnly, Transient, meta = (BindWidgetAnim), Category = "Animations")
	TObjectPtr<UWidgetAnimation> PulseAnimation;

	UPROPERTY(BlueprintReadOnly, Transient, meta = (BindWidgetAnim), Category = "Animations")
	TObjectPtr<UWidgetAnimation> HoverAnimation;

	UPROPERTY(BlueprintReadOnly, Transient, meta = (BindWidgetAnim), Category = "Animations")
	TObjectPtr<UWidgetAnimation> SwapAnimation;

private:
	// ViewModel reference
	UPROPERTY()
	TObjectPtr<UDailyRewardCardViewModel> ViewModel;

	// Current card data
	int32 CurrentDayNumber = 0;
	FDailyReward CurrentRewardData;

	// Binding state tracking
	bool bEventsBound = false;

	// Delegate handles for MVVM field change notifications
	FDelegateHandle DayNumberChangedHandle;
	FDelegateHandle RewardDataChangedHandle;

	// Swap animation state
	bool bIsSwapping = false;
	bool bHasPendingReward = false;
	FDailyReward PendingRewardData;
	int32 PendingDayNumber = 0;
	

	// Event handlers
	UFUNCTION()
	void OnClaimButtonClicked();

	// ViewModel event handlers
	UFUNCTION()
	void OnViewModelPropertyChanged();

	// Update methods
	void UpdateVisuals();
	
	// Manual data setting (private - should only be used by ViewModel)
	void SetCardData(int32 DayNumber, FDailyReward RewardData);
	void UpdateGlowEffect();
	void UpdateClaimButton();

	// Visual state helpers
	void SetCardStateVisual(ERewardCardState State);
	void SetRewardTypeColor(ERewardType RewardType);
	
	// Helper methods
	void BindToViewModel();
	void UnbindFromViewModel();
	
	// Animation methods
	void PlaySwapAnimation();
	
	// Animation callbacks
	void OnRevealAnimationComplete();
	void OnClaimAnimationComplete();
	void OnSwapAnimationComplete();

	UFUNCTION()
	void OnCardAnimationStart(int32 DayNumber);
};
