#pragma once

#include "CoreMinimal.h"
#include "../BaseModel.h"
#include "UMG_UI/Core/Types/DailyRewardsTypes.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"
#include "PlayerWalletModel.generated.h"

/**
 * Manages player's currency balances and provides thread-safe updates
 * Inherits from UBaseModel
 * Observed by UPlayerWalletViewModel
 * Modified by UDailyRewardsService
 */
UCLASS(BlueprintType, Blueprintable)
class UMG_UI_API UPlayerWalletModel : public UBaseModel
{
	GENERATED_BODY()

public:
	UPlayerWalletModel();

	// Initialize with wallet data
	UFUNCTION(BlueprintCallable, Category = "Wallet Model")
	void InitializeWallet(const FWalletData& InitialData);

	// Currency getters
	UFUNCTION(BlueprintPure, Category = "Wallet Model")
	int32 GetCoins() const { return WalletData.Coins; }

	UFUNCTION(BlueprintPure, Category = "Wallet Model")
	int32 GetGems() const { return WalletData.Gems; }

	UFUNCTION(BlueprintPure, Category = "Wallet Model")
	int32 GetTokens() const { return WalletData.Tokens; }

	UFUNCTION(BlueprintPure, Category = "Wallet Model")
	int32 GetExperience() const { return WalletData.Experience; }

	UFUNCTION(BlueprintPure, Category = "Wallet Model")
	FWalletData GetWalletData() const { return WalletData; }

	// Currency setters with validation
	UFUNCTION(BlueprintCallable, Category = "Wallet Model")
	void SetCoins(int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Wallet Model")
	void SetGems(int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Wallet Model")
	void SetTokens(int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Wallet Model")
	void SetExperience(int32 Amount);

	// Currency addition methods
	UFUNCTION(BlueprintCallable, Category = "Wallet Model")
	void AddCoins(int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Wallet Model")
	void AddGems(int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Wallet Model")
	void AddTokens(int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Wallet Model")
	void AddExperience(int32 Amount);

	// Apply reward to appropriate currency
	UFUNCTION(BlueprintCallable, Category = "Wallet Model")
	void ApplyReward(ERewardType Type, int32 Amount);

	// Check if player can afford something
	UFUNCTION(BlueprintPure, Category = "Wallet Model")
	bool CanAfford(ERewardType Type, int32 Amount) const;

	// Spend currency (returns success)
	UFUNCTION(BlueprintCallable, Category = "Wallet Model")
	bool SpendCurrency(ERewardType Type, int32 Amount);

	// Get currency amount by type
	UFUNCTION(BlueprintPure, Category = "Wallet Model")
	int32 GetCurrencyAmount(ERewardType Type) const;

	// Update entire wallet data
	UFUNCTION(BlueprintCallable, Category = "Wallet Model")
	void UpdateWalletData(const FWalletData& NewData);

private:
	// Current wallet data
	UPROPERTY(BlueprintReadOnly, Category = "Wallet Model", meta = (AllowPrivateAccess = "true"))
	FWalletData WalletData;
};
