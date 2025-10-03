#include "DailyRewardsTypes.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

// This file contains implementation for DailyRewardsTypes

// JSON serialization for FPlayerSaveData
FString FPlayerSaveData::ToJsonString() const
{
	TSharedPtr<FJsonObject> JsonObject = MakeShareable(new FJsonObject);
	
	// Serialize wallet data
	TSharedPtr<FJsonObject> WalletObject = MakeShareable(new FJsonObject);
	WalletObject->SetNumberField(TEXT("Coins"), WalletData.Coins);
	WalletObject->SetNumberField(TEXT("Gems"), WalletData.Gems);
	WalletObject->SetNumberField(TEXT("Tokens"), WalletData.Tokens);
	WalletObject->SetNumberField(TEXT("Experience"), WalletData.Experience);
	JsonObject->SetObjectField(TEXT("WalletData"), WalletObject);
	
	// Serialize system data
	JsonObject->SetNumberField(TEXT("CurrentDay"), CurrentDay);
	JsonObject->SetNumberField(TEXT("RerollsUsed"), RerollsUsed);
	JsonObject->SetStringField(TEXT("LastClaimTimeTicks"), FString::Printf(TEXT("%lld"), LastClaimTimeTicks));
	
	// Serialize daily rewards array
	TArray<TSharedPtr<FJsonValue>> RewardsArray;
	for (const FDailyReward& Reward : DailyRewards)
	{
		TSharedPtr<FJsonObject> RewardObject = MakeShareable(new FJsonObject);
		RewardObject->SetNumberField(TEXT("Day"), Reward.Day);
		RewardObject->SetNumberField(TEXT("Type"), static_cast<int32>(Reward.Type));
		RewardObject->SetNumberField(TEXT("Amount"), Reward.Amount);
		RewardObject->SetNumberField(TEXT("State"), static_cast<int32>(Reward.State));
		RewardsArray.Add(MakeShareable(new FJsonValueObject(RewardObject)));
	}
	JsonObject->SetArrayField(TEXT("DailyRewards"), RewardsArray);
	
	// Convert to string
	FString OutputString;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutputString);
	FJsonSerializer::Serialize(JsonObject.ToSharedRef(), Writer);
	
	return OutputString;
}

bool FPlayerSaveData::FromJsonString(const FString& JsonString)
{
	// Reset to defaults first
	*this = FPlayerSaveData();
	
	// Parse JSON string
	TSharedPtr<FJsonObject> JsonObject;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonString);
	
	if (!FJsonSerializer::Deserialize(Reader, JsonObject) || !JsonObject.IsValid())
	{
		return false;
	}
	
	// Deserialize wallet data
	const TSharedPtr<FJsonObject>* WalletObjectPtr = nullptr;
	if (JsonObject->TryGetObjectField(TEXT("WalletData"), WalletObjectPtr))
	{
		(*WalletObjectPtr)->TryGetNumberField(TEXT("Coins"), WalletData.Coins);
		(*WalletObjectPtr)->TryGetNumberField(TEXT("Gems"), WalletData.Gems);
		(*WalletObjectPtr)->TryGetNumberField(TEXT("Tokens"), WalletData.Tokens);
		(*WalletObjectPtr)->TryGetNumberField(TEXT("Experience"), WalletData.Experience);
	}
	
	// Deserialize system data
	JsonObject->TryGetNumberField(TEXT("CurrentDay"), CurrentDay);
	JsonObject->TryGetNumberField(TEXT("RerollsUsed"), RerollsUsed);
	
	FString TicksString;
	if (JsonObject->TryGetStringField(TEXT("LastClaimTimeTicks"), TicksString))
	{
		LexFromString(LastClaimTimeTicks, *TicksString);
	}
	
	// Deserialize daily rewards array
	const TArray<TSharedPtr<FJsonValue>>* RewardsArrayPtr = nullptr;
	if (JsonObject->TryGetArrayField(TEXT("DailyRewards"), RewardsArrayPtr))
	{
		DailyRewards.Empty();
		for (const TSharedPtr<FJsonValue>& RewardValue : *RewardsArrayPtr)
		{
			const TSharedPtr<FJsonObject>& RewardObject = RewardValue->AsObject();
			if (RewardObject.IsValid())
			{
				FDailyReward Reward;
				RewardObject->TryGetNumberField(TEXT("Day"), Reward.Day);
				
				int32 TypeInt, StateInt;
				if (RewardObject->TryGetNumberField(TEXT("Type"), TypeInt))
				{
					Reward.Type = static_cast<ERewardType>(TypeInt);
				}
				if (RewardObject->TryGetNumberField(TEXT("Amount"), Reward.Amount))
				{
					// Amount parsed successfully
				}
				if (RewardObject->TryGetNumberField(TEXT("State"), StateInt))
				{
					Reward.State = static_cast<ERewardCardState>(StateInt);
				}
				
				DailyRewards.Add(Reward);
			}
		}
	}
	
	return IsValid();
} 