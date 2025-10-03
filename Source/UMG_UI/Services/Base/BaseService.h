#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "UMG_UI/Core/Helpers/DailyRewardsLogging.h"
#include "BaseService.generated.h"

/**
 * Base class for all services, provides common service patterns
 * Purpose: Parent class for all services
 */
UCLASS(BlueprintType, Blueprintable)
class UMG_UI_API UBaseService : public UObject
{
    GENERATED_BODY()

public:
    UBaseService();

    // Initialization method - override in derived classes
    UFUNCTION(BlueprintCallable, Category = "Service")
    virtual void Initialize();

    // Cleanup method - override in derived classes
    UFUNCTION(BlueprintCallable, Category = "Service")
    virtual void Shutdown();

    // Check if service is initialized
    UFUNCTION(BlueprintPure, Category = "Service")
    bool IsInitialized() const { return bIsInitialized; }

    // Get service name for logging
    UFUNCTION(BlueprintPure, Category = "Service")
    virtual FString GetServiceName() const { return GetClass()->GetName(); }

protected:
    // Flag to track if service has been initialized
    UPROPERTY(BlueprintReadOnly, Category = "Service")
    bool bIsInitialized = false;

}; 