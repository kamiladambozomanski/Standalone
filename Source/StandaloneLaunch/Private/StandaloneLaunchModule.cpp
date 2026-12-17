#include "StandaloneLaunchModule.h"

#include "LaunchArgs.h"
#include "StandaloneLaunchSettings.h"
#include "StandaloneLaunchStyle.h"

#include "FileHelpers.h"
#include "HAL/PlatformProcess.h"
#include "Misc/Paths.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "ToolMenus.h"
#include "ToolMenu.h"
#include "ToolMenuSection.h"
#include "ToolMenuEntry.h"
#include "Styling/AppStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "StandaloneLaunch"

IMPLEMENT_MODULE(FStandaloneLaunchModule, StandaloneLaunch)

static void ShowToast(const FText& Text, bool bSuccess)
{
	FNotificationInfo Info(Text);
	Info.ExpireDuration = bSuccess ? 2.5f : 6.f;
	Info.bUseLargeFont = false;
	TSharedPtr<SNotificationItem> Item = FSlateNotificationManager::Get().AddNotification(Info);
	if (Item.IsValid())
	{
		Item->SetCompletionState(bSuccess ? SNotificationItem::CS_Success : SNotificationItem::CS_Fail);
	}
}

void FStandaloneLaunchModule::StartupModule()
{
	FStandaloneLaunchStyle::Initialize();
	UToolMenus::RegisterStartupCallback(
		FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FStandaloneLaunchModule::RegisterMenus));
}

void FStandaloneLaunchModule::ShutdownModule()
{
	UToolMenus::UnRegisterStartupCallback(this);
	UToolMenus::UnregisterOwner(this);
	FStandaloneLaunchStyle::Shutdown();
}

void FStandaloneLaunchModule::RegisterMenus()
{
	FToolMenuOwnerScoped OwnerScoped(this);

	UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.LevelEditorToolBar.PlayToolBar");
	FToolMenuSection& Section = Menu->FindOrAddSection("PlayGameExtensions");

	Section.AddEntry(FToolMenuEntry::InitToolBarButton(
		"StandaloneLaunch.Launch",
		FUIAction(FExecuteAction::CreateRaw(this, &FStandaloneLaunchModule::LaunchStandalone)),
		LOCTEXT("LaunchLabel", "Standalone"),
		LOCTEXT("LaunchTip", "Launch this project as a standalone game process using your saved launch arguments."),
		FSlateIcon(FStandaloneLaunchStyle::GetStyleSetName(), "StandaloneLaunch.Launch")));

	Section.AddEntry(FToolMenuEntry::InitComboButton(
		"StandaloneLaunch.Settings",
		FUIAction(),
		FNewToolMenuChoice(FOnGetContent::CreateRaw(this, &FStandaloneLaunchModule::BuildSettingsMenu)),
		LOCTEXT("SettingsLabel", "Launch Settings"),
		LOCTEXT("SettingsTip", "Standalone launch settings and arguments"),
		FSlateIcon(FStandaloneLaunchStyle::GetStyleSetName(), "StandaloneLaunch.Menu")));
}

bool FStandaloneLaunchModule::ResolvePaths(FString& OutEditorExe, FString& OutProjectFile) const
{
	// Engine: the editor executable that is running right now.
	OutEditorExe = FPaths::ConvertRelativePathToFull(FPlatformProcess::ExecutablePath());
	if (!FPaths::FileExists(OutEditorExe))
	{
		OutEditorExe = FPaths::ConvertRelativePathToFull(
			FPaths::EngineDir() / TEXT("Binaries") / FPlatformProcess::GetBinariesSubdirectory() / TEXT("UnrealEditor.exe"));
	}

	// Project: the .uproject that is currently open.
	OutProjectFile = FPaths::ConvertRelativePathToFull(FPaths::GetProjectFilePath());

	FPaths::MakePlatformFilename(OutEditorExe);
	FPaths::MakePlatformFilename(OutProjectFile);

	return FPaths::FileExists(OutEditorExe) && FPaths::FileExists(OutProjectFile);
}

void FStandaloneLaunchModule::LaunchStandalone()
{
	const UStandaloneLaunchSettings* Settings = UStandaloneLaunchSettings::Get();

	FString EditorExe, ProjectFile;
	if (!ResolvePaths(EditorExe, ProjectFile))
	{
		ShowToast(LOCTEXT("PathsFailed", "Standalone Launch: couldn't locate the editor executable or the .uproject."), false);
		return;
	}

	if (Settings->bPromptToSaveBeforeLaunch)
	{
		// Returns false if the user cancels the save dialog.
		const bool bContinue = FEditorFileUtils::SaveDirtyPackages(
			/*bPromptUserToSave*/ true, /*bSaveMapPackages*/ true, /*bSaveContentPackages*/ true,
			/*bFastSave*/ false, /*bNotifyNoPackagesSpecified*/ false, /*bCanBeDeclined*/ true);
		if (!bContinue)
		{
			return;
		}
	}

	FString Args = Settings->ArgumentLine.TrimStartAndEnd();
	if (!StandaloneLaunchArgs::HasFlag(Args, TEXT("-game")))
	{
		Args = TEXT("-game ") + Args;
	}

	const FString Params = FString::Printf(TEXT("\"%s\" %s"), *ProjectFile, *Args);

	FProcHandle Handle = FPlatformProcess::CreateProc(
		*EditorExe, *Params,
		/*bLaunchDetached*/ true, /*bLaunchHidden*/ false, /*bLaunchReallyHidden*/ false,
		/*OutProcessID*/ nullptr, /*PriorityModifier*/ 0,
		/*WorkingDirectory*/ nullptr, /*PipeWriteChild*/ nullptr, /*PipeReadChild*/ nullptr);

	if (Handle.IsValid())
	{
		FPlatformProcess::CloseProc(Handle); // detached - we don't track it
		UE_LOG(LogTemp, Log, TEXT("StandaloneLaunch: %s %s"), *EditorExe, *Params);
		ShowToast(LOCTEXT("Launched", "Launching standalone..."), true);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("StandaloneLaunch: failed to start %s %s"), *EditorExe, *Params);
		ShowToast(LOCTEXT("LaunchFailed", "Standalone Launch: failed to start the process. See Output Log."), false);
	}
}

