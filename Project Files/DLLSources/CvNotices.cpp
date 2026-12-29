#include "CvGameCoreDLL.h"
#include "CvNotices.h"
#include "CvGameAI.h"
#include "CvPlayerAI.h"
#include "CvMap.h"
#include "CvPlot.h"
#include "CvDLLInterfaceIFaceBase.h"

static const uint MAX_NOTICES = 60; // the oldest go first

std::vector<CvNotices::Notice> CvNotices::ms_aNotices;
bool CvNotices::ms_bTurnBeginning = false;
InterfaceMessageTypes CvNotices::ms_eLogType = NO_MESSAGE_TYPE;
int CvNotices::ms_iState = 0;

// the colour of the message, much paler: it is read on a dark ground
static CvString getTextColor(ColorTypes eColor)
{
	const int aiPlain[3] = { 235, 225, 200 };
	int aiColor[3] = { aiPlain[0], aiPlain[1], aiPlain[2] };
	if (static_cast<int>(eColor) >= 0 && static_cast<int>(eColor) < GC.getNumColorInfos())
	{
		const NiColorA& kColor = GC.getColorInfo(eColor).getColor();
		const float afColor[3] = { kColor.r, kColor.g, kColor.b };
		for (int i = 0; i < 3; ++i)
		{
			aiColor[i] = range((aiPlain[i] * 55 + static_cast<int>(afColor[i] * 255.0f) * 45) / 100, 0, 255);
		}
	}
	return CvString::format("%d,%d,%d", aiColor[0], aiColor[1], aiColor[2]);
}

bool CvNotices::isWaiting(PlayerTypes ePlayer, InterfaceMessageTypes eType)
{
	return eType == MESSAGE_TYPE_MAJOR_EVENT || (eType == MESSAGE_TYPE_MINOR_EVENT && (!GET_PLAYER(ePlayer).isTurnActive() || ms_bTurnBeginning));
}

bool CvNotices::add(PlayerTypes ePlayer, const CvWString& szText, int iX, int iY, LPCTSTR szSound, InterfaceMessageTypes eType, LPCSTR szIcon, ColorTypes eColor)
{
	if (ePlayer == NO_PLAYER || ePlayer != GC.getGameINLINE().getActivePlayer() || !GET_PLAYER(ePlayer).isHuman() || szText.empty())
	{
		return false;
	}
	if (!isWaiting(ePlayer, eType))
	{
		return false;
	}
	const bool bOwnTurn = GET_PLAYER(ePlayer).isTurnActive() && !ms_bTurnBeginning;

	for (uint i = 0; i < ms_aNotices.size(); ++i)
	{
		if (ms_aNotices[i].ePlayer == ePlayer && ms_aNotices[i].iX == iX && ms_aNotices[i].iY == iY && ms_aNotices[i].szText == szText)
		{
			return true; // it waits already
		}
	}

	if (szSound != NULL && szSound[0] != 0 && (eType == MESSAGE_TYPE_MAJOR_EVENT || bOwnTurn || ms_aNotices.empty()))
	{
		gDLL->getInterfaceIFace()->playGeneralSound(szSound);
	}

	Notice kNotice;
	kNotice.ePlayer = ePlayer;
	kNotice.szText = szText;
	kNotice.szIcon = szIcon != NULL ? szIcon : "";
	kNotice.szColor = getTextColor(eColor);
	kNotice.iX = iX;
	kNotice.iY = iY;
	if (ms_aNotices.size() >= MAX_NOTICES)
	{
		ms_aNotices.erase(ms_aNotices.begin());
	}
	ms_aNotices.push_back(kNotice);
	++ms_iState;
	return true;
}

void CvNotices::clear()
{
	ms_aNotices.clear();
	++ms_iState;
}

// the place in the list of all
int CvNotices::find(int iIndex)
{
	const PlayerTypes ePlayer = GC.getGameINLINE().getActivePlayer();
	for (uint i = 0; i < ms_aNotices.size(); ++i)
	{
		if (ms_aNotices[i].ePlayer == ePlayer && iIndex-- == 0)
		{
			return i;
		}
	}
	return -1;
}

int CvNotices::getNum()
{
	const PlayerTypes ePlayer = GC.getGameINLINE().getActivePlayer();
	int iNum = 0;
	for (uint i = 0; i < ms_aNotices.size(); ++i)
	{
		if (ms_aNotices[i].ePlayer == ePlayer)
		{
			++iNum;
		}
	}
	return iNum;
}

const CvNotices::Notice* CvNotices::get(int iIndex)
{
	const int iPlace = iIndex < 0 ? -1 : find(iIndex);
	return iPlace < 0 ? NULL : &ms_aNotices[iPlace];
}

void CvNotices::dismiss(int iIndex)
{
	if (iIndex < 0)
	{
		for (int iPlace = find(0); iPlace >= 0; iPlace = find(0))
		{
			ms_aNotices.erase(ms_aNotices.begin() + iPlace);
		}
	}
	else
	{
		const int iPlace = find(iIndex);
		if (iPlace >= 0)
		{
			ms_aNotices.erase(ms_aNotices.begin() + iPlace);
		}
	}
	++ms_iState;
}

void CvNotices::lookAt(int iIndex)
{
	const Notice* pNotice = get(iIndex);
	if (pNotice != NULL)
	{
		const CvPlot* pPlot = GC.getMap().plot(pNotice->iX, pNotice->iY);
		if (pPlot != NULL)
		{
			gDLL->getInterfaceIFace()->lookAt(pPlot->getPoint(), CAMERALOOKAT_NORMAL);
		}
	}
}
