#include "PlayerWalletViewModel.h"
#include "UMG_UI/Models/Player/PlayerWalletModel.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Curves/CurveFloat.h"

UPlayerWalletViewModel::UPlayerWalletViewModel()
{
	AnimationDuration = 0.5f;
	AnimationCurve = nullptr;
}

void UPlayerWalletViewModel::SetWalletModel(UPlayerWalletModel* InWalletModel)
{
		
	if (WalletModel)
	{
		// Unbind from previous model
		WalletModel->OnModelChanged.RemoveDynamic(this, &UPlayerWalletViewModel::OnWalletModelChanged);
	}

	WalletModel = InWalletModel;

	if (WalletModel)
	{
		// Bind to model
		WalletModel->OnModelChanged.AddDynamic(this, &UPlayerWalletViewModel::OnWalletModelChanged);
		
		// Initialize animated values and broadcast changes using consistent method
		RefreshFromModel();
	}
	else
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("WalletModel is NULL"));
	}
}



FText UPlayerWalletViewModel::GetCoinsTextMVVM() const
{
	return GetRewardTypeTextMVVM(ERewardType::Coins);
}

FText UPlayerWalletViewModel::GetGemsTextMVVM() const
{
	return GetRewardTypeTextMVVM(ERewardType::Gems);
}

FText UPlayerWalletViewModel::GetTokensTextMVVM() const
{
	return GetRewardTypeTextMVVM(ERewardType::Tokens);
}

FText UPlayerWalletViewModel::GetExperienceTextMVVM() const
{
	return GetRewardTypeTextMVVM(ERewardType::Experience);
}

FText UPlayerWalletViewModel::GetRewardTypeTextMVVM(ERewardType RewardType) const
{
	float AnimatedValue = 0.0f;
	
	switch (RewardType)
	{
	case ERewardType::Coins:
		AnimatedValue = AnimatedCoins;
		break;
	case ERewardType::Gems:
		AnimatedValue = AnimatedGems;
		break;
	case ERewardType::Tokens:
		AnimatedValue = AnimatedTokens;
		break;
	case ERewardType::Experience:
		AnimatedValue = AnimatedExperience;
		break;
	default:
		return FText::GetEmpty();
	}
	
	return FormatCurrencyValue(FMath::RoundToInt(AnimatedValue));
}

const FRewardTypeData* UPlayerWalletViewModel::GetRewardTypeData(ERewardType RewardType) const
{
	static const FRewardTypeData RewardTypeDataMap[] = {
		{ const_cast<float*>(&AnimatedCoins), TEXT("GetCoinsTextMVVM"), ERewardType::Coins },
		{ const_cast<float*>(&AnimatedGems), TEXT("GetGemsTextMVVM"), ERewardType::Gems },
		{ const_cast<float*>(&AnimatedTokens), TEXT("GetTokensTextMVVM"), ERewardType::Tokens },
		{ const_cast<float*>(&AnimatedExperience), TEXT("GetExperienceTextMVVM"), ERewardType::Experience }
	};
	// ERewardType starts from 1 (Coins)
	int32 Index = static_cast<int32>(RewardType) - 1;
	if (Index >= 0 && Index < 4)
	{
		return &RewardTypeDataMap[Index];
	}
	
	return nullptr;
}

void UPlayerWalletViewModel::BroadcastRewardTypeChanges(ERewardType RewardType)
{
	TArray<TFunction<void()>> AnimatedValueBroadcasts = {
		[this]() { UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(AnimatedCoins); },
		[this]() { UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(AnimatedGems); },
		[this]() { UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(AnimatedTokens); },
		[this]() { UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(AnimatedExperience); }
	};
	
	TArray<TFunction<void()>> TextFunctionBroadcasts = {
		[this]() { UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetCoinsTextMVVM); },
		[this]() { UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetGemsTextMVVM); },
		[this]() { UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetTokensTextMVVM); },
		[this]() { UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetExperienceTextMVVM); }
	};
	
	// Convert reward type to array index (ERewardType starts from 1)
	int32 Index = static_cast<int32>(RewardType) - 1;
	
	// Validate index and broadcast changes
	if (AnimatedValueBroadcasts.IsValidIndex(Index))
	{
		AnimatedValueBroadcasts[Index]();
	}
	
	if (TextFunctionBroadcasts.IsValidIndex(Index))
	{
		TextFunctionBroadcasts[Index]();
	}
}

