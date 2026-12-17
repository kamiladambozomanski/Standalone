#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "StandaloneLaunchSettings.generated.h"

/**
 * Per-user, per-project settings. Stored in
 *   <Project>/Saved/Config/WindowsEditor/EditorPerProjectUserSettings.ini
 * which is local to each machine and not source controlled, so every
 * teammate has their own values.
 */
UCLASS(config = EditorPerProjectUserSettings, meta = (DisplayName = "Standalone Launch"))
class STANDALONELAUNCH_API UStandaloneLaunchSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UStandaloneLaunchSettings();

	/** Everything passed after the .uproject. "-game" is added automatically if missing.
	 *  The dropdown checkboxes/fields edit this line, and you can edit it by hand too. */
	UPROPERTY(config, EditAnywhere, Category = "Launch")
	FString ArgumentLine;

	/** Standalone reads from disk, so dirty assets/maps won't show up unless saved. */
	UPROPERTY(config, EditAnywhere, Category = "Launch")
	bool bPromptToSaveBeforeLaunch = true;

	virtual FName GetContainerName() const override { return TEXT("Editor"); }
	virtual FName GetCategoryName() const override { return TEXT("Plugins"); }

	static UStandaloneLaunchSettings* Get() { return GetMutableDefault<UStandaloneLaunchSettings>(); }

	void SetArgumentLine(const FString& NewLine);
	void SetPromptToSave(bool bNewValue);
	void ResetToDefaults();
};
