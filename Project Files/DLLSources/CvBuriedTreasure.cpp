#include "CvGameCoreDLL.h"
#include "CvBuriedTreasure.h"
#include "CvUnitAI.h"
#include "CvPlayerAI.h"
#include "CvTeamAI.h"
#include "CvGameAI.h"
#include "CvSelectionGroup.h"
#include "CvPopupInfo.h"
#include "CvDLLInterfaceIFaceBase.h"
#include "CvDLLPythonIFaceBase.h"
#include "CyArgsList.h"

static const int MAX_GROWTH = 200; // percent
static const int MAP_AFTER_TURNS = 10; // nobody hears of it sooner
static const int MAX_PIRATE_TREASURES = 3;

static int getSpeedPercent()
{
	return std::max(1, GC.getGameSpeedInfo(GC.getGameINLINE().getGameSpeedType()).getTrainPercent());
}

static void message(PlayerTypes ePlayer, const CvPlot& kPlot, const CvWString& szText, bool bMajor)
{
	const UnitTypes eTreasure = GET_PLAYER(ePlayer).getUnitType(UNITCLASS_TREASURE);
	gDLL->UI().addPlayerMessage(ePlayer, bMajor, GC.getEVENT_MESSAGE_TIME(), szText, "AS2D_POSITIVE_DINK", bMajor ? MESSAGE_TYPE_MAJOR_EVENT : MESSAGE_TYPE_MINOR_EVENT,
		eTreasure != NO_UNIT ? GC.getUnitInfo(eTreasure).getButton() : NULL, COLOR_WHITE, kPlot.getX_INLINE(), kPlot.getY_INLINE(), true, true);
}

// ---- the list ----

int CvBuriedTreasure::find(const CvPlot& kPlot, PlayerTypes ePlayer)
{
	const std::vector<int>& aiData = GC.getGameINLINE().getBuriedTreasures();
	const int iPlot = GC.getMap().plotNumINLINE(kPlot.getX_INLINE(), kPlot.getY_INLINE());
	for (int i = 0; i + NUM_DATA <= static_cast<int>(aiData.size()); i += NUM_DATA)
	{
		if (aiData[i + DATA_PLOT] != iPlot)
		{
			continue;
		}
		for (int j = 0; j < NUM_KNOWN; ++j)
		{
			if (aiData[i + DATA_KNOWN + j] == ePlayer + 1)
			{
				return i;
			}
		}
	}
	return -1;
}

int CvBuriedTreasure::getGrowth(int iIndex)
{
	const int iTurns = GC.getGameINLINE().getGameTurn() - GC.getGameINLINE().getBuriedTreasures()[iIndex + DATA_TURN];
	return range(iTurns * GC.getDefineINT("MENFOLK_TREASURE_GROWTH_PERCENT") * 100 / getSpeedPercent(), 0, MAX_GROWTH);
}

int CvBuriedTreasure::getValue(int iIndex)
{
	return GC.getGameINLINE().getBuriedTreasures()[iIndex + DATA_GOLD] * (100 + getGrowth(iIndex)) / 100;
}

void CvBuriedTreasure::add(const CvPlot& kPlot, int iGold, PlayerTypes ePlayer)
{
	std::vector<int>& aiData = GC.getGameINLINE().getBuriedTreasures();
	aiData.push_back(GC.getMap().plotNumINLINE(kPlot.getX_INLINE(), kPlot.getY_INLINE()));
	aiData.push_back(iGold);
	aiData.push_back(GC.getGameINLINE().getGameTurn());
	for (int j = 0; j < NUM_KNOWN; ++j)
	{
		aiData.push_back(j == 0 ? ePlayer + 1 : 0);
	}
}

// a sign on the map of the player at this computer
void CvBuriedTreasure::mark(const CvPlot& kPlot, PlayerTypes ePlayer, bool bAdd)
{
	if (ePlayer != GC.getGameINLINE().getActivePlayer())
	{
		return;
	}
	CyArgsList argsList;
	argsList.add(kPlot.getX_INLINE());
	argsList.add(kPlot.getY_INLINE());
	argsList.add(static_cast<int>(ePlayer));
	argsList.add(bAdd ? 1 : 0);
	long lResult = 0;
	gDLL->getPythonIFace()->callFunction(PYGameModule, "markBuriedTreasure", argsList.makeFunctionArgs(), &lResult);
}

