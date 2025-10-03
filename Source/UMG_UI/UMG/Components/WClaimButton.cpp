#include "WClaimButton.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"
#include "UMG_UI/Core/Helpers/DailyRewardsHelperLibrary.h"
#include "Engine/Engine.h"

UWClaimButton::UWClaimButton(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, bIsClaimable(true)
	, bIsEnabled(true)
	, bIsAnimating(false)
	, CurrentRewardType(ERewardType::Coins)
{
}

void UWClaimButton::SetClaimable(bool bInIsClaimable)
{
	if (bIsClaimable == bInIsClaimable)
	{
		return;
	}

	bIsClaimable = bInIsClaimable;
	UpdateButtonState();

}

void UWClaimButton::SetRewardType(ERewardType RewardType)
{
	if (CurrentRewardType == RewardType)
	{
		return;
	}

	CurrentRewardType = RewardType;
	UpdateButtonColors();

}

void UWClaimButton::SetButtonText(const FText& Text)
{
	if (ButtonText)
	{
		ButtonText->SetText(Text);
	}
}

void UWClaimButton::SetButtonEnabled(bool bEnabled)
{
	if (bIsEnabled == bEnabled)
	{
		return;
	}

	bIsEnabled = bEnabled;
	UpdateButtonState();

}

void UWClaimButton::PlayClaimAnimation()
{
	if (ClaimAnimation && !bIsAnimating)
	{
		bIsAnimating = true;
		PlayAnimation(ClaimAnimation);
	}
}

void UWClaimButton::PlayHoverAnimation()
{
	if (HoverAnimation && IsClaimable() && bIsEnabled)
	{
		PlayAnimation(HoverAnimation);
	}
}

void UWClaimButton::PlayPressAnimation()
{
	if (PressAnimation && IsClaimable() && bIsEnabled)
	{
		PlayAnimation(PressAnimation);
	}
}

void UWClaimButton::InitializeWidget()
{
	BindButtonEvents();
	UpdateButtonVisuals();
	UpdateButtonState();
}

void UWClaimButton::ShutdownWidget()
{
	UnbindButtonEvents();
}

void UWClaimButton::NativeConstruct()
{
	Super::NativeConstruct();
	
	// Ensure button component is valid
	if (!ClaimButton)
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("Missing ClaimButton component in WClaimButton widget"));
	}

	InitializeWidget();
}

void UWClaimButton::NativePreConstruct()
{
	Super::NativePreConstruct();
	
	// Set preview data in design time
	SetClaimable(true);
	SetRewardType(ERewardType::Coins);
	SetButtonText(GetDefaultButtonText());
}

void UWClaimButton::NativeDestruct()
{
	ShutdownWidget();
	Super::NativeDestruct();
}

void UWClaimButton::OnAnimationFinished(UWidgetAnimation* Animation)
{
	if (Animation == ClaimAnimation)
	{
		bIsAnimating = false;
	}
	else if (Animation == SuccessAnimation)
	{
		bIsAnimating = false;
	}
}

void UWClaimButton::OnButtonClicked()
{
	if (!IsClaimable() || !bIsEnabled || bIsAnimating)
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("Claim button clicked but not available or animating"));
		return;
	}

	// Play claim animation
	PlayClaimAnimation();

	// Broadcast the click event
	OnClaimClicked.Broadcast();

}

void UWClaimButton::OnButtonHovered()
{
	if (IsClaimable() && bIsEnabled && !bIsAnimating)
	{
		PlayHoverAnimation();
		
		// Start pulse animation for visual feedback
		if (PulseAnimation)
		{
			PlayAnimation(PulseAnimation, 0.0f, 0, EUMGSequencePlayMode::PingPong);
		}
	}
}

void UWClaimButton::OnButtonUnhovered()
{
	// Play hover animation in reverse
	if (HoverAnimation)
	{
		PlayAnimation(HoverAnimation, 0.0f, 1, EUMGSequencePlayMode::Reverse);
	}

	// Stop pulse animation
	if (PulseAnimation)
	{
		StopAnimation(PulseAnimation);
	}
}

