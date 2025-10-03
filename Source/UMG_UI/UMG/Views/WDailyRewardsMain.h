#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UMG_UI/Core/Types/DailyRewardsTypes.h"
#include "Components/HorizontalBox.h"
#include "Components/VerticalBox.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Animation/WidgetAnimation.h"
#include "Engine/Engine.h"
#include "WDailyRewardsMain.generated.h"


class UDailyRewardsViewModel;
class UWPlayerWallet;
class UWDailyRewardCard;
class UWRerollButton;
class UWAnimatedBackground;
class UHorizontalBox;
class UVerticalBox;
class UTextBlock;
class UButton;
class UWidgetAnimation;
class UPanelWidget;

/**
 * Main daily rewards view widget
 * Serves as the container for the entire daily rewards screen
 * Coordinates all child widgets and binds to DailyRewardsViewModel
 */
UCLASS(BlueprintType, Blueprintable)
class UMG_UI_API UWDailyRewardsMain : public UUserWidget
{
	GENERATED_BODY()

public:
	UWDailyRewardsMain(const FObjectInitializer& ObjectInitializer);

	// ViewModel binding
	UFUNCTION(BlueprintCallable, Category = "Daily Rewards")
	void SetViewModel(UDailyRewardsViewModel* InViewModel);

	UFUNCTION(BlueprintPure, Category = "Daily Rewards")
	UDailyRewardsViewModel* GetViewModel() const { return ViewModel; }


	// UI Control
	UFUNCTION(BlueprintCallable, Category = "Daily Rewards")
	void PlayRerollSequence();

	// Widget lifecycle
	UFUNCTION(BlueprintCallable, Category = "Widget")
	void InitializeWidget();
	
	UFUNCTION(BlueprintCallable, Category = "Widget")
	void ShutdownWidget();

protected:
	// Native overrides
	virtual void NativeConstruct() override;
	virtual void NativePreConstruct() override;
	virtual void NativeDestruct() override;
	virtual void OnAnimationFinishedPlaying(UUMGSequencePlayer& Player) override;
	void OnAnimationFinished(UWidgetAnimation* Animation);

	// Main container components (set in Blueprint)
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UVerticalBox> MainContainer;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UWAnimatedBackground> AnimatedBackground;

	// Header section
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UWPlayerWallet> PlayerWallet;

	// Rewards section
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UHorizontalBox> RewardCardsContainer;

	// Controls section
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UWRerollButton> RerollButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UButton> CloseButton;

	// Animations (set in Blueprint)
	UPROPERTY(BlueprintReadOnly, Transient, meta = (BindWidgetAnim), Category = "Animations")
	TObjectPtr<UWidgetAnimation> RerollAnimation;

	UPROPERTY(BlueprintReadOnly, Transient, meta = (BindWidgetAnim), Category = "Animations")
	TObjectPtr<UWidgetAnimation> CardsRevealAnimation;

	// Card widget class for spawning
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Daily Rewards")
	TSubclassOf<UWDailyRewardCard> RewardCardClass;

private:
	// ViewModel reference
	UPROPERTY()
	TObjectPtr<UDailyRewardsViewModel> ViewModel;

	// Child reward card widgets
	UPROPERTY()
	TArray<TObjectPtr<UWDailyRewardCard>> RewardCardWidgets;

	// State tracking
	bool bIsVisible;
	bool bButtonEventsBound = false;
	bool bIsAnimating;

	// ViewModel event handlers
	UFUNCTION()
	void OnViewModelPropertyChanged();
	
	UFUNCTION()
	void OnRerollStarted();
	
	UFUNCTION()
	void OnRerollDataUpdated();

	UFUNCTION()
	void OnRerollCountChanged(int32 CurrentRerolls, int32 MaxRerolls);

	UFUNCTION()
	void OnRewardClaimStateChanged(int32 Day, ERewardCardState NewState);

	// Button event handlers
	UFUNCTION()
	void OnRerollButtonClicked();

	UFUNCTION()
	void OnCloseButtonClicked();

	// Widget management
	void CreateRewardCardWidgets();
	void UpdateRewardCardWidgets();
	void RefreshRewardCardWidgets(bool bForceRecreate = false);
	void ClearRewardCardWidgets();
	UWDailyRewardCard* CreateRewardCard(int32 DayNumber);

	// ViewModel binding
	void BindToViewModel();
	void UnbindFromViewModel();

	// Update methods
	void UpdateRerollButton();
	void UpdatePlayerWallet();
	void UpdateTitle();

	// Animation callbacks
	UFUNCTION()
	void OnShowAnimationFinished();

	UFUNCTION()
	void OnHideAnimationFinished();

	UFUNCTION()
	void OnRerollAnimationFinished();

	UFUNCTION()
	void OnRerollComplete();

	UFUNCTION()
	void OnCardsRevealAnimationFinished();

	// Helper methods
	void SetupDefaultValues();
	int32 GetTotalDays() const;
};
