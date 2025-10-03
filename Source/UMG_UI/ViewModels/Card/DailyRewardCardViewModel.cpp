#include "DailyRewardCardViewModel.h"
#include "UMG_UI/Models/Rewards/DailyRewardModel.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"
#include "UMG_UI/Core/Helpers/DailyRewardsHelperLibrary.h"
#include "UMG_UI/UMG/Widgets/WDailyRewardCard.h"
#include "Engine/Engine.h"

UDailyRewardCardViewModel::UDailyRewardCardViewModel()
{
	DayNumber = 1;
	GlowIntensity = 0.0f;
	bIsAnimating = false;
}

void UDailyRewardCardViewModel::SetRewardModel(UDailyRewardModel* InRewardModel)
{
	if (RewardModel)
	{
		RewardModel->OnModelChanged.RemoveDynamic(this, &UDailyRewardCardViewModel::OnRewardModelChanged);
	}

	RewardModel = InRewardModel;

	if (RewardModel)
	{
		RewardModel->OnModelChanged.AddDynamic(this, &UDailyRewardCardViewModel::OnRewardModelChanged);
		RewardData = RewardModel->GetRewardData();
		NotifyAllPropertiesChanged();
	}
}

void UDailyRewardCardViewModel::SetDayNumber(int32 InDayNumber)
{
	if (UE_MVVM_SET_PROPERTY_VALUE(DayNumber, InDayNumber))
	{
		DAILY_REWARDS_LOG_VIEWMODEL(TEXT("Card ViewModel day number set to: %d"), DayNumber);
	}
}

void UDailyRewardCardViewModel::RefreshFromModel()
{
	if (!RewardModel)
	{
		return;
	}

	FDailyReward NewRewardData = RewardModel->GetRewardData();
	if (RewardData.State != NewRewardData.State ||
		RewardData.Type != NewRewardData.Type ||
		RewardData.Amount != NewRewardData.Amount)
	{
		RewardData = NewRewardData;
		NotifyAllPropertiesChanged();
	}
}

FLinearColor UDailyRewardCardViewModel::GetGlowColor() const
{
	return UDailyRewardsHelperLibrary::GetRewardTypeColor(RewardData.Type);
}

FLinearColor UDailyRewardCardViewModel::GetCardBackgroundColor() const
{
	FLinearColor BaseColor = UDailyRewardsHelperLibrary::GetRewardTypeColor(RewardData.Type);
	
	switch (RewardData.State)
	{
	case ERewardCardState::Locked:
		return FLinearColor(0.2f, 0.2f, 0.2f, 0.8f); // Dark gray
	case ERewardCardState::Available:
		return BaseColor * 0.8f; // Slightly dimmed base color
	case ERewardCardState::Claimed:
		return BaseColor * 0.5f; // More dimmed for claimed state
	default:
		return BaseColor;
	}
}

FLinearColor UDailyRewardCardViewModel::GetRewardTypeColor() const
{
	return UDailyRewardsHelperLibrary::GetRewardTypeColor(RewardData.Type);
}

FText UDailyRewardCardViewModel::GetDayText() const
{
	return FText::Format(NSLOCTEXT("DailyRewards", "DayFormat", "DAY {0}"), FText::AsNumber(DayNumber));
}

FText UDailyRewardCardViewModel::GetRewardAmountText() const
{
	return FText::AsNumber(RewardData.Amount);
}

FText UDailyRewardCardViewModel::GetRewardTypeText() const
{
	switch (RewardData.Type)
	{
	case ERewardType::Coins:
		return NSLOCTEXT("DailyRewards", "Coins", "COINS");
	case ERewardType::Gems:
		return NSLOCTEXT("DailyRewards", "Gems", "GEMS");
	case ERewardType::Tokens:
		return NSLOCTEXT("DailyRewards", "Tokens", "TOKENS");
	case ERewardType::Experience:
		return NSLOCTEXT("DailyRewards", "Experience", "XP");
	default:
		return NSLOCTEXT("DailyRewards", "Unknown", "UNKNOWN");
	}
}