void UPlayerWalletViewModel::AnimateValueChange(ERewardType RewardType, int32 OldValue, int32 NewValue)
{
	if (OldValue == NewValue)
	{
		return;
	}

	StartAnimation(RewardType, static_cast<float>(OldValue), static_cast<float>(NewValue));
}

void UPlayerWalletViewModel::OnInitialize()
{
	Super::OnInitialize();	
	
	// Start animation timer with reduced frequency for better performance
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			AnimationTimerHandle,
			this,
			&UPlayerWalletViewModel::OnAnimationTick,
			0.033f, // ~30 FPS for better performance
			true
		);
	}
	else
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("Failed to get world for animation timer"));
	}
}

void UPlayerWalletViewModel::OnShutdown()
{
	// Clear timer
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AnimationTimerHandle);
	}

	// Unbind from model
	if (WalletModel)
	{
		WalletModel->OnModelChanged.RemoveDynamic(this, &UPlayerWalletViewModel::OnWalletModelChanged);
	}	

	Super::OnShutdown();
}

void UPlayerWalletViewModel::StartAnimation(ERewardType RewardType, float StartValue, float TargetValue)
{		
	// Start animation timer if not already running
	if (UWorld* World = GetWorld())
	{
		if (!World->GetTimerManager().IsTimerActive(AnimationTimerHandle))
		{
		World->GetTimerManager().SetTimer(
			AnimationTimerHandle,
			this,
			&UPlayerWalletViewModel::OnAnimationTick,
			0.033f, // ~30 FPS for better performance
			true
		);
		}
	}
		
	FAnimationData* AnimData = GetAnimationData(RewardType);
	if (AnimData)
	{
		AnimData->StartValue = StartValue;
		AnimData->TargetValue = TargetValue;
		AnimData->CurrentTime = 0.0f;
		AnimData->bIsAnimating = true;
		AnimData->RewardType = RewardType;		
	}
	else
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("Failed to get animation data for %s"), 
			*UEnum::GetValueAsString(RewardType));
	}
}

void UPlayerWalletViewModel::UpdateAnimations()
{
	bool bAnyAnimating = false;
	
	// Update all animations
	TArray<FAnimationData*> Animations = {
		&CoinsAnimation, &GemsAnimation, &TokensAnimation, &ExperienceAnimation
	};

	for (FAnimationData* AnimData : Animations)
	{
		if (AnimData->bIsAnimating)
		{
			// Use actual delta time for frame-rate independent animation
			float DeltaTime = GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.033f;
			AnimData->CurrentTime += DeltaTime;
			
			float Progress = GetAnimationProgress(AnimData->CurrentTime);
			float CurrentValue = FMath::Lerp(AnimData->StartValue, AnimData->TargetValue, Progress);
			
			SetAnimatedValue(AnimData->RewardType, CurrentValue);
			
			if (Progress >= 1.0f)
			{
				// Animation complete
				AnimData->bIsAnimating = false;
				SetAnimatedValue(AnimData->RewardType, AnimData->TargetValue);				
			}
			else
			{
				bAnyAnimating = true;
			}
		}
	}
}

void UPlayerWalletViewModel::OnAnimationTick()
{
	// Check if any animations are running
	bool bAnyAnimating = CoinsAnimation.bIsAnimating || GemsAnimation.bIsAnimating || 
		TokensAnimation.bIsAnimating || ExperienceAnimation.bIsAnimating;
	
	if (bAnyAnimating)
	{
	}
	
	UpdateAnimations();
}

