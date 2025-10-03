#include "WPlayerWallet.h"
#include "UMG_UI/ViewModels/Wallet/PlayerWalletViewModel.h"
#include "UMG_UI/Core/Helpers/DailyRewardsHelperLibrary.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"
#include "Components/TextBlock.h"
#include "Components/HorizontalBox.h"
#include "Animation/WidgetAnimation.h"
#include "Engine/Engine.h"

UWPlayerWallet::UWPlayerWallet(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, ViewModel(nullptr)
{
	// Initialize wallet data to zero
	CurrentWalletData = FWalletData();
}

void UWPlayerWallet::SetViewModel(UPlayerWalletViewModel* InViewModel)
{
	DAILY_REWARDS_LOG_WIDGET(TEXT("SetViewModel called with ViewModel: %s"), 
		InViewModel ? TEXT("Valid") : TEXT("NULL"));
		
	if (ViewModel == InViewModel)
	{
		DAILY_REWARDS_LOG_WIDGET(TEXT("Same ViewModel, skipping"));
		return;
	}

	// Unbind from previous ViewModel
	UnbindFromViewModel();

	// Set ViewModel
	ViewModel = InViewModel;

	// Bind to ViewModel
	if (ViewModel)
	{
		// ViewModel now uses MVVM-only binding
		SetupMVVMBindings();
		UpdateDisplay();
		DAILY_REWARDS_LOG_WIDGET(TEXT("Successfully bound to ViewModel"));
	}
	else
	{
		DAILY_REWARDS_LOG_WIDGET(TEXT("ViewModel is NULL"));
	}
}

void UWPlayerWallet::SetWalletData(const FWalletData& WalletData)
{
	CurrentWalletData = WalletData;
	UpdateAllDisplays();
	DAILY_REWARDS_LOG_WIDGET(TEXT("Wallet data set manually - Coins: %d, Gems: %d, Tokens: %d, XP: %d"), 
		WalletData.Coins, WalletData.Gems, WalletData.Tokens, WalletData.Experience);
}

void UWPlayerWallet::PlayBalanceChangeAnimation(ERewardType RewardType)
{
	// Safety check before playing animations
	if (!IsValid(this))
	{
		return;
	}
	
	// Play reward-specific animation
	UWidgetAnimation* Animation = GetAnimationForRewardType(RewardType);
	if (Animation && IsValid(Animation))
	{
		PlayAnimation(Animation);
		DAILY_REWARDS_LOG_WIDGET(TEXT("Playing balance change animation for %s"), 
			*UEnum::GetValueAsString(RewardType));
	}

	// Also play wallet pulse animation for visual feedback
	if (WalletPulseAnimation && IsValid(WalletPulseAnimation))
	{
		PlayAnimation(WalletPulseAnimation);
		DAILY_REWARDS_LOG_WIDGET(TEXT("Playing wallet pulse animation"));
	}
}

void UWPlayerWallet::UpdateDisplay()
{
	if (ViewModel)
	{
		// Get current wallet data from ViewModel's animated values
		CurrentWalletData.Coins = FMath::RoundToInt(ViewModel->GetAnimatedCoins());
		CurrentWalletData.Gems = FMath::RoundToInt(ViewModel->GetAnimatedGems());
		CurrentWalletData.Tokens = FMath::RoundToInt(ViewModel->GetAnimatedTokens());
		CurrentWalletData.Experience = FMath::RoundToInt(ViewModel->GetAnimatedExperience());
	}

	UpdateAllDisplays();
}

void UWPlayerWallet::InitializeWidget()
{
	SetupCurrencyColors();
	UpdateAllDisplays();
	
	DAILY_REWARDS_LOG_WIDGET(TEXT("PlayerWallet widget initialized"));
}

void UWPlayerWallet::ShutdownWidget()
{
	// Remove MVVM field change delegates
	if (ViewModel)
	{
		if (CoinsTextChangedHandle.IsValid())
		{
			ViewModel->RemoveFieldValueChangedDelegate(
				UPlayerWalletViewModel::FFieldNotificationClassDescriptor::GetCoinsTextMVVM,
				CoinsTextChangedHandle
			);
		}

		if (GemsTextChangedHandle.IsValid())
		{
			ViewModel->RemoveFieldValueChangedDelegate(
				UPlayerWalletViewModel::FFieldNotificationClassDescriptor::GetGemsTextMVVM,
				GemsTextChangedHandle
			);
		}

		if (TokensTextChangedHandle.IsValid())
		{
			ViewModel->RemoveFieldValueChangedDelegate(
				UPlayerWalletViewModel::FFieldNotificationClassDescriptor::GetTokensTextMVVM,
				TokensTextChangedHandle
			);
		}

		if (ExperienceTextChangedHandle.IsValid())
		{
			ViewModel->RemoveFieldValueChangedDelegate(
				UPlayerWalletViewModel::FFieldNotificationClassDescriptor::GetExperienceTextMVVM,
				ExperienceTextChangedHandle
			);
		}
	}
	
	UnbindFromViewModel();
	
	DAILY_REWARDS_LOG_WIDGET(TEXT("PlayerWallet widget shutdown"));
}

void UWPlayerWallet::NativeConstruct()
{
	Super::NativeConstruct();
	
	// Ensure all components are valid
	if (!CoinsText || !GemsText || !TokensText || !ExperienceText)
	{
		DAILY_REWARDS_LOG_CRITICAL(TEXT("Missing required text components in PlayerWallet widget"));
	}

	if (!CoinsIcon || !GemsIcon || !TokensIcon || !ExperienceIcon)
	{
		DAILY_REWARDS_LOG_WIDGET(TEXT("Missing icon components in PlayerWallet widget"));
	}

	InitializeWidget();
}

void UWPlayerWallet::NativeDestruct()
{
	// Remove MVVM field change delegates
	if (ViewModel)
	{
		if (CoinsTextChangedHandle.IsValid())
		{
			ViewModel->RemoveFieldValueChangedDelegate(
				UPlayerWalletViewModel::FFieldNotificationClassDescriptor::GetCoinsTextMVVM,
				CoinsTextChangedHandle
			);
		}

		if (GemsTextChangedHandle.IsValid())
		{
			ViewModel->RemoveFieldValueChangedDelegate(
				UPlayerWalletViewModel::FFieldNotificationClassDescriptor::GetGemsTextMVVM,
				GemsTextChangedHandle
			);
		}

		if (TokensTextChangedHandle.IsValid())
		{
			ViewModel->RemoveFieldValueChangedDelegate(
				UPlayerWalletViewModel::FFieldNotificationClassDescriptor::GetTokensTextMVVM,
				TokensTextChangedHandle
			);
		}

		if (ExperienceTextChangedHandle.IsValid())
		{
			ViewModel->RemoveFieldValueChangedDelegate(
				UPlayerWalletViewModel::FFieldNotificationClassDescriptor::GetExperienceTextMVVM,
				ExperienceTextChangedHandle
			);
		}
	}
	
	ShutdownWidget();
	Super::NativeDestruct();
}

void UWPlayerWallet::StopAllAnimations()
{
	// Stop all widget animations to prevent crashes
	if (!IsValid(this))
	{
		return;
	}
	
	// Stop wallet pulse animation
	if (WalletPulseAnimation && IsValid(WalletPulseAnimation))
	{
		StopAnimation(WalletPulseAnimation);
	}
	
	// Stop reward-specific animations with safety checks
	UWidgetAnimation* CoinsAnim = GetAnimationForRewardType(ERewardType::Coins);
	if (CoinsAnim) StopAnimation(CoinsAnim);
	
	UWidgetAnimation* GemsAnim = GetAnimationForRewardType(ERewardType::Gems);
	if (GemsAnim) StopAnimation(GemsAnim);
	
	UWidgetAnimation* TokensAnim = GetAnimationForRewardType(ERewardType::Tokens);
	if (TokensAnim) StopAnimation(TokensAnim);
	
	UWidgetAnimation* ExperienceAnim = GetAnimationForRewardType(ERewardType::Experience);
	if (ExperienceAnim) StopAnimation(ExperienceAnim);
	
	DAILY_REWARDS_LOG_WIDGET(TEXT("Stopped all animations"));
}

void UWPlayerWallet::UnbindFromViewModel()
{
	// Unbind from view model to prevent delegate access after destruction
	if (ViewModel && IsValid(ViewModel))
	{
		// OnWalletValueChanged delegate was removed from ViewModel
		DAILY_REWARDS_LOG_WIDGET(TEXT("Unbound from view model"));
	}
}

void UWPlayerWallet::ClearAllAnimationDelegates()
{
	// Clear all animation event delegates to prevent crashes
	if (!IsValid(this))
	{
		return;
	}
	
	// Note: UWidgetAnimation doesn't have OnAnimationFinished in UE5
	// Animation cleanup is handled by the widget system automatically
	
	DAILY_REWARDS_LOG_WIDGET(TEXT("Cleared all animation delegates"));
}

void UWPlayerWallet::NativePreConstruct()
{
	Super::NativePreConstruct();
	
	if (false)
	{
		// Set preview data in design time
		FWalletData PreviewData;
		PreviewData.Coins = 1000;
		PreviewData.Gems = 50;
		PreviewData.Tokens = 250;
		PreviewData.Experience = 1500;
		SetWalletData(PreviewData);
	}
}

void UWPlayerWallet::OnViewModelPropertyChanged()
{
	if (ViewModel)
	{
		UpdateDisplay();
	}
}

void UWPlayerWallet::OnWalletValueChanged(ERewardType RewardType, float NewValue)
{
	// Safety check - ensure widget is still valid
	if (!IsValid(this))
	{
		DAILY_REWARDS_LOG_WIDGET(TEXT("OnWalletValueChanged called on invalid widget"));
		return;
	}
	
	DAILY_REWARDS_LOG_WIDGET(TEXT("OnWalletValueChanged - Type: %s, Value: %f, BindingMode: %s"), 
		*UEnum::GetValueAsString(RewardType), NewValue, bUseMVVMBinding ? TEXT("MVVM") : TEXT("Delegate"));
	
	// Update the specific currency display
	switch (RewardType)
	{
		case ERewardType::Coins:
			CurrentWalletData.Coins = FMath::RoundToInt(NewValue);
			DAILY_REWARDS_LOG_WIDGET(TEXT("Updated Coins to %d"), CurrentWalletData.Coins);
			UpdateDisplay(ERewardType::Coins);
			break;
		case ERewardType::Gems:
			CurrentWalletData.Gems = FMath::RoundToInt(NewValue);
			DAILY_REWARDS_LOG_WIDGET(TEXT("Updated Gems to %d"), CurrentWalletData.Gems);
			UpdateDisplay(ERewardType::Gems);
			break;
		case ERewardType::Tokens:
			CurrentWalletData.Tokens = FMath::RoundToInt(NewValue);
			DAILY_REWARDS_LOG_WIDGET(TEXT("Updated Tokens to %d"), CurrentWalletData.Tokens);
			UpdateDisplay(ERewardType::Tokens);
			break;
		case ERewardType::Experience:
			CurrentWalletData.Experience = FMath::RoundToInt(NewValue);
			DAILY_REWARDS_LOG_WIDGET(TEXT("Updated Experience to %d"), CurrentWalletData.Experience);
			UpdateDisplay(ERewardType::Experience);
			break;
	}

	// Play animation for the changed value (with safety check)
	if (IsValid(this))
	{
		PlayBalanceChangeAnimation(RewardType);
	}
}

void UWPlayerWallet::UpdateDisplay(ERewardType RewardType)
{
	// Safety check
	if (!IsValid(this))
	{
		return;
	}

	UTextBlock* TargetTextBlock = nullptr;
	int32 Value = 0;
	FString LogPrefix;

	switch (RewardType)
	{
	case ERewardType::Coins:
		TargetTextBlock = CoinsText;
		Value = CurrentWalletData.Coins;
		LogPrefix = TEXT("UpdateCoinsDisplay");
		break;
	case ERewardType::Gems:
		TargetTextBlock = GemsText;
		Value = CurrentWalletData.Gems;
		LogPrefix = TEXT("UpdateGemsDisplay");
		break;
	case ERewardType::Tokens:
		TargetTextBlock = TokensText;
		Value = CurrentWalletData.Tokens;
		LogPrefix = TEXT("UpdateTokensDisplay");
		break;
	case ERewardType::Experience:
		TargetTextBlock = ExperienceText;
		Value = CurrentWalletData.Experience;
		LogPrefix = TEXT("UpdateExperienceDisplay");
		break;
	default:
		DAILY_REWARDS_LOG_WIDGET(TEXT("UpdateDisplay - Unknown reward type: %d"), (int32)RewardType);
		return;
	}

	if (TargetTextBlock && IsValid(TargetTextBlock))
	{
		FText FormattedValue = FormatCurrencyValue(Value);
		TargetTextBlock->SetText(FormattedValue);
		DAILY_REWARDS_LOG_WIDGET(TEXT("%s - Set text to: %s"), *LogPrefix, *FormattedValue.ToString());
	}
	else
	{
		DAILY_REWARDS_LOG_WIDGET(TEXT("%s - TextBlock is null or invalid"), *LogPrefix);
	}
}

void UWPlayerWallet::UpdateAllDisplays()
{
	UpdateDisplay(ERewardType::Coins);
	UpdateDisplay(ERewardType::Gems);
	UpdateDisplay(ERewardType::Tokens);
	UpdateDisplay(ERewardType::Experience);
}

void UWPlayerWallet::BindToViewModel()
{
	if (!ViewModel)
	{
		DAILY_REWARDS_LOG_WIDGET(TEXT("BindToViewModel called with NULL ViewModel"));
		return;
	}

	DAILY_REWARDS_LOG_WIDGET(TEXT("BindToViewModel called - using MVVM-only binding"));
}


void UWPlayerWallet::SetupCurrencyColors()
{
	// Set colors for currency text based on reward types
	if (CoinsText)
	{
		CoinsText->SetColorAndOpacity(UDailyRewardsHelperLibrary::GetRewardTypeSlateColor(ERewardType::Coins));
	}

	if (GemsText)
	{
		GemsText->SetColorAndOpacity(UDailyRewardsHelperLibrary::GetRewardTypeSlateColor(ERewardType::Gems));
	}

	if (TokensText)
	{
		TokensText->SetColorAndOpacity(UDailyRewardsHelperLibrary::GetRewardTypeSlateColor(ERewardType::Tokens));
	}

	if (ExperienceText)
	{
		ExperienceText->SetColorAndOpacity(UDailyRewardsHelperLibrary::GetRewardTypeSlateColor(ERewardType::Experience));
	}

	// Set icon colors if needed
	if (CoinsIcon)
	{
		CoinsIcon->SetColorAndOpacity(UDailyRewardsHelperLibrary::GetRewardTypeColor(ERewardType::Coins));
	}

	if (GemsIcon)
	{
		GemsIcon->SetColorAndOpacity(UDailyRewardsHelperLibrary::GetRewardTypeColor(ERewardType::Gems));
	}

	if (TokensIcon)
	{
		TokensIcon->SetColorAndOpacity(UDailyRewardsHelperLibrary::GetRewardTypeColor(ERewardType::Tokens));
	}

	if (ExperienceIcon)
	{
		ExperienceIcon->SetColorAndOpacity(UDailyRewardsHelperLibrary::GetRewardTypeColor(ERewardType::Experience));
	}
}

UTextBlock* UWPlayerWallet::GetTextBlockForRewardType(ERewardType RewardType) const
{
	switch (RewardType)
	{
		case ERewardType::Coins:
			return CoinsText;
		case ERewardType::Gems:
			return GemsText;
		case ERewardType::Tokens:
			return TokensText;
		case ERewardType::Experience:
			return ExperienceText;
		default:
			return nullptr;
	}
}

UWidgetAnimation* UWPlayerWallet::GetAnimationForRewardType(ERewardType RewardType) const
{
	UWidgetAnimation* Animation = nullptr;
	
	switch (RewardType)
	{
		case ERewardType::Coins:
			Animation = CoinsChangeAnimation;
			break;
		case ERewardType::Gems:
			Animation = GemsChangeAnimation;
			break;
		case ERewardType::Tokens:
			Animation = TokensChangeAnimation;
			break;
		case ERewardType::Experience:
			Animation = ExperienceChangeAnimation;
			break;
		default:
			return nullptr;
	}
	
	// Safety check - ensure animation is valid
	if (Animation && IsValid(Animation))
	{
		return Animation;
	}
	
	return nullptr;
}

FText UWPlayerWallet::FormatCurrencyValue(int32 Value) const
{
	return FText::AsNumber(Value, &FNumberFormattingOptions::DefaultWithGrouping());
}

FText UWPlayerWallet::FormatAnimatedValue(float AnimatedValue) const
{
	return FormatCurrencyValue(FMath::RoundToInt(AnimatedValue));
}

void UWPlayerWallet::SwitchBindingMode()
{
	if (!ViewModel)
	{
		DAILY_REWARDS_LOG_WIDGET(TEXT("SwitchBindingMode called with NULL ViewModel"));
		return;
	}

	// Widget uses MVVM binding
	SetupMVVMBindings();
	UpdateDisplay();

	DAILY_REWARDS_LOG_WIDGET(TEXT("Using MVVM-only binding mode"));
}

void UWPlayerWallet::SetupMVVMBindings()
{
	if (!ViewModel)
	{
		DAILY_REWARDS_LOG_WIDGET(TEXT("SetupMVVMBindings called with NULL ViewModel"));
		return;
	}

	DAILY_REWARDS_LOG_WIDGET(TEXT("Setting up MVVM field change delegates"));

	// Register for field value changes using the correct 2-argument signature
	CoinsTextChangedHandle = ViewModel->AddFieldValueChangedDelegate(
		UPlayerWalletViewModel::FFieldNotificationClassDescriptor::GetCoinsTextMVVM,
		FFieldValueChangedDelegate::CreateUFunction(this, FName("OnCoinsTextChanged"))
	);

	GemsTextChangedHandle = ViewModel->AddFieldValueChangedDelegate(
		UPlayerWalletViewModel::FFieldNotificationClassDescriptor::GetGemsTextMVVM,
		FFieldValueChangedDelegate::CreateUFunction(this, FName("OnGemsTextChanged"))
	);

	TokensTextChangedHandle = ViewModel->AddFieldValueChangedDelegate(
		UPlayerWalletViewModel::FFieldNotificationClassDescriptor::GetTokensTextMVVM,
		FFieldValueChangedDelegate::CreateUFunction(this, FName("OnTokensTextChanged"))
	);

	ExperienceTextChangedHandle = ViewModel->AddFieldValueChangedDelegate(
		UPlayerWalletViewModel::FFieldNotificationClassDescriptor::GetExperienceTextMVVM,
		FFieldValueChangedDelegate::CreateUFunction(this, FName("OnExperienceTextChanged"))
	);

	DAILY_REWARDS_LOG_WIDGET(TEXT("MVVM field change delegates registered"));
}

void UWPlayerWallet::OnCoinsTextChanged()
{
	if (CoinsText && ViewModel)
	{
		FText NewText = ViewModel->GetCoinsTextMVVM();
		CoinsText->SetText(NewText);
		DAILY_REWARDS_LOG_VERBOSE(TEXT("Coins text changed via MVVM: %s"), *NewText.ToString());
	}
}

void UWPlayerWallet::OnGemsTextChanged()
{
	if (GemsText && ViewModel)
	{
		FText NewText = ViewModel->GetGemsTextMVVM();
		GemsText->SetText(NewText);
		DAILY_REWARDS_LOG_VERBOSE(TEXT("Gems text changed via MVVM: %s"), *NewText.ToString());
	}
}

void UWPlayerWallet::OnTokensTextChanged()
{
	if (TokensText && ViewModel)
	{
		FText NewText = ViewModel->GetTokensTextMVVM();
		TokensText->SetText(NewText);
		DAILY_REWARDS_LOG_VERBOSE(TEXT("Tokens text changed via MVVM: %s"), *NewText.ToString());
	}
}

void UWPlayerWallet::OnExperienceTextChanged()
{
	if (ExperienceText && ViewModel)
	{
		FText NewText = ViewModel->GetExperienceTextMVVM();
		ExperienceText->SetText(NewText);
		DAILY_REWARDS_LOG_VERBOSE(TEXT("Experience text changed via MVVM: %s"), *NewText.ToString());
	}
}