void UWClaimButton::OnButtonPressed()
{
	if (IsClaimable() && bIsEnabled)
	{
		PlayPressAnimation();
	}
}

void UWClaimButton::UpdateButtonVisuals()
{
	UpdateButtonColors();
	UpdateButtonState();

	// Update button text if not manually set
	if (ButtonText && ButtonText->GetText().IsEmpty())
	{
		ButtonText->SetText(GetDefaultButtonText());
	}
}

void UWClaimButton::UpdateButtonColors()
{
	FLinearColor ButtonColor = GetButtonColor();
	FLinearColor TextColor = GetTextColor();
	FLinearColor GlowColor = GetGlowColor();
	
	// Update button background color
	if (ButtonBackground)
	{
		ButtonBackground->SetColorAndOpacity(ButtonColor);
	}
	
	// Update text color
	if (ButtonText)
	{
		ButtonText->SetColorAndOpacity(TextColor);
	}
	
	// Update icon color (if present)
	if (ButtonIcon)
	{
		ButtonIcon->SetColorAndOpacity(TextColor);
	}
	
	// Update glow effect
	if (GlowEffect)
	{
		GlowEffect->SetColorAndOpacity(GlowColor);
		GlowEffect->SetVisibility(IsClaimable() && bIsEnabled ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
	}
}

void UWClaimButton::UpdateButtonState()
{
	bool bShouldBeEnabled = IsClaimable() && bIsEnabled;

	if (ClaimButton)
	{
		ClaimButton->SetIsEnabled(bShouldBeEnabled);
	}
}

void UWClaimButton::BindButtonEvents()
{
	// Always unbind first to prevent duplicate bindings
	UnbindButtonEvents();
	
	if (ClaimButton)
	{
		ClaimButton->OnClicked.AddDynamic(this, &UWClaimButton::OnButtonClicked);
		ClaimButton->OnHovered.AddDynamic(this, &UWClaimButton::OnButtonHovered);
		ClaimButton->OnUnhovered.AddDynamic(this, &UWClaimButton::OnButtonUnhovered);
		ClaimButton->OnPressed.AddDynamic(this, &UWClaimButton::OnButtonPressed);		
	}
	else
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("ClaimButton is null, cannot bind events"));
	}
}

void UWClaimButton::UnbindButtonEvents()
{
	if (ClaimButton)
	{
		ClaimButton->OnClicked.RemoveDynamic(this, &UWClaimButton::OnButtonClicked);
		ClaimButton->OnHovered.RemoveDynamic(this, &UWClaimButton::OnButtonHovered);
		ClaimButton->OnUnhovered.RemoveDynamic(this, &UWClaimButton::OnButtonUnhovered);
		ClaimButton->OnPressed.RemoveDynamic(this, &UWClaimButton::OnButtonPressed);		
	}
}

FText UWClaimButton::GetDefaultButtonText() const
{
	if (!IsClaimable())
	{
		return FText::FromString(TEXT("CLAIMED"));
	}
	if (!bIsEnabled)
	{
		return FText::FromString(TEXT("LOCKED"));
	}
	return FText::FromString(TEXT("CLAIM"));
}

FLinearColor UWClaimButton::GetButtonColor() const
{
	return UDailyRewardsHelperLibrary::GetButtonColor(CurrentRewardType, IsClaimable(), bIsEnabled);
}

FLinearColor UWClaimButton::GetTextColor() const
{
	return UDailyRewardsHelperLibrary::GetButtonTextColor(IsClaimable(), bIsEnabled);
}

FLinearColor UWClaimButton::GetGlowColor() const
{
	return UDailyRewardsHelperLibrary::GetButtonGlowColor(CurrentRewardType, IsClaimable(), bIsEnabled);
}