// ---- to bury and to dig ----

bool CvBuriedTreasure::canBury(const CvUnit& kUnit, bool bTestVisible)
{
	const CvPlot* pPlot = kUnit.plot();
	if (GC.getDefineINT("MENFOLK_BURIED_TREASURE") == 0 || pPlot == NULL || !kUnit.getUnitInfo().isTreasure() || kUnit.getYieldStored() <= 0 || !kUnit.isOnMap_() || kUnit.isCargo() ||
		GET_PLAYER(kUnit.getOwnerINLINE()).isNative() || pPlot->isWater() || pPlot->isCity())
	{
		return false;
	}
	return bTestVisible || (kUnit.canMove() && find(*pPlot, kUnit.getOwnerINLINE()) < 0);
}

void CvBuriedTreasure::bury(CvUnit& kUnit)
{
	if (!canBury(kUnit, false))
	{
		return;
	}
	const PlayerTypes ePlayer = kUnit.getOwnerINLINE();
	const CvPlot& kPlot = *kUnit.plot();
	const int iGold = kUnit.getYieldStored();
	add(kPlot, iGold, ePlayer);
	mark(kPlot, ePlayer, true);
	message(ePlayer, kPlot, gDLL->getText("TXT_KEY_MENFOLK_TREASURE_BURIED", iGold), false);
	kUnit.setYieldStored(0);
	kUnit.kill(true);
}

static bool isBuccaneer(const CvUnit& kUnit)
{
	static const UnitClassTypes eClass = static_cast<UnitClassTypes>(GC.getInfoTypeForString("UNITCLASS_BUCCANNEER"));
	return eClass != NO_UNITCLASS && kUnit.getUnitClassType() == eClass;
}

bool CvBuriedTreasure::canDig(const CvUnit& kUnit, bool bTestVisible)
{
	const CvPlot* pPlot = kUnit.plot();
	if (!isBuccaneer(kUnit) || pPlot == NULL || !kUnit.isOnMap_() || kUnit.isCargo() || find(*pPlot, kUnit.getOwnerINLINE()) < 0)
	{
		return false;
	}
	return bTestVisible || kUnit.canMove();
}

void CvBuriedTreasure::dig(CvUnit& kUnit)
{
	if (!canDig(kUnit, false))
	{
		return;
	}
	const PlayerTypes ePlayer = kUnit.getOwnerINLINE();
	const CvPlot& kPlot = *kUnit.plot();
	const UnitTypes eTreasure = GET_PLAYER(ePlayer).getUnitType(UNITCLASS_TREASURE);
	if (eTreasure == NO_UNIT)
	{
		return;
	}
	const int iIndex = find(kPlot, ePlayer);
	const int iValue = getValue(iIndex);
	std::vector<int>& aiData = GC.getGameINLINE().getBuriedTreasures();
	int aiKnown[NUM_KNOWN];
	for (int j = 0; j < NUM_KNOWN; ++j)
	{
		aiKnown[j] = aiData[iIndex + DATA_KNOWN + j] - 1;
	}
	aiData.erase(aiData.begin() + iIndex, aiData.begin() + iIndex + NUM_DATA);

	CvUnit* pTreasure = GET_PLAYER(ePlayer).initUnit(eTreasure, static_cast<ProfessionTypes>(GC.getUnitInfo(eTreasure).getDefaultProfession()), kPlot.getX_INLINE(), kPlot.getY_INLINE(), NO_UNITAI, NO_DIRECTION, iValue);
	if (pTreasure != NULL)
	{
		pTreasure->finishMoves();
	}
	kUnit.finishMoves();
	for (int j = 0; j < NUM_KNOWN; ++j)
	{
		if (aiKnown[j] < 0)
		{
			continue;
		}
		const PlayerTypes eKnown = static_cast<PlayerTypes>(aiKnown[j]);
		mark(kPlot, eKnown, false);
		message(eKnown, kPlot, eKnown == ePlayer ? gDLL->getText("TXT_KEY_MENFOLK_TREASURE_DUG", iValue) : gDLL->getText("TXT_KEY_MENFOLK_TREASURE_GONE"), eKnown != ePlayer);
	}
}

