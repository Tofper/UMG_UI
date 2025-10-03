#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UMG_UI/Core/Types/DailyRewardsTypes.h"
#include "WPlayerWallet.generated.h"

class UPlayerWalletViewModel;
class UTextBlock;
class UImage;
class UHorizontalBox;
class UWidgetAnimation;

/**
 * Player wallet widget displaying current currency balances
 * Binds to PlayerWalletViewModel for animated balance updates
 */
UCLASS(BlueprintType, Blueprintable)
class UMG_UI_API UWPlayerWallet : public UUserWidget
{
	GENERATED_BODY()

public:
	UWPlayerWallet(const FObjectInitializer& ObjectInitializer);

	// ViewModel binding
	UFUNCTION(BlueprintCallable, Category = "Wallet")
	void SetViewModel(UPlayerWalletViewModel* InViewModel);

	UFUNCTION(BlueprintPure, Category = "Wallet")
	UPlayerWalletViewModel* GetViewModel() const { return ViewModel; }

	// Manual data setting (for cases where ViewModel isn't used)
	UFUNCTION(BlueprintCallable, Category = "Wallet")
	void SetWalletData(const FWalletData& WalletData);

	// Animation control
	UFUNCTION(BlueprintCallable, Category = "Wallet")
	void PlayBalanceChangeAnimation(ERewardType RewardType);

	UFUNCTION(BlueprintCallable, Category = "Wallet")
	void UpdateDisplay();

	UFUNCTION(BlueprintPure, Category = "Wallet")
	bool GetUseMVVMBinding() const { return bUseMVVMBinding; }

	// MVVM binding setup
	void SetupMVVMBindings();

	// MVVM field change callbacks
	UFUNCTION()
	void OnCoinsTextChanged();

	UFUNCTION()
	void OnGemsTextChanged();

	UFUNCTION()
	void OnTokensTextChanged();

	UFUNCTION()
	void OnExperienceTextChanged();

protected:
	// Native overrides
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativePreConstruct() override;
	
	// Widget lifecycle
	void InitializeWidget();
	void ShutdownWidget();
	

	// Widget components (set in Blueprint)
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UHorizontalBox> WalletContainer;

	// Coins
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UTextBlock> CoinsIcon;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UTextBlock> CoinsText;

	// Gems
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UTextBlock> GemsIcon;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UTextBlock> GemsText;

	// Tokens
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UTextBlock> TokensIcon;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UTextBlock> TokensText;

	// Experience
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UTextBlock> ExperienceIcon;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UTextBlock> ExperienceText;

	// Animations (set in Blueprint)
	UPROPERTY(BlueprintReadOnly, Transient, meta = (BindWidgetAnim), Category = "Animations")
	TObjectPtr<UWidgetAnimation> CoinsChangeAnimation;

	UPROPERTY(BlueprintReadOnly, Transient, meta = (BindWidgetAnim), Category = "Animations")
	TObjectPtr<UWidgetAnimation> GemsChangeAnimation;

	UPROPERTY(BlueprintReadOnly, Transient, meta = (BindWidgetAnim), Category = "Animations")
	TObjectPtr<UWidgetAnimation> TokensChangeAnimation;

	UPROPERTY(BlueprintReadOnly, Transient, meta = (BindWidgetAnim), Category = "Animations")
	TObjectPtr<UWidgetAnimation> ExperienceChangeAnimation;

	UPROPERTY(BlueprintReadOnly, Transient, meta = (BindWidgetAnim), Category = "Animations")
	TObjectPtr<UWidgetAnimation> WalletPulseAnimation;

private:
	// ViewModel reference
	UPROPERTY()
	TObjectPtr<UPlayerWalletViewModel> ViewModel;

	// Current wallet data
	FWalletData CurrentWalletData;

	// MVVM/Delegate binding mode
	bool bUseMVVMBinding = true;

	// Delegate handles for MVVM field change notifications
	FDelegateHandle CoinsTextChangedHandle;
	FDelegateHandle GemsTextChangedHandle;
	FDelegateHandle TokensTextChangedHandle;
	FDelegateHandle ExperienceTextChangedHandle;

	// ViewModel event handlers
	UFUNCTION()
	void OnViewModelPropertyChanged();

	UFUNCTION()
	void OnWalletValueChanged(ERewardType RewardType, float NewValue);

	// Update methods
	void UpdateDisplay(ERewardType RewardType);
	void UpdateAllDisplays();

	// Helper methods
	void BindToViewModel();
	void UnbindFromViewModel();
	void StopAllAnimations();
	void ClearAllAnimationDelegates();
	void SetupCurrencyColors();
	void SwitchBindingMode();
	UTextBlock* GetTextBlockForRewardType(ERewardType RewardType) const;
	UWidgetAnimation* GetAnimationForRewardType(ERewardType RewardType) const;
	
	// Text formatting
	FText FormatCurrencyValue(int32 Value) const;
	FText FormatAnimatedValue(float AnimatedValue) const;
};