float UPlayerWalletViewModel::GetAnimationProgress(float CurrentTime) const
{
	float Progress = FMath::Clamp(CurrentTime / AnimationDuration, 0.0f, 1.0f);
	
	// Apply curve if available
	if (AnimationCurve)
	{
		Progress = AnimationCurve->GetFloatValue(Progress);
	}
	else
	{
		// Default ease-out curve
		Progress = 1.0f - FMath::Pow(1.0f - Progress, 3.0f);
	}
	
	return Progress;
}

void UPlayerWalletViewModel::SetAnimatedValue(ERewardType RewardType, float Value)
{
	float* ValuePtr = GetAnimatedValuePtr(RewardType);
	if (ValuePtr && *ValuePtr != Value)
	{
		*ValuePtr = Value;
		
		// Notify property change
		// Broadcast changes for the specific reward type
		BroadcastRewardTypeChanges(RewardType);
	}
}

float* UPlayerWalletViewModel::GetAnimatedValuePtr(ERewardType RewardType)
{
	const FRewardTypeData* Data = GetRewardTypeData(RewardType);
	return Data ? Data->AnimatedValuePtr : nullptr;
}

UPlayerWalletViewModel::FAnimationData* UPlayerWalletViewModel::GetAnimationData(ERewardType RewardType)
{
	switch (RewardType)
	{
	case ERewardType::Coins:
		return &CoinsAnimation;
	case ERewardType::Gems:
		return &GemsAnimation;
	case ERewardType::Tokens:
		return &TokensAnimation;
	case ERewardType::Experience:
		return &ExperienceAnimation;
	default:
		return nullptr;
	}
}

void UPlayerWalletViewModel::OnWalletModelChanged()
{
	
	if (!WalletModel)
	{
		DAILY_REWARDS_LOG_WARNING(TEXT("WalletModel is NULL"));
		return;
	}

	const FWalletData& WalletData = WalletModel->GetWalletData();
	
	// Animate changes for each currency type
	AnimateValueChange(ERewardType::Coins, FMath::RoundToInt(AnimatedCoins), WalletData.Coins);
	AnimateValueChange(ERewardType::Gems, FMath::RoundToInt(AnimatedGems), WalletData.Gems);
	AnimateValueChange(ERewardType::Tokens, FMath::RoundToInt(AnimatedTokens), WalletData.Tokens);
	AnimateValueChange(ERewardType::Experience, FMath::RoundToInt(AnimatedExperience), WalletData.Experience);
}

FText UPlayerWalletViewModel::FormatCurrencyValue(int32 Value) const
{
	// Format large numbers with K, M suffixes
	if (Value >= 1000000)
	{
		return FText::Format(NSLOCTEXT("Wallet", "MillionFormat", "{0}M"), 
			FText::AsNumber(Value / 1000000.0f, &FNumberFormattingOptions::DefaultWithGrouping()));
	}
	else if (Value >= 1000)
	{
		return FText::Format(NSLOCTEXT("Wallet", "ThousandFormat", "{0}K"), 
			FText::AsNumber(Value / 1000.0f, &FNumberFormattingOptions::DefaultWithGrouping()));
	}
	else
	{
		return FText::AsNumber(Value);
	}
}

void UPlayerWalletViewModel::BroadcastMVVMFieldChanges()
{
	// Broadcast all MVVM text field changes
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetCoinsTextMVVM);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetGemsTextMVVM);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetTokensTextMVVM);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetExperienceTextMVVM);
}

void UPlayerWalletViewModel::RefreshFromModel()
{
	if (WalletModel)
	{
		const FWalletData& WalletData = WalletModel->GetWalletData();
		
		// Update animated values without animation and broadcast changes
		SetAnimatedValue(ERewardType::Coins, static_cast<float>(WalletData.Coins));
		SetAnimatedValue(ERewardType::Gems, static_cast<float>(WalletData.Gems));
		SetAnimatedValue(ERewardType::Tokens, static_cast<float>(WalletData.Tokens));
		SetAnimatedValue(ERewardType::Experience, static_cast<float>(WalletData.Experience));
	}
}
