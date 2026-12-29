#pragma once

// Menfolk: the messages of weight stay on the screen of the map until the player clicks them away (CvMainInterface.updateNotices), they do not
// fade after some seconds. These are the major events, and the minor ones that happen while the others move or as the turn begins.
// What answers the player's own deeds in his turn, and the small news, fade as ever. The turn log keeps everything.
// Of the active player's screen only, nothing of this is part of the game or of a savegame
class CvNotices
{
public:
	struct Notice
	{
		PlayerTypes ePlayer;
		CvWString szText;
		CvString szIcon;
		CvString szColor; // "red,green,blue"
		int iX;
		int iY;
	};

	static bool add(PlayerTypes ePlayer, const CvWString& szText, int iX, int iY, LPCTSTR szSound, InterfaceMessageTypes eType, LPCSTR szIcon, ColorTypes eColor); // true: it waits for a click, the game need not show it
	static bool isWaiting(PlayerTypes ePlayer, InterfaceMessageTypes eType); // of the kind that waits for a click
	static void setTurnBeginning(bool bBeginning) { ms_bTurnBeginning = bBeginning; }
	static void setLogType(InterfaceMessageTypes eType) { ms_eLogType = eType; } // the kind of the message now on its way into the turn log
	static InterfaceMessageTypes getLogType() { return ms_eLogType; }
	static void clear();

	// those of the active player
	static int getNum();
	static const Notice* get(int iIndex);
	static void dismiss(int iIndex); // -1: all
	static void lookAt(int iIndex);
	static int getState() { return ms_iState; } // another number after every change

private:
	static int find(int iIndex);

	static std::vector<Notice> ms_aNotices;
	static bool ms_bTurnBeginning;
	static InterfaceMessageTypes ms_eLogType;
	static int ms_iState;
};
