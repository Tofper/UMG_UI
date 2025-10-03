#include "WDailyRewardsMain.h"
#include "UMG_UI/ViewModels/Main/DailyRewardsViewModel.h"
#include "UMG_UI/ViewModels/Card/DailyRewardCardViewModel.h"
#include "UMG_UI/UMG/Widgets/WPlayerWallet.h"
#include "UMG_UI/UMG/Widgets/WDailyRewardCard.h"
#include "UMG_UI/UMG/Components/WRerollButton.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"
#include "Components/HorizontalBox.h"
#include "Components/VerticalBox.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Animation/WidgetAnimation.h"
#include "Animation/UMGSequencePlayer.h"
#include "Engine/Engine.h"

UWDailyRewardsMain::UWDailyRewardsMain(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, ViewModel(nullptr)
	, bIsVisible(false)
	, bIsAnimating(false)
{
	// Set default card class - this should be set in Blueprint
	RewardCardClass = UWDailyRewardCard::StaticClass();
}

void UWDailyRewardsMain::SetViewModel(UDailyRewardsViewModel* InViewModel)
{	
	if (ViewModel == InViewModel)
	{
		return;
	}

	// Unbind from previous ViewModel
	UnbindFromViewModel();

	// Set ViewModel
	ViewModel = InViewModel;

	// Bind to ViewModel and update UI
	if (ViewModel)
	{
		BindToViewModel();
		
		// Update child widgets
		UpdatePlayerWallet();
		UpdateRerollButton();
		CreateRewardCardWidgets();
		UpdateTitle();
	}
	else
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("SetViewModel called with NULL ViewModel"));
	}
}

void UWDailyRewardsMain::PlayRerollSequence()
{
	if (bIsAnimating)
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("PlayRerollSequence called but already animating - forcing reset"));
		// Force reset the animation state - this might be stuck from a previous animation
		bIsAnimating = false;
	}

	bIsAnimating = true;
	DAILY_REWARDS_LOG_INFO(TEXT("PlayRerollSequence started - bIsAnimating=TRUE"));

	RerollButton->PlayRerollAnimation();

	// Play reroll animation - OnAnimationFinishedPlaying will handle completion
	if (RerollAnimation)
	{
		DAILY_REWARDS_LOG_INFO(TEXT("Playing RerollAnimation"));
		PlayAnimation(RerollAnimation);
	}
	else
	{
		// Fallback if no animation
		DAILY_REWARDS_LOG_WARNING(TEXT("No RerollAnimation found - using fallback"));
		bIsAnimating = false;
		OnRerollAnimationFinished();
	}
}

void UWDailyRewardsMain::InitializeWidget()
{
	SetupDefaultValues();
}

void UWDailyRewardsMain::ShutdownWidget()
{
	UnbindFromViewModel();
	ClearRewardCardWidgets();
}

void UWDailyRewardsMain::NativeConstruct()
{
	Super::NativeConstruct();
	
	// Ensure required components are present
	if (!RewardCardsContainer)
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("Missing RewardCardsContainer in WDailyRewardsMain widget"));
	}

	if (!PlayerWallet)
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("Missing PlayerWallet in WDailyRewardsMain widget"));
	}

	if (!RerollButton)
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("Missing RerollButton in WDailyRewardsMain widget"));
	}

	// Bind button events (only if not already bound)
	if (CloseButton && !bButtonEventsBound)
	{
		CloseButton->OnClicked.AddDynamic(this, &UWDailyRewardsMain::OnCloseButtonClicked);
	}

	if (RerollButton && !bButtonEventsBound)
	{
		RerollButton->OnRerollClicked.AddDynamic(this, &UWDailyRewardsMain::OnRerollButtonClicked);
	}
	
	if ((CloseButton || RerollButton) && !bButtonEventsBound)
	{
		bButtonEventsBound = true;
	}

	InitializeWidget();
	
	// Start hidden by default
	SetVisibility(ESlateVisibility::Hidden);
	bIsVisible = false;
}

void UWDailyRewardsMain::NativePreConstruct()
{
	Super::NativePreConstruct();
	
	// Set up default values and validate components
	SetupDefaultValues();
	
	// Update UI elements if they exist
	if (TitleText)
	{
		TitleText->SetText(NSLOCTEXT("DailyRewards", "Title", "Daily Rewards"));
	}
	
}

