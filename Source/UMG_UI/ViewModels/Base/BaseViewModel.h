#pragma once

#include "CoreMinimal.h"
#include "MVVMViewModelBase.h"
#include "BaseViewModel.generated.h"

/**
 * Base class for all ViewModels in the Daily Rewards system
 * Provides common functionality for MVVM binding and lifecycle management
 */
UCLASS(BlueprintType, Blueprintable)
class UMG_UI_API UBaseViewModel : public UMVVMViewModelBase
{
	GENERATED_BODY()

public:
	UBaseViewModel();

	// Lifecycle methods
	UFUNCTION(BlueprintCallable, Category = "ViewModel")
	virtual void Initialize();

	UFUNCTION(BlueprintCallable, Category = "ViewModel")
	virtual void Shutdown();

	// Common state properties
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "ViewModel")
	bool bIsInitialized;

	UPROPERTY(BlueprintReadWrite, FieldNotify, Setter, Getter, Category = "ViewModel")
	bool bIsEnabled;

	// Getter and Setter for bIsEnabled
	void SetbIsEnabled(bool bNewEnabled);
	bool GetbIsEnabled() const { return bIsEnabled; }

protected:
	// Override in derived classes for custom initialization
	virtual void OnInitialize() {}
	virtual void OnShutdown() {}

}; 