#include "WDailyRewardCard.h"
#include "UMG_UI/ViewModels/Card/DailyRewardCardViewModel.h"
#include "UMG_UI/UMG/Components/WClaimButton.h"
#include "UMG_UI/Core/Helpers/DailyRewardsHelperLibrary.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/Border.h"
#include "Animation/WidgetAnimation.h"
#include "Animation/UMGSequencePlayer.h"
#include "Engine/Engine.h"

UWDailyRewardCard::UWDailyRewardCard(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	CurrentDayNumber = 2;
	CurrentRewardData = FDailyReward();
}

void UWDailyRewardCard::SetViewModel(UDailyRewardCardViewModel* InViewModel)
{
	
	if (ViewModel)
	{
		UnbindFromViewModel();
	}

	ViewModel = InViewModel;

	if (ViewModel)
	{
		BindToViewModel();
		ViewModel->BindToWidget(this);
		
		// Update with current ViewModel data
		CurrentDayNumber = ViewModel->GetDayNumber();
		CurrentRewardData = ViewModel->GetRewardData();		
		
		UpdateVisualState();
	}
	else
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("CRITICAL - SetViewModel called with NULL ViewModel!"));
	}
}

void UWDailyRewardCard::SetCardData(int32 DayNumber, FDailyReward RewardData)
{
	
	CurrentDayNumber = DayNumber;
	CurrentRewardData = RewardData;
	UpdateVisualState();
}

void UWDailyRewardCard::PlayRevealAnimation()
{
	if (RevealAnimation)
	{
		PlayAnimation(RevealAnimation);
	}
}

void UWDailyRewardCard::PlayClaimAnimation()
{
	if (ClaimAnimation)
	{
		PlayAnimation(ClaimAnimation);
	}
}

void UWDailyRewardCard::PlayPulseAnimation()
{
	if (PulseAnimation && CurrentRewardData.State == ERewardCardState::Available)
	{
		PlayAnimation(PulseAnimation, 0.0f, 0); // Loop infinitely
	}
}

void UWDailyRewardCard::PlaySwapAnimation()
{
	if (SwapAnimation && !bIsSwapping)
	{
		bIsSwapping = true;
		
		PlayAnimation(SwapAnimation);
	}
	else if (bIsSwapping)
	{
	}
	else
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("SwapAnimation is NULL, cannot play swap animation"));
	}
}

void UWDailyRewardCard::UpdateVisualState()
{
	
	UpdateVisuals();
	
}

void UWDailyRewardCard::InitializeWidget()
{
	// Bind claim button events (only if not already bound)
	if (ClaimButton && !bEventsBound)
	{
		ClaimButton->OnClaimClicked.AddDynamic(this, &UWDailyRewardCard::OnClaimButtonClicked);
		bEventsBound = true;
	}
	
	// Animation delegates are now handled by OnAnimationFinishedPlaying override
	
	UpdateVisualState();
}

void UWDailyRewardCard::ShutdownWidget()
{
	// Unbind claim button events
	if (ClaimButton && bEventsBound)
	{
		ClaimButton->OnClaimClicked.RemoveDynamic(this, &UWDailyRewardCard::OnClaimButtonClicked);
		bEventsBound = false;
	}
	
	UnbindFromViewModel();
}

void UWDailyRewardCard::NativeConstruct()
{
	Super::NativeConstruct();
	InitializeWidget();
}

void UWDailyRewardCard::NativePreConstruct()
{
	Super::NativePreConstruct();
	
	if (false)
	{
		// Set default preview data in design time
		SetCardData(1, FDailyReward{ 1, ERewardType::Coins, 100, ERewardCardState::Available });
	}
}

void UWDailyRewardCard::NativeDestruct()
{
	ShutdownWidget();
	Super::NativeDestruct();
}

void UWDailyRewardCard::OnAnimationFinishedPlaying(UUMGSequencePlayer& Player)
{
	Super::OnAnimationFinishedPlaying(Player);
	
	const UWidgetAnimation* Animation = Player.GetAnimation();
	if (Animation == SwapAnimation)
	{
		OnSwapAnimationComplete();
	}
	else if (Animation == RevealAnimation)
	{
		OnRevealAnimationComplete();
	}
	else if (Animation == ClaimAnimation)
	{
		OnClaimAnimationComplete();
	}
}


void UWDailyRewardCard::OnClaimButtonClicked()
{
	
	if (!ViewModel)
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("Claim button clicked but no ViewModel is bound"));
		return;
	}

	
	if (!ViewModel->GetCanClaim())
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("Cannot claim reward - invalid state"));
		return;
	}

	
	// Play button press feedback
	if (ClaimButton)
	{
		ClaimButton->SetButtonEnabled(false);
	}
	
	// Execute claim through ViewModel
	ViewModel->ExecuteClaim();
}


