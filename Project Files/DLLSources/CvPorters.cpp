#include "CvGameCoreDLL.h"
#include "CvPorters.h"
#include "CvPlayerAI.h"
#include "CvTeamAI.h"
#include "CvGameAI.h"
#include "CvSelectionGroup.h"
#include "CvDLLInterfaceIFaceBase.h"

static const int MIN_WALK_TURNS = 3; // nobody is hired for less
static const int WAR_RISK = 60; // percent, war came while they were on the way

static void message(PlayerTypes ePlayer, const CvPlot* pPlot, const CvWString& szText, const char* szIcon, bool bGood)
{
	gDLL->UI().addPlayerMessage(ePlayer, !bGood, GC.getEVENT_MESSAGE_TIME(), szText, bGood ? "AS2D_POSITIVE_DINK" : "AS2D_DEAL_CANCELLED", bGood ? MESSAGE_TYPE_MINOR_EVENT : MESSAGE_TYPE_MAJOR_EVENT,
		szIcon, bGood ? COLOR_WHITE : COLOR_RED, pPlot->getX_INLINE(), pPlot->getY_INLINE(), true, true);
}

static bool isTreasure(const CvUnit& kUnit)
{
	return kUnit.getUnitInfo().isTreasure() && kUnit.getYieldStored() > 0;
}

static bool isDealing(PlayerTypes eTribe, const CvUnit& kUnit)
{
	const CvTeam& kTribeTeam = GET_TEAM(GET_PLAYER(eTribe).getTeam());
	return kTribeTeam.isHasMet(kUnit.getTeam()) && !kTribeTeam.isAtWar(kUnit.getTeam()) && GET_PLAYER(eTribe).AI_getAttitude(kUnit.getOwnerINLINE()) != ATTITUDE_FURIOUS;
}

// a treasure is mostly found on land of nobody (a ruin, a burnt village): then the tribe with the nearest village comes for it
static PlayerTypes findTribeNearby(const CvUnit& kUnit)
{
	PlayerTypes eBest = NO_PLAYER;
	int iBestDistance = GC.getDefineINT("MENFOLK_PORTERS_TREASURE_RANGE") + 1;
	for (int iPlayer = 0; iPlayer < MAX_PLAYERS; ++iPlayer)
	{
		const PlayerTypes eTribe = static_cast<PlayerTypes>(iPlayer);
		if (!GET_PLAYER(eTribe).isAlive() || !GET_PLAYER(eTribe).isNative() || !isDealing(eTribe, kUnit))
		{
			continue;
		}
		int iLoop;
		for (CvCity* pCity = GET_PLAYER(eTribe).firstCity(&iLoop); pCity != NULL; pCity = GET_PLAYER(eTribe).nextCity(&iLoop))
		{
			const int iDistance = plotDistance(kUnit.getX_INLINE(), kUnit.getY_INLINE(), pCity->getX_INLINE(), pCity->getY_INLINE());
			if (iDistance < iBestDistance && pCity->plot()->getArea() == kUnit.plot()->getArea())
			{
				iBestDistance = iDistance;
				eBest = eTribe;
			}
		}
	}
	return eBest;
}

// the tribe whose land it stands on, if they deal with us
PlayerTypes CvPorters::getTribe(const CvUnit& kUnit)
{
	const CvPlot* pPlot = kUnit.plot();
	if (pPlot == NULL || kUnit.getDomainType() != DOMAIN_LAND || !kUnit.isOnMap_() || kUnit.isCargo())
	{
		return NO_PLAYER;
	}
	const PlayerTypes eTribe = pPlot->getOwnerINLINE();
	const PlayerTypes eOwner = kUnit.getOwnerINLINE();
	if (GET_PLAYER(eOwner).isNative() || GET_PLAYER(eOwner).getParent() == NO_PLAYER)
	{
		return NO_PLAYER;
	}
	if (eTribe == NO_PLAYER)
	{
		return isTreasure(kUnit) ? findTribeNearby(kUnit) : NO_PLAYER;
	}
	return GET_PLAYER(eTribe).isNative() && isDealing(eTribe, kUnit) ? eTribe : NO_PLAYER;
}

