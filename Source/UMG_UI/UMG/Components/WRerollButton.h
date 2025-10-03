#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WRerollButton.generated.h"

class UButton;
class UTextBlock;
class UImage;
class UWidgetAnimation;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRerollClicked);

/**
 * Reroll button component for daily rewards system
 * Handles reroll functionality with visual feedback and state management
 */
UCLASS(BlueprintType, Blueprintable)
class UMG_UI_API UWRerollButton : public UUserWidget
{
	GENERATED_BODY()

public:
	UWRerollButton(const FObjectInitializer& ObjectInitializer);

	// Reroll state management
	UFUNCTION(BlueprintCallable, Category = "Reroll")
	void SetRerollCount(int32 CurrentRerolls, int32 MaxRerolls);

	virtual void SetIsEnabled(bool bInEnabled) override;
	
	UFUNCTION(BlueprintPure, Category = "Reroll")
	bool IsRerollAvailable() const { return CurrentRerollCount < MaxRerollCount && bIsButtonEnabled; }

	UFUNCTION(BlueprintPure, Category = "Reroll")
	int32 GetCurrentRerollCount() const { return CurrentRerollCount; }

	UFUNCTION(BlueprintPure, Category = "Reroll")
	int32 GetMaxRerollCount() const { return MaxRerollCount; }

	// Animation control
	UFUNCTION(BlueprintCallable, Category = "Reroll")
	void PlayRerollAnimation();

	UFUNCTION(BlueprintCallable, Category = "Reroll")
	void PlayDisabledAnimation();

	UFUNCTION(BlueprintCallable, Category = "Reroll")
	void PlayHoverAnimation();

	// Events
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnRerollClicked OnRerollClicked;

protected:
	// Native overrides
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void OnAnimationFinishedPlaying(UUMGSequencePlayer& Player) override;
	
	// Widget lifecycle
	void InitializeWidget();
	void ShutdownWidget();
	

	// Widget components (set in Blueprint)
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UButton> RerollButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UTextBlock> RerollCountText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UTextBlock> RerollButtonText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UTextBlock> RerollIcon;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UImage> ButtonBackground;

	// Animations (set in Blueprint)
	UPROPERTY(BlueprintReadOnly, Transient, meta = (BindWidgetAnim), Category = "Animations")
	TObjectPtr<UWidgetAnimation> RerollAnimation;

	UPROPERTY(BlueprintReadOnly, Transient, meta = (BindWidgetAnim), Category = "Animations")
	TObjectPtr<UWidgetAnimation> DisabledAnimation;

	UPROPERTY(BlueprintReadOnly, Transient, meta = (BindWidgetAnim), Category = "Animations")
	TObjectPtr<UWidgetAnimation> HoverAnimation;

	UPROPERTY(BlueprintReadOnly, Transient, meta = (BindWidgetAnim), Category = "Animations")
	TObjectPtr<UWidgetAnimation> PressAnimation;

	UPROPERTY(BlueprintReadOnly, Transient, meta = (BindWidgetAnim), Category = "Animations")
	TObjectPtr<UWidgetAnimation> PulseAnimation;

private:
	// State variables
	int32 CurrentRerollCount;
	int32 MaxRerollCount;
	bool bIsButtonEnabled;
	bool bIsAnimating;
	

	// Button event handlers
	UFUNCTION()
	void OnButtonClicked();

	UFUNCTION()
	void OnButtonHovered();

	UFUNCTION()
	void OnButtonUnhovered();

	// Update methods
	void UpdateRerollCountDisplay();
	void UpdateButtonVisuals();

	// Helper methods
	void BindButtonEvents();
	void UnbindButtonEvents();
	FText GetRerollCountText() const;
	FText GetButtonText() const;
	FLinearColor GetButtonColor() const;
	FLinearColor GetTextColor() const;

	// Animation callbacks
	UFUNCTION()
	void OnRerollAnimationFinished();
};