TSharedRef<SWidget> FStandaloneLaunchModule::BuildSettingsMenu()
{
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);

	// ---- Data-driven options (see LaunchArgs.cpp) ----
	for (const FLaunchOption& Opt : StandaloneLaunchArgs::GetOptions())
	{
		const FString Token = Opt.Token;
		const FString OffToken = Opt.OffToken;

		if (Opt.Type == ELaunchOptionType::Flag)
		{
			Box->AddSlot().AutoHeight().Padding(0.f, 3.f)
			[
				SNew(SCheckBox)
				.ToolTipText(Opt.Tooltip)
				.IsChecked_Lambda([Token]()
				{
					return StandaloneLaunchArgs::HasFlag(UStandaloneLaunchSettings::Get()->ArgumentLine, Token)
						? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
				})
				.OnCheckStateChanged_Lambda([Token, OffToken](ECheckBoxState State)
				{
					UStandaloneLaunchSettings* S = UStandaloneLaunchSettings::Get();
					FString Line = S->ArgumentLine;
					StandaloneLaunchArgs::SetFlag(Line, Token, State == ECheckBoxState::Checked, OffToken);
					S->SetArgumentLine(Line);
				})
				[
					SNew(STextBlock).Text(Opt.Label)
				]
			];
		}
		else
		{
			Box->AddSlot().AutoHeight().Padding(0.f, 3.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(0.5f).VAlign(VAlign_Center)
				[
					SNew(STextBlock).Text(Opt.Label).ToolTipText(Opt.Tooltip)
				]
				+ SHorizontalBox::Slot().FillWidth(0.5f)
				[
					SNew(SEditableTextBox)
					.HintText(LOCTEXT("DefaultHint", "default"))
					.ToolTipText(Opt.Tooltip)
					.Text_Lambda([Token]()
					{
						return FText::FromString(StandaloneLaunchArgs::GetValue(UStandaloneLaunchSettings::Get()->ArgumentLine, Token));
					})
					.OnVerifyTextChanged_Lambda([](const FText& NewText, FText& OutError)
					{
						for (const TCHAR C : NewText.ToString())
						{
							if (!FChar::IsDigit(C))
							{
								OutError = LOCTEXT("NumbersOnly", "Numbers only");
								return false;
							}
						}
						return true;
					})
					.OnTextCommitted_Lambda([Token](const FText& NewText, ETextCommit::Type)
					{
						UStandaloneLaunchSettings* S = UStandaloneLaunchSettings::Get();
						FString Line = S->ArgumentLine;
						StandaloneLaunchArgs::SetValue(Line, Token, NewText.ToString().TrimStartAndEnd());
						S->SetArgumentLine(Line);
					})
				]
			];
		}
	}

	// ---- Non-argument option ----
	Box->AddSlot().AutoHeight().Padding(0.f, 3.f)
	[
		SNew(SCheckBox)
		.ToolTipText(LOCTEXT("SaveTip", "Standalone reads from disk, so unsaved maps/assets won't appear unless saved first."))
		.IsChecked_Lambda([]()
		{
			return UStandaloneLaunchSettings::Get()->bPromptToSaveBeforeLaunch ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
		})
		.OnCheckStateChanged_Lambda([](ECheckBoxState State)
		{
			UStandaloneLaunchSettings::Get()->SetPromptToSave(State == ECheckBoxState::Checked);
		})
		[
			SNew(STextBlock).Text(LOCTEXT("SaveFirst", "Prompt to save before launching"))
		]
	];

	Box->AddSlot().AutoHeight().Padding(0.f, 6.f)[ SNew(SSeparator) ];

	// ---- Argument line ----
	Box->AddSlot().AutoHeight().Padding(0.f, 2.f)
	[
		SNew(STextBlock)
		.Text(LOCTEXT("ArgsLabel", "Arguments  (-game is added automatically)"))
	];
	Box->AddSlot().AutoHeight().Padding(0.f, 2.f)
	[
		SNew(SEditableTextBox)
		.HintText(LOCTEXT("ArgsHint", "-ResX=960 -ResY=540 -log -WINDOWED"))
		.ToolTipText(LOCTEXT("ArgsTip", "Edit freely and press Enter. The checkboxes and fields above stay in sync with this line."))
		.Text_Lambda([]() { return FText::FromString(UStandaloneLaunchSettings::Get()->ArgumentLine); })
		.OnTextCommitted_Lambda([](const FText& NewText, ETextCommit::Type)
		{
			UStandaloneLaunchSettings::Get()->SetArgumentLine(NewText.ToString().TrimStartAndEnd());
		})
	];

	Box->AddSlot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f).HAlign(HAlign_Right)
	[
		SNew(SButton)
		.Text(LOCTEXT("Reset", "Reset to defaults"))
		.OnClicked_Lambda([]()
		{
			UStandaloneLaunchSettings::Get()->ResetToDefaults();
			return FReply::Handled();
		})
	];

	return SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("Menu.Background"))
		.Padding(10.f)
		[
			SNew(SBox).WidthOverride(380.f)
			[
				Box
			]
		];
}

#undef LOCTEXT_NAMESPACE
