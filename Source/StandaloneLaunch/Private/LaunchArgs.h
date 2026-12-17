#pragma once

#include "CoreMinimal.h"

enum class ELaunchOptionType : uint8
{
	Flag,	// -log
	Int		// -ResX=960
};

/**
 * One entry per setting shown in the dropdown. To add a new setting, add a
 * row to GetOptions() in LaunchArgs.cpp - the UI, the argument line syncing
 * and the parsing are all driven from this table.
 */
struct FLaunchOption
{
	ELaunchOptionType Type;
	FString Token;		// "-log" for flags, "-ResX=" (with '=') for ints
	FString OffToken;	// optional flag written when unchecked, e.g. "-FULLSCREEN"
	FText Label;
	FText Tooltip;
};

namespace StandaloneLaunchArgs
{
	const TArray<FLaunchOption>& GetOptions();
	FString DefaultLine();

	TArray<FString> Tokenize(const FString& Line);

	bool HasFlag(const FString& Line, const FString& Flag);
	void SetFlag(FString& Line, const FString& Flag, bool bOn, const FString& OffFlag = FString());

	/** Returns empty string if the key is not present. */
	FString GetValue(const FString& Line, const FString& Key);
	/** Empty Value removes the key from the line. */
	void SetValue(FString& Line, const FString& Key, const FString& Value);
}