// our settlement nearest to the border of the tribe
CvCity* CvPorters::findColony(const CvUnit& kUnit, PlayerTypes eTribe)
{
	CvPlayer& kOwner = GET_PLAYER(kUnit.getOwnerINLINE());
	std::vector<std::pair<CvCity*, int> > aCities;
	int iLoop;
	for (CvCity* pCity = kOwner.firstCity(&iLoop); pCity != NULL; pCity = kOwner.nextCity(&iLoop))
	{
		if (pCity->plot()->getArea() == kUnit.plot()->getArea())
		{
			aCities.push_back(std::make_pair(pCity, static_cast<int>(MAX_SHORT)));
		}
	}
	if (aCities.size() > 1)
	{
		for (int i = 0; i < GC.getMap().numPlotsINLINE(); ++i)
		{
			const CvPlot* pPlot = GC.getMap().plotByIndexINLINE(i);
			if (pPlot->getOwnerINLINE() != eTribe)
			{
				continue;
			}
			for (size_t j = 0; j < aCities.size(); ++j)
			{
				aCities[j].second = std::min(aCities[j].second, plotDistance(pPlot->getX_INLINE(), pPlot->getY_INLINE(), aCities[j].first->getX_INLINE(), aCities[j].first->getY_INLINE()));
			}
		}
	}
	CvCity* pBest = NULL;
	int iBestValue = MAX_INT;
	for (size_t j = 0; j < aCities.size(); ++j)
	{
		CvCity* pCity = aCities[j].first;
		// (as near to the border: the one nearer to the unit)
		const int iValue = aCities[j].second * 1000 + plotDistance(kUnit.getX_INLINE(), kUnit.getY_INLINE(), pCity->getX_INLINE(), pCity->getY_INLINE());
		if (iValue < iBestValue)
		{
			iBestValue = iValue;
			pBest = pCity;
		}
	}
	return pBest;
}

int CvPorters::getWalkTurns(const CvUnit& kUnit, const CvCity& kCity)
{
	int iTurns = 0;
	if (kUnit.generatePath(kCity.plot(), 0, false, &iTurns))
	{
		return iTurns;
	}
	// no way that it could go itself
	return plotDistance(kUnit.getX_INLINE(), kUnit.getY_INLINE(), kCity.getX_INLINE(), kCity.getY_INLINE()) * 3 / 2 / std::max(1, kUnit.baseMoves());
}

int CvPorters::getPorterTurns(int iWalkTurns)
{
	return range(iWalkTurns * GC.getDefineINT("MENFOLK_PORTERS_TURNS_PERCENT") / 100, 1, std::max(1, iWalkTurns - 1));
}

int CvPorters::getPrice(const CvUnit& kUnit, PlayerTypes eTribe, int iWalkTurns)
{
	int iPrice = GC.getDefineINT("MENFOLK_PORTERS_GOLD") + iWalkTurns * GC.getDefineINT("MENFOLK_PORTERS_GOLD_PER_TURN");
	if (isTreasure(kUnit))
	{
		iPrice += kUnit.getYieldStored() * GC.getDefineINT("MENFOLK_PORTERS_TREASURE_PERCENT") / 100;
	}
	switch (GET_PLAYER(eTribe).AI_getAttitude(kUnit.getOwnerINLINE()))
	{
	case ATTITUDE_FRIENDLY: return iPrice * 3 / 4;
	case ATTITUDE_PLEASED: return iPrice;
	case ATTITUDE_CAUTIOUS: return iPrice * 5 / 4;
	default: return iPrice * 3 / 2;
	}
}

int CvPorters::getRisk(const CvUnit& kUnit, PlayerTypes eTribe)
{
	if (!GET_PLAYER(eTribe).isAlive())
	{
		return 0;
	}
	if (GET_TEAM(GET_PLAYER(eTribe).getTeam()).isAtWar(kUnit.getTeam()))
	{
		return WAR_RISK;
	}
	int iRisk;
	switch (GET_PLAYER(eTribe).AI_getAttitude(kUnit.getOwnerINLINE()))
	{
	case ATTITUDE_FRIENDLY: iRisk = 2; break;
	case ATTITUDE_PLEASED: iRisk = 5; break;
	case ATTITUDE_CAUTIOUS: iRisk = 12; break;
	case ATTITUDE_ANNOYED: iRisk = 30; break;
	default: iRisk = WAR_RISK; break;
	}
	return isTreasure(kUnit) ? std::min(WAR_RISK, iRisk * 3 / 2) : iRisk; // gold tempts
}

bool CvPorters::canHire(const CvUnit& kUnit, bool bTestVisible)
{
	const PlayerTypes eTribe = getTribe(kUnit);
	if (eTribe == NO_PLAYER || GC.getDefineINT("MENFOLK_PORTERS") == 0)
	{
		return false;
	}
	const CvCity* pCity = findColony(kUnit, eTribe);
	if (pCity == NULL)
	{
		return false;
	}
	if (bTestVisible)
	{
		return true;
	}
	const int iWalkTurns = getWalkTurns(kUnit, *pCity);
	return kUnit.canMove() && iWalkTurns >= MIN_WALK_TURNS && GET_PLAYER(kUnit.getOwnerINLINE()).getGold() >= getPrice(kUnit, eTribe, iWalkTurns);
}

