#pragma once

#include "CoreMinimal.h"

// Declare custom log category for Daily Rewards system
DECLARE_LOG_CATEGORY_EXTERN(LogDailyRewards, Log, All);

// Global debug logging state (avoid dependency on UDailyRewardsHelperLibrary)
extern bool GbDailyRewardsDebugLoggingEnabled;

// Optimized logging macros that can be disabled in shipping builds
#if UE_BUILD_SHIPPING
	#define DAILY_REWARDS_LOG(Verbosity, Format, ...)
	#define DAILY_REWARDS_LOG_INFO(Format, ...)
	#define DAILY_REWARDS_LOG_WARNING(Format, ...)
	#define DAILY_REWARDS_LOG_ERROR(Format, ...)
	#define DAILY_REWARDS_LOG_VERBOSE(Format, ...)
	#define DAILY_REWARDS_LOG_DYNAMIC(Verbosity, Message)
	#define DAILY_REWARDS_LOG_INFO_DYNAMIC(Message)
	#define DAILY_REWARDS_LOG_WARNING_DYNAMIC(Message)
	#define DAILY_REWARDS_LOG_ERROR_DYNAMIC(Message)
	#define DAILY_REWARDS_LOG_VERBOSE_DYNAMIC(Message)
	#define DAILY_REWARDS_LOG_VIEWMODEL_DYNAMIC(Message)
	#define DAILY_REWARDS_LOG_SERVICE_DYNAMIC(Message)
	#define DAILY_REWARDS_LOG_WIDGET_DYNAMIC(Message)
#else
	#define DAILY_REWARDS_LOG(Verbosity, Format, ...) \
		do { \
			if (GbDailyRewardsDebugLoggingEnabled) { \
				UE_LOG(LogDailyRewards, Verbosity, Format, ##__VA_ARGS__); \
			} \
		} while(0)

	#define DAILY_REWARDS_LOG_INFO(Format, ...) \
		DAILY_REWARDS_LOG(Log, Format, ##__VA_ARGS__)

	#define DAILY_REWARDS_LOG_WARNING(Format, ...) \
		DAILY_REWARDS_LOG(Warning, Format, ##__VA_ARGS__)

	#define DAILY_REWARDS_LOG_ERROR(Format, ...) \
		DAILY_REWARDS_LOG(Error, Format, ##__VA_ARGS__)

	#define DAILY_REWARDS_LOG_VERBOSE(Format, ...) \
		DAILY_REWARDS_LOG(VeryVerbose, Format, ##__VA_ARGS__)

	// Dynamic logging macros for FString messages
	#define DAILY_REWARDS_LOG_DYNAMIC(Verbosity, Message) \
		do { \
			if (GbDailyRewardsDebugLoggingEnabled) { \
				UE_LOG(LogDailyRewards, Verbosity, TEXT("%s"), *Message); \
			} \
		} while(0)

	#define DAILY_REWARDS_LOG_INFO_DYNAMIC(Message) \
		DAILY_REWARDS_LOG_DYNAMIC(Log, Message)

	#define DAILY_REWARDS_LOG_WARNING_DYNAMIC(Message) \
		DAILY_REWARDS_LOG_DYNAMIC(Warning, Message)

	#define DAILY_REWARDS_LOG_ERROR_DYNAMIC(Message) \
		DAILY_REWARDS_LOG_DYNAMIC(Error, Message)

	#define DAILY_REWARDS_LOG_VERBOSE_DYNAMIC(Message) \
		DAILY_REWARDS_LOG_DYNAMIC(VeryVerbose, Message)

	// Specific category logging macros for dynamic strings
	#define DAILY_REWARDS_LOG_VIEWMODEL_DYNAMIC(Message) \
		DAILY_REWARDS_LOG_DYNAMIC(Log, Message)
	#define DAILY_REWARDS_LOG_SERVICE_DYNAMIC(Message) \
		DAILY_REWARDS_LOG_DYNAMIC(Log, Message)
	#define DAILY_REWARDS_LOG_WIDGET_DYNAMIC(Message) \
		DAILY_REWARDS_LOG_DYNAMIC(Log, Message)
#endif

// Performance-critical logging that should always be available
#define DAILY_REWARDS_LOG_CRITICAL(Format, ...) \
	UE_LOG(LogDailyRewards, Error, Format, ##__VA_ARGS__)

// Conditional logging for specific components
#define DAILY_REWARDS_LOG_VIEWMODEL(Format, ...) \
	DAILY_REWARDS_LOG_INFO(TEXT("[ViewModel] ") Format, ##__VA_ARGS__)

#define DAILY_REWARDS_LOG_WIDGET(Format, ...) \
	DAILY_REWARDS_LOG_INFO(TEXT("[Widget] ") Format, ##__VA_ARGS__)

#define DAILY_REWARDS_LOG_SERVICE(Format, ...) \
	DAILY_REWARDS_LOG_INFO(TEXT("[Service] ") Format, ##__VA_ARGS__)

#define DAILY_REWARDS_LOG_MODEL(Format, ...) \
	DAILY_REWARDS_LOG_INFO(TEXT("[Model] ") Format, ##__VA_ARGS__)
