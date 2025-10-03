#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"
#include "WAnimatedBackground.generated.h"

class UImage;
class UCanvasPanel;
class UWidgetAnimation;

/**
 * Animated background component for daily rewards system
 * Provides dynamic visual effects including gradients, particles, and movement
 */
UCLASS(BlueprintType, Blueprintable)
class UMG_UI_API UWAnimatedBackground : public UUserWidget
{
	GENERATED_BODY()

public:
	UWAnimatedBackground(const FObjectInitializer& ObjectInitializer);

	// Animation control
	UFUNCTION(BlueprintCallable, Category = "Background")
	void StartBackgroundAnimation();

	UFUNCTION(BlueprintCallable, Category = "Background")
	void StopBackgroundAnimation();

protected:
	// Native overrides
	virtual void NativeConstruct() override;
	virtual void NativePreConstruct() override;
	virtual void NativeDestruct() override;
	
	// Widget lifecycle
	void InitializeWidget();
	void ShutdownWidget();
	

	// Background layer with material
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Components")
	TObjectPtr<UImage> BaseGradient;

	// Color animation properties
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Color Animation")
	TArray<FLinearColor> ColorArray;
	
	// Time in seconds to transition to next color
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Color Animation")
	float TimeToNextColor = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Color Animation")
	bool bAutoStartAnimation = true;

	// Performance settings
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Performance")
	float AnimationUpdateInterval = 0.033f; // 30 FPS

private:
	// State tracking
	bool bIsAnimating;
	float CurrentAnimationTime;
	int32 CurrentColorIndex;
	int32 NextColorIndex;
	float ColorTransitionProgress;

	// Timer handle for performance optimization
	FTimerHandle AnimationTimerHandle;

	// Animation methods
	void UpdateColorAnimation();
	void UpdateAnimations(); // Timer-based update method

	// Setup methods
	void InitializeColorArray();

	// Helper methods
	FLinearColor InterpolateColor(const FLinearColor& ColorA, const FLinearColor& ColorB, float Alpha) const;
	void UpdateMaterialParameters();
};
