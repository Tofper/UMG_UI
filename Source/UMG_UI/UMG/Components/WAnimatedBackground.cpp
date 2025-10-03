#include "WAnimatedBackground.h"
#include "Components/Image.h"
#include "Animation/WidgetAnimation.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Math/UnrealMathUtility.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"

UWAnimatedBackground::UWAnimatedBackground(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, bIsAnimating(false)
	, CurrentAnimationTime(0.0f)
	, CurrentColorIndex(0)
	, NextColorIndex(1)
	, ColorTransitionProgress(0.0f)
{
	// Initialize default color array
	InitializeColorArray();
}

void UWAnimatedBackground::StartBackgroundAnimation()
{
	if (bIsAnimating)
	{
		return;
	}

	if (ColorArray.Num() < 2)
	{
		DAILY_REWARDS_LOG_WIDGET(TEXT("Cannot start animation - need at least 2 colors in ColorArray (current: %d)"), ColorArray.Num());
		return;
	}

	bIsAnimating = true;
	CurrentAnimationTime = 0.0f;
	CurrentColorIndex = 0;
	NextColorIndex = 1;
	ColorTransitionProgress = 0.0f;

	// Start timer-based updates for better performance
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			AnimationTimerHandle,
			this,
			&UWAnimatedBackground::UpdateAnimations,
			AnimationUpdateInterval,
			true
		);
	}
	else
	{
		DAILY_REWARDS_LOG_CRITICAL(TEXT("Failed to get World for timer setup"));
	}

	// Set initial material parameters
	UpdateMaterialParameters();
}

void UWAnimatedBackground::StopBackgroundAnimation()
{
	if (!bIsAnimating)
	{
		return;
	}

	bIsAnimating = false;

	// Stop timer-based updates
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AnimationTimerHandle);
	}
	else
	{
		DAILY_REWARDS_LOG_WIDGET(TEXT("Failed to get World for timer cleanup"));
	}
}

void UWAnimatedBackground::InitializeWidget()
{
	if (bAutoStartAnimation && ColorArray.Num() >= 2)
	{
		StartBackgroundAnimation();
	}
	else if (bAutoStartAnimation)
	{
		DAILY_REWARDS_LOG_WIDGET(TEXT("Auto-start animation enabled but insufficient colors (%d), skipping start"), ColorArray.Num());
	}
}

void UWAnimatedBackground::ShutdownWidget()
{
	StopBackgroundAnimation();
}

void UWAnimatedBackground::NativeConstruct()
{
	Super::NativeConstruct();
	
	// Ensure required components are present
	if (!BaseGradient)
	{
		DAILY_REWARDS_LOG_CRITICAL(TEXT("Missing BaseGradient in WAnimatedBackground widget"));
	}

	InitializeWidget();
}

void UWAnimatedBackground::NativePreConstruct()
{
	Super::NativePreConstruct();
	
	// Set preview colors in design time
	if (ColorArray.Num() >= 2)
	{
		UpdateMaterialParameters();
	}
}

void UWAnimatedBackground::NativeDestruct()
{
	ShutdownWidget();
	Super::NativeDestruct();
}

void UWAnimatedBackground::UpdateAnimations()
{
	if (bIsAnimating)
	{
		CurrentAnimationTime += AnimationUpdateInterval;
		UpdateColorAnimation();
	}
}

void UWAnimatedBackground::UpdateColorAnimation()
{
	if (ColorArray.Num() < 2)
	{
		return;
	}

	// Update transition progress
	ColorTransitionProgress += AnimationUpdateInterval / TimeToNextColor;

	// Check if we need to move to the next color
	if (ColorTransitionProgress >= 1.0f)
	{
		ColorTransitionProgress = 0.0f;
		CurrentColorIndex = NextColorIndex;
		NextColorIndex = (NextColorIndex + 1) % ColorArray.Num();
	}

	// Always update material parameters for smooth interpolation
	UpdateMaterialParameters();
}

void UWAnimatedBackground::InitializeColorArray()
{
	// Only initialize with default colors if the array is empty
	if (ColorArray.Num() == 0)
	{
		// Provide sensible defaults that can be overridden in the editor
		ColorArray.Add(FLinearColor(0.05f, 0.1f, 0.2f, 1.0f));    // Dark blue
		ColorArray.Add(FLinearColor(0.1f, 0.05f, 0.25f, 1.0f));   // Dark purple
		ColorArray.Add(FLinearColor(0.15f, 0.1f, 0.3f, 1.0f));    // Dark blue-purple
		ColorArray.Add(FLinearColor(0.1f, 0.15f, 0.2f, 1.0f));    // Dark blue-green
		
		DAILY_REWARDS_LOG_WIDGET(TEXT("Initialized ColorArray with default colors - configure in editor for customization"));
	}
	else
	{
		DAILY_REWARDS_LOG_WIDGET(TEXT("Using ColorArray configured in editor (%d colors)"), ColorArray.Num());
	}
}

void UWAnimatedBackground::UpdateMaterialParameters()
{
	if (!BaseGradient || ColorArray.Num() < 2)
	{
		return;
	}

	// Get the current, next, and after-next colors for dual interpolation
	FLinearColor CurrentColor = ColorArray[CurrentColorIndex];
	FLinearColor NextColor = ColorArray[NextColorIndex];
	int32 AfterNextIndex = (NextColorIndex + 1) % ColorArray.Num();
	FLinearColor AfterNextColor = ColorArray[AfterNextIndex];

	// Interpolate both colors for smooth dual transition
	FLinearColor InterpolatedColor1 = InterpolateColor(CurrentColor, NextColor, ColorTransitionProgress);
	FLinearColor InterpolatedColor2 = InterpolateColor(NextColor, AfterNextColor, ColorTransitionProgress);

	// Try to get the material instance dynamic
	if (UMaterialInstanceDynamic* MaterialInstance = BaseGradient->GetDynamicMaterial())
	{
		// Set both interpolated colors - both Color1 and Color2 are smoothly transitioning
		MaterialInstance->SetVectorParameterValue(TEXT("Color1"), InterpolatedColor1);
		MaterialInstance->SetVectorParameterValue(TEXT("Color2"), InterpolatedColor2);
	}
	else
	{
		// Fallback: blend both interpolated colors for a combined effect
		FLinearColor CombinedColor = InterpolateColor(InterpolatedColor1, InterpolatedColor2, 0.5f);
		BaseGradient->SetColorAndOpacity(CombinedColor);
	}
}

FLinearColor UWAnimatedBackground::InterpolateColor(const FLinearColor& ColorA, const FLinearColor& ColorB, float Alpha) const
{
	Alpha = FMath::Clamp(Alpha, 0.0f, 1.0f);
	return FLinearColor(
		FMath::Lerp(ColorA.R, ColorB.R, Alpha),
		FMath::Lerp(ColorA.G, ColorB.G, Alpha),
		FMath::Lerp(ColorA.B, ColorB.B, Alpha),
		FMath::Lerp(ColorA.A, ColorB.A, Alpha)
	);
}

