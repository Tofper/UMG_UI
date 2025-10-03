#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UMG_UI/Core/Types/DailyRewardsTypes.h"
#include "WClaimButton.generated.h"

class UButton;
class UTextBlock;
class UImage;
class UWidgetAnimation;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnClaimClicked);

/**
 * Reusable claim button component for daily rewards
 * Provides visual feedback and state management for claim interactions
 */
UCLASS(BlueprintType, Blueprintable)
class UMG_UI_API UWClaimButton : public UUserWidget
{
	GENERATED_BODY()

public:
	UWClaimButton(const FObjectInitializer& ObjectInitializer);

	// State management
	UFUNCTION(BlueprintCallable, Category = "Claim")
	void SetClaimable(bool bIsClaimable);

	UFUNCTION(BlueprintCallable, Category = "Claim")
	void SetRewardType(ERewardType RewardType);

	UFUNCTION(BlueprintPure, Category = "Claim")
	bool IsClaimable() const { return bIsClaimable; }

	UFUNCTION(BlueprintPure, Category = "Claim")
	ERewardType GetRewardType() const { return CurrentRewardType; }

	// Visual control
	UFUNCTION(BlueprintCallable, Category = "Claim")
	void SetButtonText(const FText& Text);

	UFUNCTION(BlueprintCallable, Category = "Claim")
	void SetButtonEnabled(bool bEnabled);

	// Animation control
	UFUNCTION(BlueprintCallable, Category = "Claim")
	void PlayClaimAnimation();

	UFUNCTION(BlueprintCallable, Category = "Claim")
	void PlayHoverAnimation();

	UFUNCTION(BlueprintCallable, Category = "Claim")
	void PlayPressAnimation();

	// Events
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnClaimClicked OnClaimClicked;

protected:
	// Native overrides
	virtual void NativeConstruct() override;
	virtual void NativePreConstruct() override;
	virtual void NativeDestruct() override;
	void OnAnimationFinished(UWidgetAnimation* Animation);
	
	// Widget lifecycle
	void InitializeWidget();
	void ShutdownWidget();
	
	// Widget components (set in Blueprint)
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UButton> ClaimButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UTextBlock> ButtonText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UImage> ButtonBackground;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UImage> ButtonIcon;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UImage> GlowEffect;

	// Animations (set in Blueprint)
	UPROPERTY(BlueprintReadOnly, Transient, meta = (BindWidgetAnim), Category = "Animations")
	TObjectPtr<UWidgetAnimation> ClaimAnimation;

	UPROPERTY(BlueprintReadOnly, Transient, meta = (BindWidgetAnim), Category = "Animations")
	TObjectPtr<UWidgetAnimation> HoverAnimation;

	UPROPERTY(BlueprintReadOnly, Transient, meta = (BindWidgetAnim), Category = "Animations")
	TObjectPtr<UWidgetAnimation> PressAnimation;

	UPROPERTY(BlueprintReadOnly, Transient, meta = (BindWidgetAnim), Category = "Animations")
	TObjectPtr<UWidgetAnimation> SuccessAnimation;

	UPROPERTY(BlueprintReadOnly, Transient, meta = (BindWidgetAnim), Category = "Animations")
	TObjectPtr<UWidgetAnimation> PulseAnimation;

private:
	// State variables
	bool bIsClaimable;
	bool bIsEnabled;
	bool bIsAnimating;
	ERewardType CurrentRewardType;

	// Button event handlers
	UFUNCTION()
	void OnButtonClicked();

	UFUNCTION()
	void OnButtonHovered();

	UFUNCTION()
	void OnButtonUnhovered();

	UFUNCTION()
	void OnButtonPressed();

	// Update methods
	void UpdateButtonVisuals();
	void UpdateButtonColors();
	void UpdateButtonState();

	// Helper methods
	void BindButtonEvents();
	void UnbindButtonEvents();
	FText GetDefaultButtonText() const;
	FLinearColor GetButtonColor() const;
	FLinearColor GetTextColor() const;
	FLinearColor GetGlowColor() const;
};
