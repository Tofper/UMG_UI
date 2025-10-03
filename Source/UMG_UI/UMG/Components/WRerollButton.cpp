#include "WRerollButton.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Animation/WidgetAnimation.h"
#include "Animation/UMGSequencePlayer.h"
#include "Engine/Engine.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"

UWRerollButton::UWRerollButton(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, CurrentRerollCount(0)
	, MaxRerollCount(3)
	, bIsButtonEnabled(true)
	, bIsAnimating(false)
{
}

void UWRerollButton::SetRerollCount(int32 CurrentRerolls, int32 MaxRerolls)
{
	CurrentRerollCount = FMath::Clamp(CurrentRerolls, 0, MaxRerolls);
	MaxRerollCount = FMath::Max(MaxRerolls, 1);

	UpdateRerollCountDisplay();
	UpdateButtonVisuals();

}

void UWRerollButton::SetIsEnabled(bool bInIsEnabled)
{
	// Update local state
	bIsButtonEnabled = bInIsEnabled;

	// Update the actual button component's enabled state and visuals in one place
	if (RerollButton)
	{
		RerollButton->SetIsEnabled(bInIsEnabled);
		UpdateButtonVisuals(); // Single call to update all visual properties
	}

	// Call parent implementation after updating our state
	Super::SetIsEnabled(bInIsEnabled);

	if (!bInIsEnabled)
	{
		PlayDisabledAnimation();
	}
}

void UWRerollButton::PlayRerollAnimation()
{
	if (RerollAnimation && !bIsAnimating)
	{
		bIsAnimating = true;
		PlayAnimation(RerollAnimation);
	}
}

void UWRerollButton::PlayDisabledAnimation()
{
	if (DisabledAnimation)
	{
		PlayAnimation(DisabledAnimation);
	}
}

void UWRerollButton::PlayHoverAnimation()
{
	if (HoverAnimation && IsRerollAvailable())
	{
		PlayAnimation(HoverAnimation);
	}
}

void UWRerollButton::InitializeWidget()
{
	BindButtonEvents();	
	UpdateRerollCountDisplay();
	UpdateButtonVisuals();
}

void UWRerollButton::ShutdownWidget()
{
	UnbindButtonEvents();
}

void UWRerollButton::NativeConstruct()
{
	Super::NativeConstruct();
	
	// Ensure button component is valid
	if (!RerollButton)
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("Missing RerollButton component in WRerollButton widget"));
	}

	InitializeWidget();
}

void UWRerollButton::NativeDestruct()
{
	ShutdownWidget();
	Super::NativeDestruct();
}

void UWRerollButton::OnAnimationFinishedPlaying(UUMGSequencePlayer& Player)
{
	Super::OnAnimationFinishedPlaying(Player);
	
	const UWidgetAnimation* Animation = Player.GetAnimation();
	if (Animation == RerollAnimation)
	{
		OnRerollAnimationFinished();
	}
}


void UWRerollButton::OnButtonClicked()
{
	// Play press animation
	if (PressAnimation)
	{
		PlayAnimation(PressAnimation);
	}

	PlayRerollAnimation();

	// Broadcast the click event - ViewModel will handle the reroll count update
	OnRerollClicked.Broadcast();

}

void UWRerollButton::OnButtonHovered()
{
	PlayHoverAnimation();
	
	// Start pulse animation for available rerolls
	if (PulseAnimation)
	{
		PlayAnimation(PulseAnimation, 0.0f, 0, EUMGSequencePlayMode::PingPong);
	}
}

void UWRerollButton::OnButtonUnhovered()
{
	// Stop hover animations
	if (HoverAnimation)
	{
		StopAnimation(HoverAnimation);
	}

	if (PulseAnimation)
	{
		StopAnimation(PulseAnimation);
	}
}

void UWRerollButton::UpdateRerollCountDisplay()
{
	if (RerollCountText)
	{
		RerollCountText->SetText(GetRerollCountText());
	}
}


void UWRerollButton::UpdateButtonVisuals()
{
	bool bAvailable = IsRerollAvailable();

	// Update button text
	if (RerollButtonText)
	{
		RerollButtonText->SetText(GetButtonText());
		RerollButtonText->SetColorAndOpacity(GetTextColor());
	}

	// Update button background color
	if (ButtonBackground)
	{
		ButtonBackground->SetColorAndOpacity(GetButtonColor());
	}

	// Update icon color
	if (RerollIcon)
	{
		FLinearColor IconColor = bAvailable ? FLinearColor::White : FLinearColor(0.5f, 0.5f, 0.5f, 1.0f);
		RerollIcon->SetColorAndOpacity(IconColor);
	}

	// Update overall opacity
	float TargetOpacity = bAvailable ? 1.0f : 0.6f;
	SetRenderOpacity(TargetOpacity);
	
}

void UWRerollButton::BindButtonEvents()
{
	if (!RerollButton)
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("RerollButton is null"));
		return;
	}

	// Unbind existing events first to prevent multiple bindings
	UnbindButtonEvents();

	// Bind events using the existing handler functions
	RerollButton->OnClicked.AddDynamic(this, &UWRerollButton::OnButtonClicked);
	RerollButton->OnHovered.AddDynamic(this, &UWRerollButton::OnButtonHovered);
	RerollButton->OnUnhovered.AddDynamic(this, &UWRerollButton::OnButtonUnhovered);

	DAILY_REWARDS_LOG_VERBOSE(TEXT("Button events bound"));
}

void UWRerollButton::UnbindButtonEvents()
{
	if (RerollButton)
	{
		RerollButton->OnClicked.RemoveAll(this);
		RerollButton->OnHovered.RemoveAll(this);
		RerollButton->OnUnhovered.RemoveAll(this);
	}
}

FText UWRerollButton::GetRerollCountText() const
{
	return FText::Format(FText::FromString(TEXT("{0}/{1}")), CurrentRerollCount, MaxRerollCount);
}

FText UWRerollButton::GetButtonText() const
{
	if (CurrentRerollCount >= MaxRerollCount)
	{
		return FText::FromString(TEXT("MAX REROLLS"));
	}
	else if (!bIsButtonEnabled)
	{
		return FText::FromString(TEXT("DISABLED"));
	}
	else
	{
		return FText::FromString(TEXT("REROLL"));
	}
}

FLinearColor UWRerollButton::GetButtonColor() const
{
	if (!IsRerollAvailable())
	{
		// Disabled/max rerolls - gray
		return FLinearColor(0.3f, 0.3f, 0.3f, 1.0f);
	}
	else
	{
		// Available - blue/cyan theme
		return FLinearColor(0.2f, 0.6f, 1.0f, 1.0f);
	}
}

FLinearColor UWRerollButton::GetTextColor() const
{
	if (!IsRerollAvailable())
	{
		// Disabled text - light gray
		return FLinearColor(0.6f, 0.6f, 0.6f, 1.0f);
	}
	else
	{
		// Available text - white
		return FLinearColor::White;
	}
}

void UWRerollButton::OnRerollAnimationFinished()
{	
	bIsAnimating = false;	
	// Update button state after animation
	UpdateButtonVisuals();
}