void UDailyRewardCardViewModel::ExecuteClaim()
{
	if (!GetCanClaim())
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("Cannot claim reward for day %d - invalid state"), DayNumber);
		return;
	}

	DAILY_REWARDS_LOG_VIEWMODEL(TEXT("Claiming reward for day %d: %s x%d"), 
		DayNumber, *UEnum::GetValueAsString(RewardData.Type), RewardData.Amount);

	// Start claim animation
	PlayClaimAnimation();

	// Broadcast claim event
	OnClaimPressed.Broadcast(DayNumber, RewardData);
}

void UDailyRewardCardViewModel::PlayRevealAnimation()
{
	DAILY_REWARDS_LOG_VERBOSE(TEXT("Playing reveal animation for day %d"), DayNumber);
	UE_MVVM_SET_PROPERTY_VALUE(bIsAnimating, true);
}

void UDailyRewardCardViewModel::PlayClaimAnimation()
{
	DAILY_REWARDS_LOG_VERBOSE(TEXT("Playing claim animation for day %d"), DayNumber);
	UE_MVVM_SET_PROPERTY_VALUE(bIsAnimating, true);
	
	// Broadcast animation start - UI will handle the actual animation
	OnCardAnimationStart.Broadcast(DayNumber);
}

void UDailyRewardCardViewModel::PlayPulseAnimation()
{
	if (RewardData.State != ERewardCardState::Available)
	{
		return;
	}

	DAILY_REWARDS_LOG_VERBOSE(TEXT("Playing pulse animation for day %d"), DayNumber);
	UE_MVVM_SET_PROPERTY_VALUE(bIsAnimating, true);
}

void UDailyRewardCardViewModel::StopAllAnimations()
{
	UE_MVVM_SET_PROPERTY_VALUE(bIsAnimating, false);
}

void UDailyRewardCardViewModel::NotifyAnimationComplete()
{
	DAILY_REWARDS_LOG_VERBOSE(TEXT("Animation completed for day %d"), DayNumber);
	
	// Update animation state
	UE_MVVM_SET_PROPERTY_VALUE(bIsAnimating, false);
	
	// Broadcast animation completion
	OnCardAnimationComplete.Broadcast(DayNumber);
}

void UDailyRewardCardViewModel::BindToWidget(UWDailyRewardCard* Widget)
{
	if (!Widget)
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("Cannot bind to Widget - Widget is NULL"));
		return;
	}
	Widget->OnWidgetAnimationComplete.AddDynamic(this, &UDailyRewardCardViewModel::OnWidgetAnimationComplete);
	
	DAILY_REWARDS_LOG_VERBOSE(TEXT("ViewModel bound to Widget animation events for day %d"), DayNumber);
}

void UDailyRewardCardViewModel::OnInitialize()
{
	Super::OnInitialize();
}

void UDailyRewardCardViewModel::OnShutdown()
{
	StopAllAnimations();
	
	// Unbind from model
	if (RewardModel)
	{
		RewardModel->OnModelChanged.RemoveDynamic(this, &UDailyRewardCardViewModel::OnRewardModelChanged);
	}

	Super::OnShutdown();
}

void UDailyRewardCardViewModel::OnRewardModelChanged()
{
	if (!RewardModel)
	{
		return;
	}

	FDailyReward NewRewardData = RewardModel->GetRewardData();
	if (RewardData.State != NewRewardData.State ||
		RewardData.Type != NewRewardData.Type ||
		RewardData.Amount != NewRewardData.Amount)
	{
		RewardData = NewRewardData;
		NotifyAllPropertiesChanged();
	}
}

void UDailyRewardCardViewModel::OnWidgetAnimationComplete(int32 InDayNumber)
{
	DAILY_REWARDS_LOG_VERBOSE(TEXT("Widget animation completed for day %d"), InDayNumber);
	
	// Update animation state
	UE_MVVM_SET_PROPERTY_VALUE(bIsAnimating, false);
	
	// Broadcast animation completion
	OnCardAnimationComplete.Broadcast(InDayNumber);
}


void UDailyRewardCardViewModel::UpdateVisualState()
{
	NotifyAllPropertiesChanged();
}

void UDailyRewardCardViewModel::NotifyAllPropertiesChanged()
{
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(DayNumber);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(RewardData);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetShowClaimButton);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetIsLocked);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetIsClaimed);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetCanClaim);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GlowIntensity);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(bIsAnimating);
}
