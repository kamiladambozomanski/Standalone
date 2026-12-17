#include "StandaloneLaunchStyle.h"
#include "Styling/SlateStyleRegistry.h"
#include "Styling/SlateTypes.h"
#include "Brushes/SlateImageBrush.h"
#include "Interfaces/IPluginManager.h"

TSharedPtr<FSlateStyleSet> FStandaloneLaunchStyle::StyleInstance;

FName FStandaloneLaunchStyle::GetStyleSetName()
{
	return TEXT("StandaloneLaunchStyle");
}

void FStandaloneLaunchStyle::Initialize()
{
	if (StyleInstance.IsValid())
	{
		return;
	}

	StyleInstance = MakeShared<FSlateStyleSet>(GetStyleSetName());

	const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("StandaloneLaunch"));
	if (Plugin.IsValid())
	{
		StyleInstance->SetContentRoot(Plugin->GetBaseDir() / TEXT("Resources"));
	}

	const FVector2f Icon20(20.f, 20.f);
	StyleInstance->Set("StandaloneLaunch.Launch",
		new FSlateVectorImageBrush(StyleInstance->RootToContentDir(TEXT("LaunchStandalone"), TEXT(".svg")), Icon20));
	StyleInstance->Set("StandaloneLaunch.Menu",
		new FSlateVectorImageBrush(StyleInstance->RootToContentDir(TEXT("Menu"), TEXT(".svg")), Icon20));

	FSlateStyleRegistry::RegisterSlateStyle(*StyleInstance);
}

void FStandaloneLaunchStyle::Shutdown()
{
	if (StyleInstance.IsValid())
	{
		FSlateStyleRegistry::UnRegisterSlateStyle(*StyleInstance);
		StyleInstance.Reset();
	}
}