// ---- the maps ----

static bool isColonial(PlayerTypes ePlayer)
{
	const CvPlayer& kPlayer = GET_PLAYER(ePlayer);
	return kPlayer.isAlive() && !kPlayer.isNative() && kPlayer.getParent() != NO_PLAYER && kPlayer.getNumCities() > 0;
}

void CvBuriedTreasure::reveal(int iIndex, PlayerTypes ePlayer)
{
	std::vector<int>& aiData = GC.getGameINLINE().getBuriedTreasures();
	const CvPlot& kPlot = *GC.getMap().plotByIndexINLINE(aiData[iIndex + DATA_PLOT]);
	for (int j = 0; j < NUM_KNOWN; ++j)
	{
		const int iKnown = aiData[iIndex + DATA_KNOWN + j];
		if (iKnown != 0)
		{
			message(static_cast<PlayerTypes>(iKnown - 1), kPlot, gDLL->getText("TXT_KEY_MENFOLK_TREASURE_RUMOUR"), true);
			continue;
		}
		aiData[iIndex + DATA_KNOWN + j] = ePlayer + 1;
		break;
	}
	mark(kPlot, ePlayer, true);
	const CvWString szText = gDLL->getText("TXT_KEY_MENFOLK_TREASURE_MAP", getValue(iIndex));
	message(ePlayer, kPlot, szText, true);
	if (GET_PLAYER(ePlayer).isHuman())
	{
		CvPopupInfo* pInfo = new CvPopupInfo(BUTTONPOPUP_TEXT);
		pInfo->setText(szText);
		gDLL->getInterfaceIFace()->addPopup(pInfo, ePlayer);
	}
}

void CvBuriedTreasure::doTurn()
{
	if (GC.getDefineINT("MENFOLK_BURIED_TREASURE") == 0)
	{
		return;
	}
	CvGame& kGame = GC.getGameINLINE();
	std::vector<PlayerTypes> aePlayers;
	for (PlayerTypes ePlayer = FIRST_PLAYER; ePlayer < NUM_PLAYER_TYPES; ++ePlayer)
	{
		if (isColonial(ePlayer))
		{
			aePlayers.push_back(ePlayer);
		}
	}
	if (aePlayers.empty())
	{
		return;
	}

	// the sign of each treasure the player at this computer knows of, also one that is missing in an older save
	const PlayerTypes eActive = kGame.getActivePlayer();
	for (int i = 0; eActive != NO_PLAYER && i + NUM_DATA <= static_cast<int>(kGame.getBuriedTreasures().size()); i += NUM_DATA)
	{
		const CvPlot& kPlot = *GC.getMap().plotByIndexINLINE(kGame.getBuriedTreasures()[i + DATA_PLOT]);
		if (find(kPlot, eActive) == i)
		{
			mark(kPlot, eActive, true);
		}
	}

	const int iRange = 10 * getSpeedPercent(); // (chances are of 1000 at normal speed)
	std::vector<int>& aiData = kGame.getBuriedTreasures();
	int iPirates = 0;
	for (int i = 0; i + NUM_DATA <= static_cast<int>(aiData.size()); i += NUM_DATA)
	{
		if (aiData[i + DATA_KNOWN] == 0)
		{
			++iPirates;
		}
		if (aiData[i + DATA_KNOWN + NUM_KNOWN - 1] != 0 || kGame.getGameTurn() - aiData[i + DATA_TURN] < MAP_AFTER_TURNS ||
			static_cast<int>(kGame.getSorenRandNum(iRange, "Menfolk treasure map")) >= GC.getDefineINT("MENFOLK_TREASURE_MAP_CHANCE"))
		{
			continue;
		}
		const PlayerTypes ePlayer = aePlayers[kGame.getSorenRandNum(aePlayers.size(), "Menfolk treasure map finder")];
		if (find(*GC.getMap().plotByIndexINLINE(aiData[i + DATA_PLOT]), ePlayer) < 0)
		{
			reveal(i, ePlayer);
		}
	}

	if (iPirates < MAX_PIRATE_TREASURES && static_cast<int>(kGame.getSorenRandNum(iRange, "Menfolk pirate treasure")) < GC.getDefineINT("MENFOLK_TREASURE_PIRATE_CHANCE"))
	{
		for (int iTry = 0; iTry < 100; ++iTry)
		{
			const int iPlot = kGame.getSorenRandNum(std::min(GC.getMap().numPlotsINLINE(), static_cast<int>(MAX_UNSIGNED_SHORT)), "Menfolk pirate treasure plot");
			const CvPlot& kPlot = *GC.getMap().plotByIndexINLINE(iPlot);
			if (kPlot.isWater() || kPlot.isPeak() || kPlot.isImpassable() || kPlot.isCity() || kPlot.getOwnerINLINE() != NO_PLAYER || !kPlot.isCoastalLand())
			{
				continue;
			}
			const int iGold = GC.getDefineINT("MENFOLK_TREASURE_PIRATE_GOLD");
			add(kPlot, iGold / 2 + kGame.getSorenRandNum(std::max(1, iGold), "Menfolk pirate treasure gold"), NO_PLAYER);
			break;
		}
	}
}

