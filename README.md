# UE5 Daily Rewards System

Rewards system for Unreal Engine 5 using MVVM architecture, featuring a modern UI, animations, and comprehensive save/load functionality.

### Core Features
- **7-Day Reward Cycle**: Complete weekly reward system with progressive rewards
- **Multiple Currency Types**: Coins, Gems, Tokens, and Experience Points
- **Reroll System**: Up to 3 rerolls per day to refresh available rewards
- **Save/Load System**: Persistent player progress with automatic daily reset detection
- **Animated UI**: Smooth transitions, glow effects, and visual feedback
- **MVVM Architecture**: Clean separation of concerns with proper data binding

### Demo Configuration
- **Current Day**: Day 3 (configurable)
- **Available Claims**: Days 1, 2, and 3 can be claimed

## 🏗️ Architecture

### MVVM Pattern Implementation
```
View (UI Widgets) ↔ ViewModel ↔ Service ↔ Model ↔ Data Storage
```

**Architecture Flow:**
- **ViewModel → Service**: ViewModels use Services for business logic
- **Service → Model**: Services update Models
- **Model → ViewModel**: ViewModels observe Model changes
- **ViewModel → View**: Views bind to ViewModel properties

### Project Structure
```
📁 Source/UMG_UI/
├── 📁 Core/
│   ├── 📁 Types/           # Data structures and enums
│   ├── 📁 Data/            # Data assets and configuration
│   └── 📁 Helpers/         # Utility classes and logging
├── 📁 Models/
│   ├── 📁 Player/          # PlayerWalletModel
│   └── 📁 Rewards/         # DailyRewardModel, DailyRewardsSystemModel
├── 📁 ViewModels/
│   ├── 📁 Base/            # BaseViewModel
│   ├── 📁 Main/            # DailyRewardsViewModel
│   ├── 📁 Card/            # DailyRewardCardViewModel
│   └── 📁 Wallet/          # PlayerWalletViewModel
├── 📁 UMG/
│   ├── 📁 Widgets/         # WDailyRewardCard, WPlayerWallet
│   ├── 📁 Views/           # WDailyRewardsMain
│   └── 📁 Components/      # WRerollButton, WClaimButton, WAnimatedBackground
├── 📁 Services/
│   ├── 📁 Base/            # BaseService
│   ├── DailyRewardsService.h/cpp
│   └── PlayerDataService.h/cpp
├── 📁 Subsystems/          # DailyRewardsSubsystem
├── 📁 GameModes/           # DailyRewardsGameMode
└── 📁 Controllers/         # DailyRewardsPlayerController
```

## 🚀 Quick Start
Set `DailyRewardsGameMode` as your default game mode in Project Settings or create a level with this game mode.

### Input Controls
- **R Key**: Toggle Daily Rewards UI
- **T Key**: Execute Reroll
- **1-7 Keys**: Claim rewards for specific days
- **Escape**: Close UI

## 📋 Class Documentation

### Core Components

#### Models (Base: UBaseModel)
- **`UPlayerWalletModel`**: Manages player currency balances with thread-safe updates
- **`UDailyRewardModel`**: Individual reward data and state management
- **`UDailyRewardsSystemModel`**: Overall system state (current day, reroll count, etc.)

#### ViewModels (Base: UMVVMViewModelBase)
- **`UDailyRewardsViewModel`**: Main coordinator for the entire system
- **`UDailyRewardCardViewModel`**: Individual card presentation logic and interactions
- **`UPlayerWalletViewModel`**: Wallet display and animated balance changes

#### Services (Base: UBaseService)
- **`UDailyRewardsService`**: Core business logic for rewards, validation, and model updates
- **`UPlayerDataService`**: Save/load functionality with data validation

#### Subsystems (Base: UGameInstanceSubsystem)
- **`UDailyRewardsSubsystem`**: Game-wide system management, UI coordination, and service orchestration

#### UI Widgets (Base: UUserWidget)
- **`UWDailyRewardsMain`**: Main container view with background and layout
- **`UWDailyRewardCard`**: Individual reward card widget with claim functionality
- **`UWPlayerWallet`**: Currency display widget with animated updates
- **`UWRerollButton`**: Reroll functionality widget with counter display
- **`UWAnimatedBackground`**: Dynamic background effects (Base: UBaseWidget)

### Key Classes

#### UDailyRewardsSubsystem (Base: UGameInstanceSubsystem)
Game-wide subsystem that manages the entire Daily Rewards system:
```cpp
// UI Management
void ShowDailyRewardsUI();
void HideDailyRewardsUI();
void ToggleDailyRewardsUI();

// System Initialization
void InitializeSystem();
void CreateMainViewModel();
void CreateCardViewModels();

// State Queries
int32 GetCurrentDay() const;
bool CanReroll() const;
FWalletData GetPlayerWalletData() const;
```

#### ADailyRewardsGameMode (Base: AGameModeBase)
Demonstrates integration with game systems:
```cpp
// UI Management
void ShowDailyRewardsUI();
void HideDailyRewardsUI();
void ToggleDailyRewardsUI();

// System Integration
virtual void BeginPlay() override;
void InitializeDailyRewardsSystem();
```

## 🎨 UI Features

### Visual Design
- **Dark Theme**: Modern, sleek appearance
- **Gradient Background**: Dynamic color schemes with shader material
- **Smooth Animations**: Transitions, reveals, and claim effects

### Reward Card States
- **Locked**: Future days (grayed out)
- **Available**: Current claimable rewards (glowing)
- **Claimed**: Already collected (checkmark overlay)

### Color Coding
- **Coins**: Gold/Yellow theme
- **Gems**: Magenta/Purple theme  
- **Tokens**: Cyan/Blue theme
- **Experience**: Green theme

## 💾 Save System

### Data Persistence
- **Automatic Saving**: Progress saved after each claim/reroll
- **Data Validation**: Ensures save data integrity
- **Backup System**: Prevents data loss

### Save Data Structure
```cpp
struct FPlayerSaveData
{
    FWalletData WalletData;        // Currency balances
    FSystemData SystemData;        // Reward states and progress
    int32 SaveVersion;             // Version for migration
};
```

## 🔧 Customization

### Reward Configuration
Modify `DailyRewardsDataAsset` to customize:
- Reward amounts and types
- Probability distributions

## 🧪 Testing
### Debug Features
- **Comprehensive Logging**: Detailed logs for all operations
- **On-Screen Messages**: Visual feedback for player actions

### Test Scenarios
1. **First Time User**: Clean save data initialization
2. **Daily Reset**: Midnight transition handling
3. **Claim Validation**: Proper state management
4. **Reroll Limits**: Maximum reroll enforcement
5. **Save/Load**: Data persistence verification


## 🔮 Future Enhancements
### Potential Features
- **Localization**: Multi-language support

### Technical Improvements
- **Unit Testing**: Automated test coverage
- **Interface Segregation**: Separate interfaces for different access levels

## 📄 License

This Daily Rewards system is provided as a  implementation example for Unreal Engine 5 projects. Feel free to use, modify, and extend it for your own projects.