void UWDailyRewardCard::OnViewModelPropertyChanged()
{

	if (!ViewModel)
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("OnViewModelPropertyChanged called but no ViewModel"));
		return;
	}

	const int32 NewDayNumber = ViewModel->GetDayNumber();
	const FDailyReward NewRewardData = ViewModel->GetRewardData();

	const bool bRewardTypeChanged = NewRewardData.Type != CurrentRewardData.Type;
	const bool bRewardAmountChanged = NewRewardData.Amount != CurrentRewardData.Amount;
	const bool bStateChanged = NewRewardData.State != CurrentRewardData.State;
	const bool bDayChanged = NewDayNumber != CurrentDayNumber;
	const bool bRequiresSwap = bRewardTypeChanged || bRewardAmountChanged || bDayChanged;

	if (bIsSwapping)
	{
		PendingDayNumber = NewDayNumber;
		PendingRewardData = NewRewardData;
		bHasPendingReward = true;
		return;
	}

	if (bRequiresSwap)
	{
		PendingDayNumber = NewDayNumber;
		PendingRewardData = NewRewardData;
		bHasPendingReward = true;

		PlaySwapAnimation();
		return;
	}

	if (bStateChanged)
	{
		CurrentDayNumber = NewDayNumber;
		CurrentRewardData = NewRewardData;
		UpdateVisualState();
		UpdateGlowEffect();
		return;
	}

}

void UWDailyRewardCard::UpdateVisuals()
{
	// Update day display
	if (DayText)
	{
		FText DayDisplayText = FText::Format(NSLOCTEXT("DailyRewards", "DayFormat", "X1DAY {0}"), 
			FText::AsNumber(CurrentDayNumber));
		DayText->SetText(DayDisplayText);
	}

	// Update reward amount
	if (RewardAmountText)
	{
		RewardAmountText->SetText(FText::AsNumber(CurrentRewardData.Amount));
	}

	// Update reward type
	if (RewardTypeText)
	{
		RewardTypeText->SetText(UDailyRewardsHelperLibrary::GetRewardTypeText(CurrentRewardData.Type));
	}

	// Update reward icon text with emoji
	if (RewardIconText)
	{
		RewardIconText->SetText(UDailyRewardsHelperLibrary::GetRewardIconText(CurrentRewardData.Type));
		RewardIconText->SetColorAndOpacity(UDailyRewardsHelperLibrary::GetRewardTypeColor(CurrentRewardData.Type));
	}

	// Set type-specific colors
	SetRewardTypeColor(CurrentRewardData.Type);

	// Update card state visual
	SetCardStateVisual(CurrentRewardData.State);

	// Update glow effect
	UpdateGlowEffect();

	// Update claim button
	UpdateClaimButton();
}

void UWDailyRewardCard::UpdateGlowEffect()
{
	if (GlowImage)
	{
		// Show glow if it's the current day and not claimed
		bool bShouldGlow = (CurrentRewardData.State == ERewardCardState::Available);
		GlowImage->SetVisibility(bShouldGlow ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
	}
}

void UWDailyRewardCard::UpdateClaimButton()
{
	
	if (!ClaimButton)
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("ClaimButton is NULL"));
		return;
	}

	bool bShouldShowButton = (CurrentRewardData.State == ERewardCardState::Available);
	bool bShouldEnableButton = bShouldShowButton && (!ViewModel || ViewModel->GetCanClaim());


	ClaimButton->SetVisibility(bShouldShowButton ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
	ClaimButton->SetButtonEnabled(bShouldEnableButton);
	ClaimButton->SetClaimable(bShouldEnableButton);
	ClaimButton->SetRewardType(CurrentRewardData.Type);
	
}

