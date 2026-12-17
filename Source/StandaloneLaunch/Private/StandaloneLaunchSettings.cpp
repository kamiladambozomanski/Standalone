#include "StandaloneLaunchSettings.h"
#include "LaunchArgs.h"

UStandaloneLaunchSettings::UStandaloneLaunchSettings()
{
	ArgumentLine = StandaloneLaunchArgs::DefaultLine();
}

void UStandaloneLaunchSettings::SetArgumentLine(const FString& NewLine)
{
	if (ArgumentLine != NewLine)
	{
		ArgumentLine = NewLine;
		SaveConfig();
	}
}

void UStandaloneLaunchSettings::SetPromptToSave(bool bNewValue)
{
	bPromptToSaveBeforeLaunch = bNewValue;
	SaveConfig();
}

void UStandaloneLaunchSettings::ResetToDefaults()
{
	ArgumentLine = StandaloneLaunchArgs::DefaultLine();
	bPromptToSaveBeforeLaunch = true;
	SaveConfig();
}
