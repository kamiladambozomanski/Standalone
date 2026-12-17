#include "LaunchArgs.h"

#define LOCTEXT_NAMESPACE "StandaloneLaunchArgs"

namespace StandaloneLaunchArgs
{
	const TArray<FLaunchOption>& GetOptions()
	{
		static const TArray<FLaunchOption> Options =
		{
			{ ELaunchOptionType::Flag, TEXT("-WINDOWED"), TEXT("-FULLSCREEN"),
				LOCTEXT("Windowed", "Windowed"),
				LOCTEXT("WindowedTip", "Run in a window (-WINDOWED). Unchecked writes -FULLSCREEN.") },

			{ ELaunchOptionType::Int, TEXT("-ResX="), FString(),
				LOCTEXT("ResX", "Resolution X"),
				LOCTEXT("ResXTip", "Window width in pixels (-ResX=). Leave empty to use the default.") },

			{ ELaunchOptionType::Int, TEXT("-ResY="), FString(),
				LOCTEXT("ResY", "Resolution Y"),
				LOCTEXT("ResYTip", "Window height in pixels (-ResY=). Leave empty to use the default.") },

			{ ELaunchOptionType::Int, TEXT("-WinX="), FString(),
				LOCTEXT("WinX", "Window position X"),
				LOCTEXT("WinXTip", "Left edge of the window on screen (-WinX=). Handy for placing it beside the editor.") },

			{ ELaunchOptionType::Int, TEXT("-WinY="), FString(),
				LOCTEXT("WinY", "Window position Y"),
				LOCTEXT("WinYTip", "Top edge of the window on screen (-WinY=).") },

			{ ELaunchOptionType::Flag, TEXT("-log"), FString(),
				LOCTEXT("Log", "Show log window"),
				LOCTEXT("LogTip", "Opens the console log window alongside the game (-log).") },

			{ ELaunchOptionType::Flag, TEXT("-nosound"), FString(),
				LOCTEXT("Mute", "Mute audio"),
				LOCTEXT("MuteTip", "Disables audio output (-nosound).") },
		};
		return Options;
	}

	FString DefaultLine()
	{
		return TEXT("-ResX=960 -ResY=540 -log -WINDOWED");
	}

	TArray<FString> Tokenize(const FString& Line)
	{
		TArray<FString> Out;
		FString Current;
		bool bInQuotes = false;
		for (const TCHAR C : Line)
		{
			if (C == TEXT('"'))
			{
				bInQuotes = !bInQuotes;
				Current.AppendChar(C);
			}
			else if (FChar::IsWhitespace(C) && !bInQuotes)
			{
				if (!Current.IsEmpty())
				{
					Out.Add(Current);
					Current.Reset();
				}
			}
			else
			{
				Current.AppendChar(C);
			}
		}
		if (!Current.IsEmpty())
		{
			Out.Add(Current);
		}
		return Out;
	}

	static FString Join(const TArray<FString>& Tokens)
	{
		return FString::Join(Tokens, TEXT(" "));
	}

	bool HasFlag(const FString& Line, const FString& Flag)
	{
		for (const FString& T : Tokenize(Line))
		{
			if (T.Equals(Flag, ESearchCase::IgnoreCase))
			{
				return true;
			}
		}
		return false;
	}

	void SetFlag(FString& Line, const FString& Flag, bool bOn, const FString& OffFlag)
	{
		TArray<FString> Tokens = Tokenize(Line);
		const FString& ToRemove = bOn ? OffFlag : Flag;
		const FString& ToKeep = bOn ? Flag : OffFlag;

		if (!ToRemove.IsEmpty())
		{
			Tokens.RemoveAll([&ToRemove](const FString& T) { return T.Equals(ToRemove, ESearchCase::IgnoreCase); });
		}

		if (!ToKeep.IsEmpty())
		{
			bool bSeen = false;
			Tokens.RemoveAll([&ToKeep, &bSeen](const FString& T)
			{
				if (T.Equals(ToKeep, ESearchCase::IgnoreCase))
				{
					if (bSeen) { return true; } // drop duplicates
					bSeen = true;
				}
				return false;
			});
			if (!bSeen)
			{
				Tokens.Add(ToKeep);
			}
		}

		Line = Join(Tokens);
	}

	FString GetValue(const FString& Line, const FString& Key)
	{
		for (const FString& T : Tokenize(Line))
		{
			if (T.StartsWith(Key, ESearchCase::IgnoreCase))
			{
				return T.Mid(Key.Len());
			}
		}
		return FString();
	}

	void SetValue(FString& Line, const FString& Key, const FString& Value)
	{
		const TArray<FString> Tokens = Tokenize(Line);
		TArray<FString> Out;
		bool bPlaced = false;

		for (const FString& T : Tokens)
		{
			if (T.StartsWith(Key, ESearchCase::IgnoreCase))
			{
				// Replace the first occurrence in place, drop any duplicates.
				if (!bPlaced && !Value.IsEmpty())
				{
					Out.Add(Key + Value);
					bPlaced = true;
				}
				continue;
			}
			Out.Add(T);
		}

		if (!bPlaced && !Value.IsEmpty())
		{
			Out.Add(Key + Value);
		}

		Line = Join(Out);
	}
}

#undef LOCTEXT_NAMESPACE
