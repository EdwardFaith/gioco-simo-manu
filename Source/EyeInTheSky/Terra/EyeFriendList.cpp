// EYE IN THE SKY - (Claude di Simo) la lista amici. Vedi EyeFriendList.h.
#include "Terra/EyeFriendList.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	TSet<FString> GMarked;
	bool bGLoaded = false;
	bool bGOpen = false;
	int32 GSelected = 0;

	FString FriendFile() { return FPaths::ProjectSavedDir() / TEXT("amici-segnati.txt"); }

	void LoadOnce()
	{
		if (bGLoaded) { return; }
		bGLoaded = true;
		TArray<FString> Lines;
		if (FFileHelper::LoadFileToStringArray(Lines, *FriendFile()))
		{
			for (const FString& L : Lines) { if (!L.TrimStartAndEnd().IsEmpty()) { GMarked.Add(L.TrimStartAndEnd()); } }
		}
	}
}

namespace EyeFriendList
{
	bool IsMarked(const FString& Name)
	{
		LoadOnce();
		return GMarked.Contains(Name);
	}

	void Toggle(const FString& Name)
	{
		LoadOnce();
		if (GMarked.Contains(Name)) { GMarked.Remove(Name); } else { GMarked.Add(Name); }
		FFileHelper::SaveStringArrayToFile(GMarked.Array(), *FriendFile());
	}

	bool IsOpen() { return bGOpen; }
	void SetOpen(bool bOpen) { bGOpen = bOpen; }
	int32& Selected() { return GSelected; }
}