// ---- the AI: a buccaneer goes for a treasure it knows of ----

bool CvBuriedTreasure::doAI(CvUnitAI& kUnit)
{
	const std::vector<int>& aiData = GC.getGameINLINE().getBuriedTreasures();
	if (!isBuccaneer(kUnit) || aiData.empty() || !kUnit.isOnMap_() || kUnit.isCargo() || !kUnit.canMove() || kUnit.getGroup()->getNumUnits() > 1)
	{
		return false;
	}
	if (canDig(kUnit, false))
	{
		dig(kUnit);
		kUnit.getGroup()->pushMission(MISSION_SKIP);
		return true;
	}
	CvPlot* pBest = NULL;
	int iBestTurns = 25;
	for (int i = 0; i + NUM_DATA <= static_cast<int>(aiData.size()); i += NUM_DATA)
	{
		CvPlot* pPlot = GC.getMap().plotByIndexINLINE(aiData[i + DATA_PLOT]);
		int iTurns = 0;
		if (find(*pPlot, kUnit.getOwnerINLINE()) >= 0 && pPlot->getArea() == kUnit.plot()->getArea() && kUnit.generatePath(pPlot, 0, true, &iTurns) && iTurns < iBestTurns)
		{
			iBestTurns = iTurns;
			pBest = pPlot;
		}
	}
	if (pBest == NULL || kUnit.atPlot(pBest))
	{
		return false;
	}
	kUnit.getGroup()->pushMission(MISSION_MOVE_TO, pBest->getX_INLINE(), pBest->getY_INLINE());
	return true;
}

// ---- texts ----

void CvBuriedTreasure::appendCommandHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit, CommandTypes eCommand)
{
	if (eCommand == COMMAND_BURY_TREASURE)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TREASURE_BURY_HELP", GC.getDefineINT("MENFOLK_TREASURE_GROWTH_PERCENT"), MAX_GROWTH));
	}
	else if (eCommand == COMMAND_DIG_TREASURE && kUnit.plot() != NULL)
	{
		appendPlotHelp(szBuffer, *kUnit.plot(), kUnit.getOwnerINLINE());
	}
}

void CvBuriedTreasure::appendPlotHelp(CvWStringBuffer& szBuffer, const CvPlot& kPlot, PlayerTypes ePlayer)
{
	if (ePlayer == NO_PLAYER || GC.getGameINLINE().getBuriedTreasures().empty())
	{
		return;
	}
	const int iIndex = find(kPlot, ePlayer);
	if (iIndex >= 0)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TREASURE_PLOT", getValue(iIndex), getGrowth(iIndex)));
	}
}