void UWDailyRewardsMain::NativeDestruct()
{
	// Unbind button events
	if (CloseButton && bButtonEventsBound)
	{
		CloseButton->OnClicked.RemoveDynamic(this, &UWDailyRewardsMain::OnCloseButtonClicked);
	}
	
	if (RerollButton && bButtonEventsBound)
	{
		RerollButton->OnRerollClicked.RemoveDynamic(this, &UWDailyRewardsMain::OnRerollButtonClicked);
	}
	
	if (bButtonEventsBound)
	{
		bButtonEventsBound = false;
	}
	
	ShutdownWidget();
	Super::NativeDestruct();
}

void UWDailyRewardsMain::OnViewModelPropertyChanged()
{
	if (ViewModel)
	{
		UpdateRerollButton();
		UpdateRewardCardWidgets();
	}
}

void UWDailyRewardsMain::OnRerollCountChanged(int32 CurrentRerolls, int32 MaxRerolls)
{
	if (RerollButton)
	{
		RerollButton->SetRerollCount(CurrentRerolls, MaxRerolls);
	}

}

void UWDailyRewardsMain::OnRewardClaimStateChanged(int32 Day, ERewardCardState NewState)
{
	// Update the specific card
	if (RewardCardWidgets.IsValidIndex(Day - 1))
	{
		if (UWDailyRewardCard* Card = RewardCardWidgets[Day - 1])
		{
			// The card will update itself through its ViewModel binding
		}
	}

	// Update other UI elements if needed
	UpdatePlayerWallet();
}

void UWDailyRewardsMain::OnRerollButtonClicked()
{
	if (ViewModel && ViewModel->CanReroll())
	{
		// Just execute the reroll - the ViewModel will handle the event flow
		ViewModel->ExecuteReroll();
		
		// Disable reroll button after starting reroll to prevent multiple clicks
		if (RerollButton)
		{
			RerollButton->SetIsEnabled(false);
		}
	}
	else
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("Reroll button clicked but no ViewModel available"));
	}
}

void UWDailyRewardsMain::OnCloseButtonClicked()
{
	// Use ViewModel to handle close request (proper MVVM flow)
	if (ViewModel)
	{
		ViewModel->RequestClose();
		DAILY_REWARDS_LOG_INFO(TEXT("Close button clicked - using ViewModel flow"));
	}
	else
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("Close button clicked but no ViewModel available"));
	}
}

void UWDailyRewardsMain::CreateRewardCardWidgets()
{
	// Use the unified method for initial creation
	RefreshRewardCardWidgets(true);
}

void UWDailyRewardsMain::UpdateRewardCardWidgets()
{
	// Use the unified method for updates
	RefreshRewardCardWidgets(false);
}

void UWDailyRewardsMain::RefreshRewardCardWidgets(bool bForceRecreate)
{
	if (!RewardCardsContainer || !RewardCardClass)
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("Cannot refresh reward cards - missing container or card class"));
		return;
	}

	if (!ViewModel)
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("CRITICAL - No ViewModel available for card refresh!"));
		return;
	}

	// Get number of days from ViewModel or use default
	int32 TotalDays = GetTotalDays();
	auto CardViewModels = ViewModel->GetCardViewModels();
	
	// Validate ViewModels
	for (int32 i = 0; i < CardViewModels.Num(); ++i)
	{
		if (!CardViewModels[i])
		{
			DAILY_REWARDS_LOG_ERROR(TEXT("Card ViewModel %d is NULL!"), i);
		}
	}

	// Determine if we need to recreate all cards
	bool bNeedsRecreation = bForceRecreate || 
		RewardCardWidgets.Num() != TotalDays ||
		RewardCardWidgets.Num() != CardViewModels.Num();

	if (bNeedsRecreation)
	{
		// Clear existing cards and recreate all
		ClearRewardCardWidgets();
		
		// Create cards for each day
		for (int32 Day = 1; Day <= TotalDays; ++Day)
		{
			UWDailyRewardCard* NewCard = CreateRewardCard(Day);
			if (NewCard)
			{
				RewardCardWidgets.Add(NewCard);
				RewardCardsContainer->AddChild(NewCard);
				
				// Spacing should be configured in the UMG Blueprint for better designer control
			}
			else
			{
				DAILY_REWARDS_LOG_ERROR(TEXT("Failed to create card for Day %d"), Day);
			}
		}
	}
	else
	{
		// Update existing cards with current data from ViewModel
		for (int32 i = 0; i < RewardCardWidgets.Num(); ++i)
		{
			if (UWDailyRewardCard* Card = RewardCardWidgets[i])
			{
				// Get the corresponding card ViewModel
				if (CardViewModels.IsValidIndex(i))
				{
					Card->SetViewModel(CardViewModels[i]);
				}
			}
		}
	}
}