void CvPorters::hire(CvUnit& kUnit)
{
	if (!canHire(kUnit, false))
	{
		return;
	}
	const PlayerTypes eTribe = getTribe(kUnit);
	const CvCity& kCity = *findColony(kUnit, eTribe);
	const int iWalkTurns = getWalkTurns(kUnit, kCity);
	const int iTurns = getPorterTurns(iWalkTurns);
	const int iPrice = getPrice(kUnit, eTribe, iWalkTurns);

	GET_PLAYER(kUnit.getOwnerINLINE()).changeGold(-iPrice);
	GET_PLAYER(eTribe).changeGold(iPrice);
	kUnit.setPorters(eTribe + 1, kCity.getID());
	kUnit.finishMoves();
	message(kUnit.getOwnerINLINE(), kUnit.plot(), gDLL->getText("TXT_KEY_MENFOLK_PORTERS_LEAVE", GET_PLAYER(eTribe).getCivilizationAdjectiveKey(), kUnit.getNameKey(), kCity.getNameKey(), iTurns), kUnit.getButton(), true);
	kUnit.setUnitTravelTimer(iTurns);
	kUnit.setUnitTravelState(UNIT_TRAVEL_STATE_WITH_PORTERS, false);
}

void CvPorters::doTurn(CvPlayer& kPlayer)
{
	std::vector<CvUnit*> apUnits;
	int iLoop;
	for (CvUnit* pUnit = kPlayer.firstUnit(&iLoop); pUnit != NULL; pUnit = kPlayer.nextUnit(&iLoop))
	{
		// (what a wagon carries comes with it)
		if (pUnit->getUnitTravelState() == UNIT_TRAVEL_STATE_WITH_PORTERS && !pUnit->isCargo())
		{
			apUnits.push_back(pUnit);
		}
	}
	for (size_t i = 0; i < apUnits.size(); ++i)
	{
		CvUnit& kUnit = *apUnits[i];
		kUnit.setUnitTravelTimer(std::max(0, kUnit.getUnitTravelTimer() - 1));
		if (kUnit.getUnitTravelTimer() == 0)
		{
			arrive(kUnit);
		}
	}
}

void CvPorters::arrive(CvUnit& kUnit)
{
	const PlayerTypes eOwner = kUnit.getOwnerINLINE();
	const PlayerTypes eTribe = static_cast<PlayerTypes>(kUnit.getPorterTribe() - 1);
	CvPlot* pStart = kUnit.plot();
	const bool bTribe = eTribe != NO_PLAYER;
	const wchar* szTribe = bTribe ? GET_PLAYER(eTribe).getCivilizationAdjectiveKey() : L"";

	if (bTribe && GC.getGameINLINE().getSorenRandNum(100, "Menfolk porters betray") < getRisk(kUnit, eTribe))
	{
		// goods and captives are worth more to them alive
		const bool bStolen = kUnit.getUnitInfo().isTreasure() || kUnit.cargoSpace() > 0 || kUnit.getUnitInfo().LbD_canEscape();
		if (isTreasure(kUnit))
		{
			GET_PLAYER(eTribe).changeGold(kUnit.getYieldStored());
		}
		message(eOwner, pStart, gDLL->getText(bStolen ? "TXT_KEY_MENFOLK_PORTERS_STOLEN" : "TXT_KEY_MENFOLK_PORTERS_KILLED", szTribe, kUnit.getNameKey()), kUnit.getButton(), false);
		kUnit.kill(false);
		return;
	}

	CvCity* pCity = GET_PLAYER(eOwner).getCity(kUnit.getPorterCity());
	if (pCity == NULL)
	{
		pCity = GC.getMap().findCity(pStart->getX_INLINE(), pStart->getY_INLINE(), eOwner); // it was lost meanwhile
	}
	kUnit.setPorters(0, -1);
	kUnit.setUnitTravelState(NO_UNIT_TRAVEL_STATE, false);
	if (pCity == NULL)
	{
		return; // it stands where it left
	}
	kUnit.setXY(pCity->getX_INLINE(), pCity->getY_INLINE());
	message(eOwner, pCity->plot(), gDLL->getText("TXT_KEY_MENFOLK_PORTERS_ARRIVE", szTribe, kUnit.getNameKey(), pCity->getNameKey()), kUnit.getButton(), true);
}

void CvPorters::appendCommandHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit)
{
	const PlayerTypes eTribe = getTribe(kUnit);
	const CvCity* pCity = eTribe != NO_PLAYER ? findColony(kUnit, eTribe) : NULL;
	if (pCity == NULL)
	{
		return;
	}
	const int iWalkTurns = getWalkTurns(kUnit, *pCity);
	szBuffer.append(NEWLINE);
	if (iWalkTurns < MIN_WALK_TURNS)
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_PORTERS_NEAR", pCity->getNameKey()));
		return;
	}
	const int iPrice = getPrice(kUnit, eTribe, iWalkTurns);
	szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_PORTERS_HELP", GET_PLAYER(eTribe).getCivilizationAdjectiveKey(), pCity->getNameKey(), iPrice, getPorterTurns(iWalkTurns), iWalkTurns));
	szBuffer.append(NEWLINE);
	szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_PORTERS_RISK", getRisk(kUnit, eTribe)));
	if (GET_PLAYER(kUnit.getOwnerINLINE()).getGold() < iPrice)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_PORTERS_NO_GOLD"));
	}
}
