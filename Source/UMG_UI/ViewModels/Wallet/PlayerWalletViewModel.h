#pragma once

#include "CoreMinimal.h"
#include "UMG_UI/ViewModels/Base/BaseViewModel.h"
#include "UMG_UI/Core/Types/DailyRewardsTypes.h"
#include "Engine/TimerHandle.h"
#include "PlayerWalletViewModel.generated.h"

class UPlayerWalletModel;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnWalletValueChanged, ERewardType, RewardType, float, NewValue);

/**
 * Helper struct to consolidate reward type handling
 */
struct FRewardTypeData
{
	float* AnimatedValuePtr;
	FString TextFunctionName;
	ERewardType RewardType;
};

/**
 * ViewModel for managing player wallet display and animations
 * Observes PlayerWalletModel and provides animated values for smooth UI transitions
 */
UCLASS(BlueprintType, Blueprintable)
class UMG_UI_API UPlayerWalletViewModel : public UBaseViewModel
{
	GENERATED_BODY()

public:
	UPlayerWalletViewModel();

	// Initialization
	UFUNCTION(BlueprintCallable, Category = "Wallet")
	void SetWalletModel(UPlayerWalletModel* InWalletModel);

	// Animated value getters (for UI binding)
	UFUNCTION(BlueprintPure, Category = "Wallet", FieldNotify)
	float GetAnimatedCoins() const { return AnimatedCoins; }

	UFUNCTION(BlueprintPure, Category = "Wallet", FieldNotify)
	float GetAnimatedGems() const { return AnimatedGems; }

	UFUNCTION(BlueprintPure, Category = "Wallet", FieldNotify)
	float GetAnimatedTokens() const { return AnimatedTokens; }

	UFUNCTION(BlueprintPure, Category = "Wallet", FieldNotify)
	float GetAnimatedExperience() const { return AnimatedExperience; }


	// Animation control
	UFUNCTION(BlueprintCallable, Category = "Wallet")
	void AnimateValueChange(ERewardType RewardType, int32 OldValue, int32 NewValue);

	UFUNCTION(BlueprintCallable, Category = "Wallet")
	void SetAnimationDuration(float Duration) { AnimationDuration = Duration; }

	// Refresh from model
	UFUNCTION(BlueprintCallable, Category = "Wallet")
	void RefreshFromModel();

	// MVVM Text Properties (for direct binding)
	UFUNCTION(BlueprintPure, Category = "Wallet", FieldNotify)
	FText GetCoinsTextMVVM() const;

	UFUNCTION(BlueprintPure, Category = "Wallet", FieldNotify)
	FText GetGemsTextMVVM() const;

	UFUNCTION(BlueprintPure, Category = "Wallet", FieldNotify)
	FText GetTokensTextMVVM() const;

	UFUNCTION(BlueprintPure, Category = "Wallet", FieldNotify)
	FText GetExperienceTextMVVM() const;
	
	// Generic text getter for any reward type
	UFUNCTION(BlueprintPure, Category = "Wallet")
	FText GetRewardTypeTextMVVM(ERewardType RewardType) const;

protected:
	virtual void OnInitialize() override;
	virtual void OnShutdown() override;

private:
	// Model reference
	UPROPERTY()
	TObjectPtr<UPlayerWalletModel> WalletModel;

	// Animated values for smooth transitions
	UPROPERTY(FieldNotify)
	float AnimatedCoins = 0.0f;

	UPROPERTY(FieldNotify)
	float AnimatedGems = 0.0f;

	UPROPERTY(FieldNotify)
	float AnimatedTokens = 0.0f;

	UPROPERTY(FieldNotify)
	float AnimatedExperience = 0.0f;

	// Animation state
	struct FAnimationData
	{
		float StartValue = 0.0f;
		float TargetValue = 0.0f;
		float CurrentTime = 0.0f;
		bool bIsAnimating = false;
		ERewardType RewardType = ERewardType::Coins;
	};

	FAnimationData CoinsAnimation;
	FAnimationData GemsAnimation;
	FAnimationData TokensAnimation;
	FAnimationData ExperienceAnimation;

	// Animation settings
	UPROPERTY(EditAnywhere, Category = "Animation")
	float AnimationDuration = 1.0f;

	UPROPERTY(EditAnywhere, Category = "Animation")
	UCurveFloat* AnimationCurve;

	// Timer handles
	FTimerHandle AnimationTimerHandle;

	// Animation methods
	void StartAnimation(ERewardType RewardType, float StartValue, float TargetValue);
	void UpdateAnimations();
	void OnAnimationTick();
	float GetAnimationProgress(float CurrentTime) const;
	void SetAnimatedValue(ERewardType RewardType, float Value);
	float* GetAnimatedValuePtr(ERewardType RewardType);
	FAnimationData* GetAnimationData(ERewardType RewardType);
	void BroadcastRewardTypeChanges(ERewardType RewardType);
	
	// Helper method to get reward type data
	const FRewardTypeData* GetRewardTypeData(ERewardType RewardType) const;

	// Model event handlers
	UFUNCTION()
	void OnWalletModelChanged();

	// Helper methods
	FText FormatCurrencyValue(int32 Value) const;
	void BroadcastMVVMFieldChanges();
};
