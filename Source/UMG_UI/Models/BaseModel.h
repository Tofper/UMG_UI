#pragma once

#include "CoreMinimal.h"
#include "BaseModel.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnModelChanged);

/**
 * Base class for all models, provides change notification system
 * Purpose: Parent class for all models
 */
UCLASS(BlueprintType, Blueprintable)
class UMG_UI_API UBaseModel : public UObject
{
    GENERATED_BODY()

public:
    UBaseModel();

    // Delegate for notifying observers when model changes
    UPROPERTY(BlueprintAssignable, Category = "Model Events")
    FOnModelChanged OnModelChanged;

protected:
    // Method to broadcast changes to observers
    UFUNCTION(BlueprintCallable, Category = "Model")
    void NotifyModelChanged();

    // Flag to track if model has been initialized
    UPROPERTY(BlueprintReadOnly, Category = "Model")
    bool bIsInitialized = false;

public:
    // Initialization method - override in derived classes
    UFUNCTION(BlueprintCallable, Category = "Model")
    virtual void Initialize();

    // Cleanup method - override in derived classes
    UFUNCTION(BlueprintCallable, Category = "Model")
    virtual void Shutdown();

    // Check if model is initialized
    UFUNCTION(BlueprintPure, Category = "Model")
    bool IsInitialized() const { return bIsInitialized; }
}; 