void UWDailyRewardsMain::ClearRewardCardWidgets()
{
	if (RewardCardsContainer)
	{
		RewardCardsContainer->ClearChildren();
	}

	RewardCardWidgets.Empty();
}

UWDailyRewardCard* UWDailyRewardsMain::CreateRewardCard(int32 DayNumber)
{
	if (!RewardCardClass)
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("RewardCardClass not set"));
		return nullptr;
	}

	UWDailyRewardCard* NewCard = CreateWidget<UWDailyRewardCard>(this, RewardCardClass);
	if (NewCard)
	{
		// Set up the card with day number
		if (ViewModel)
		{
			// Get the card ViewModel for this day
			if (auto CardViewModels = ViewModel->GetCardViewModels(); CardViewModels.IsValidIndex(DayNumber - 1))
			{
				NewCard->SetViewModel(CardViewModels[DayNumber - 1]);
			}
			else
			{
			DAILY_REWARDS_LOG_WARNING(TEXT("No card ViewModel found for Day %d (index %d out of %d)"), 
				DayNumber, DayNumber - 1, CardViewModels.Num());
			}
		}
		else
		{
			DAILY_REWARDS_LOG_WARNING(TEXT("No ViewModel available for card creation"));
		}

		NewCard->InitializeWidget();
	}
	else
	{
		DAILY_REWARDS_LOG_ERROR(TEXT("Failed to create widget for Day %d"), DayNumber);
	}

	return NewCard;
}

void UWDailyRewardsMain::BindToViewModel()
{
	if (!ViewModel)
	{
		return;
	}

	// Bind to specific events
	ViewModel->OnRerollCountChanged.AddDynamic(this, &UWDailyRewardsMain::OnRerollCountChanged);
	ViewModel->OnRewardClaimStateChanged.AddDynamic(this, &UWDailyRewardsMain::OnRewardClaimStateChanged);
	ViewModel->OnRerollComplete.AddDynamic(this, &UWDailyRewardsMain::OnRerollComplete);
	ViewModel->OnRerollStarted.AddDynamic(this, &UWDailyRewardsMain::OnRerollStarted);
	ViewModel->OnRerollDataUpdated.AddDynamic(this, &UWDailyRewardsMain::OnRerollDataUpdated);
}

void UWDailyRewardsMain::UnbindFromViewModel()
{
	if (!ViewModel)
	{
		return;
	}

	// Unbind from ViewModel events
	ViewModel->OnRerollCountChanged.RemoveDynamic(this, &UWDailyRewardsMain::OnRerollCountChanged);
	ViewModel->OnRewardClaimStateChanged.RemoveDynamic(this, &UWDailyRewardsMain::OnRewardClaimStateChanged);
	ViewModel->OnRerollComplete.RemoveDynamic(this, &UWDailyRewardsMain::OnRerollComplete);
	ViewModel->OnRerollStarted.RemoveDynamic(this, &UWDailyRewardsMain::OnRerollStarted);
	ViewModel->OnRerollDataUpdated.RemoveDynamic(this, &UWDailyRewardsMain::OnRerollDataUpdated);
}

void UWDailyRewardsMain::UpdateRerollButton()
{
	if (!RerollButton || !ViewModel)
	{
		return;
	}

	RerollButton->SetRerollCount(ViewModel->GetCurrentRerolls(), ViewModel->GetMaxRerolls());
	
	// Only update enabled state if not currently rerolling
	if (!ViewModel->GetIsRerolling())
	{
		RerollButton->SetIsEnabled(ViewModel->CanReroll());
	}
}