void UWDailyRewardCard::SetCardStateVisual(ERewardCardState State)
{
	
	switch (State)
	{
	case ERewardCardState::Locked:
		// Dim the card
		SetRenderOpacity(0.5f);
		if (LockedOverlay) LockedOverlay->SetVisibility(ESlateVisibility::Visible);
		if (LockedIconText) 
		{
			LockedIconText->SetVisibility(ESlateVisibility::Visible);
		}
		if (ClaimedCheckmarkText) ClaimedCheckmarkText->SetVisibility(ESlateVisibility::Hidden);
		if (ClaimButton) ClaimButton->SetVisibility(ESlateVisibility::Hidden);
		StopAnimation(PulseAnimation);
		break;

	case ERewardCardState::Available:
		// Full opacity and interactive
		SetRenderOpacity(1.0f);
		if (LockedOverlay) LockedOverlay->SetVisibility(ESlateVisibility::Hidden);
		if (LockedIconText) LockedIconText->SetVisibility(ESlateVisibility::Hidden);
		if (ClaimedCheckmarkText) ClaimedCheckmarkText->SetVisibility(ESlateVisibility::Hidden);
		if (ClaimButton) ClaimButton->SetVisibility(ESlateVisibility::Visible);
		PlayPulseAnimation();
		break;

	case ERewardCardState::Claimed:
		// Dimmed but show checkmark
		SetRenderOpacity(0.7f);
		if (LockedOverlay) LockedOverlay->SetVisibility(ESlateVisibility::Hidden);
		if (LockedIconText) LockedIconText->SetVisibility(ESlateVisibility::Hidden);
		if (ClaimedCheckmarkText) 
		{
			ClaimedCheckmarkText->SetVisibility(ESlateVisibility::Visible);
		}
		if (ClaimButton) ClaimButton->SetVisibility(ESlateVisibility::Hidden);
		StopAnimation(PulseAnimation);
		break;
	}
	
}


void UWDailyRewardCard::SetRewardTypeColor(ERewardType RewardType)
{
	FLinearColor TypeColor = UDailyRewardsHelperLibrary::GetRewardTypeColor(RewardType);
	
	// Apply color to relevant elements
	if (RewardAmountText)
	{
		RewardAmountText->SetColorAndOpacity(TypeColor);
	}
	
	if (CardBorder)
	{
		CardBorder->SetBrushColor(TypeColor * 0.3f); // Subtle border tint
	}
}

void UWDailyRewardCard::BindToViewModel()
{
	if (!ViewModel)
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("Cannot bind to ViewModel - ViewModel is NULL"));
		return;
	}

	
	// Bind to MVVM field change notifications
	DayNumberChangedHandle = ViewModel->AddFieldValueChangedDelegate(
		UDailyRewardCardViewModel::FFieldNotificationClassDescriptor::DayNumber,
		FFieldValueChangedDelegate::CreateUFunction(this, FName("OnViewModelPropertyChanged"))
	);

	RewardDataChangedHandle = ViewModel->AddFieldValueChangedDelegate(
		UDailyRewardCardViewModel::FFieldNotificationClassDescriptor::RewardData,
		FFieldValueChangedDelegate::CreateUFunction(this, FName("OnViewModelPropertyChanged"))
	);

	ViewModel->OnCardAnimationStart.AddDynamic(this, &UWDailyRewardCard::OnCardAnimationStart);

	CurrentDayNumber = ViewModel->GetDayNumber();
	CurrentRewardData = ViewModel->GetRewardData();
	UpdateVisualState();

}

void UWDailyRewardCard::UnbindFromViewModel()
{
	if (ViewModel)
	{
		
		// Remove field change delegates using stored handles
		if (DayNumberChangedHandle.IsValid())
		{
			ViewModel->RemoveFieldValueChangedDelegate(
				UDailyRewardCardViewModel::FFieldNotificationClassDescriptor::GetDayNumber,
				DayNumberChangedHandle
			);
		}

		if (RewardDataChangedHandle.IsValid())
		{
			ViewModel->RemoveFieldValueChangedDelegate(
				UDailyRewardCardViewModel::FFieldNotificationClassDescriptor::GetRewardData,
				RewardDataChangedHandle
			);
		}

		ViewModel->OnCardAnimationStart.RemoveDynamic(this, &UWDailyRewardCard::OnCardAnimationStart);
		
	}
	
	ViewModel = nullptr;
}

void UWDailyRewardCard::OnSwapAnimationComplete()
{

	bIsSwapping = false;

	if (bHasPendingReward)
	{

		CurrentDayNumber = PendingDayNumber;
		CurrentRewardData = PendingRewardData;
		bHasPendingReward = false;

		UpdateVisualState();
		UpdateGlowEffect();
	}
	else
	{
	}
}


void UWDailyRewardCard::OnRevealAnimationComplete()
{
	// Do nothing
}

void UWDailyRewardCard::OnClaimAnimationComplete()
{
	if (ClaimButton)
	{
		ClaimButton->SetButtonEnabled(true);
	}
	OnWidgetAnimationComplete.Broadcast(CurrentDayNumber);
}

void UWDailyRewardCard::OnCardAnimationStart(int32 DayNumber)
{
	DAILY_REWARDS_LOG_VERBOSE(TEXT("Card animation start requested for day %d"), DayNumber);
	
	// Play the appropriate animation based on current state
	if (CurrentRewardData.State == ERewardCardState::Available)
	{
		PlayClaimAnimation();
	}
	else
	{
		PlayRevealAnimation();
	}
}
