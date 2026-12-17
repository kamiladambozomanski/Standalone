#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

class SWidget;

class FStandaloneLaunchModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	void RegisterMenus();
	void LaunchStandalone();
	bool ResolvePaths(FString& OutEditorExe, FString& OutProjectFile) const;
	TSharedRef<SWidget> BuildSettingsMenu();
};