void UWDailyRewardsMain::UpdatePlayerWallet()
{
	if (!PlayerWallet || !ViewModel)
	{
		return;
	}

	// The wallet will update itself through ViewModel binding
	if (auto WalletViewModel = ViewModel->GetWalletViewModel())
	{
		PlayerWallet->SetViewModel(WalletViewModel);
		
	}
}

void UWDailyRewardsMain::UpdateTitle()
{
	if (TitleText)
	{
		// Could be dynamic based on current day or events
		TitleText->SetText(FText::FromString(TEXT("DAILY REWARDS")));
	}
}

void UWDailyRewardsMain::OnShowAnimationFinished()
{
	
	// Start card reveal animation if available
	if (CardsRevealAnimation)
	{
		PlayAnimation(CardsRevealAnimation);
	}
}

void UWDailyRewardsMain::OnHideAnimationFinished()
{
}

void UWDailyRewardsMain::OnRerollAnimationFinished()
{
	DAILY_REWARDS_LOG_INFO(TEXT("OnRerollAnimationFinished called"));
	
	// Notify the ViewModel that the animation is complete
	if (ViewModel)
	{
		DAILY_REWARDS_LOG_INFO(TEXT("Calling ViewModel->NotifyRerollAnimationComplete()"));
		ViewModel->NotifyRerollAnimationComplete();
	}
	else
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("OnRerollAnimationFinished called but ViewModel is NULL"));
	}
}

void UWDailyRewardsMain::OnRerollStarted()
{
	DAILY_REWARDS_LOG_INFO(TEXT("OnRerollStarted called"));
	
	// Start the reroll animation sequence
	DAILY_REWARDS_LOG_INFO(TEXT("Calling PlayRerollSequence from OnRerollStarted"));
	PlayRerollSequence();
	DAILY_REWARDS_LOG_INFO(TEXT("PlayRerollSequence call completed"));
}

void UWDailyRewardsMain::OnRerollDataUpdated()
{
	DAILY_REWARDS_LOG_INFO(TEXT("OnRerollDataUpdated called"));
	
	// Animation completion is now handled by OnAnimationFinishedPlaying
	// No need for timer-based completion - the animation will notify us when it's done
}

void UWDailyRewardsMain::OnRerollComplete()
{
	DAILY_REWARDS_LOG_INFO(TEXT("OnRerollComplete called"));
	
	// Re-enable reroll button based on current state
	if (RerollButton && ViewModel)
	{
		RerollButton->SetIsEnabled(ViewModel->CanReroll());
	}
}

void UWDailyRewardsMain::OnCardsRevealAnimationFinished()
{
}

void UWDailyRewardsMain::SetupDefaultValues()
{
	// Set default title
	if (TitleText)
	{
		TitleText->SetText(FText::FromString(TEXT("DAILY REWARDS")));
	}

	// Ensure card class is set
	if (!RewardCardClass)
	{
		RewardCardClass = UWDailyRewardCard::StaticClass();
	}
}

int32 UWDailyRewardsMain::GetTotalDays() const
{
	if (ViewModel)
	{
		return ViewModel->GetTotalDays();
	}
	
	// Default to 7 days if no ViewModel
	return 7;
}

void UWDailyRewardsMain::OnAnimationFinishedPlaying(UUMGSequencePlayer& Player)
{
	Super::OnAnimationFinishedPlaying(Player);
	
	const UWidgetAnimation* Animation = Player.GetAnimation();
	DAILY_REWARDS_LOG_INFO(TEXT("OnAnimationFinishedPlaying called for animation: %s"), 
		Animation ? TEXT("Valid") : TEXT("NULL"));
	
	// Check if this is the reroll animation
	if (RerollAnimation && Animation == RerollAnimation)
	{
		DAILY_REWARDS_LOG_INFO(TEXT("Reroll animation finished - calling OnRerollAnimationFinished"));
		bIsAnimating = false;
		OnRerollAnimationFinished();
	}
	else
	{
		DAILY_REWARDS_LOG_VERBOSE(TEXT("Animation finished but not the reroll animation"));
	}
}


