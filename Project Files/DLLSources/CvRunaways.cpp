#include "CvGameCoreDLL.h"
#include "CvRunaways.h"
#include "CvHeritage.h"
#include "CvUnitAI.h"
#include "CvPlayerAI.h"
#include "CvTeamAI.h"
#include "CvGameAI.h"
#include "CvPopupInfo.h"
#include "CvDLLInterfaceIFaceBase.h"

static const int VILLAGE_NEAR = 8; // plots: a village that the people of a colony know of
static const int VILLAGE_RANGE = 15; // how far a runaway goes to a village
static const int SAFE_DISTANCE = 6; // from the colonies, in wild land
static const int PEOPLE_PERCENT = 10; // for each other one in bondage of the same heritage
static const int PEOPLE_MAX = 50;
static const int FOLLOW_CHANCE = 1500; // of 10000: one of the same people went this turn or the last
static const int FOLLOW_MAX = 3; // so many go together
static const int ASK_BONUS = 30; // percent, asked for them back

static void message(PlayerTypes ePlayer, const CvPlot* pPlot, const CvWString& szText, UnitTypes eUnit)
{
	gDLL->UI().addPlayerMessage(ePlayer, false, GC.getEVENT_MESSAGE_TIME(), szText, "AS2D_DEAL_CANCELLED", MESSAGE_TYPE_MINOR_EVENT,
		GC.getUnitInfo(eUnit).getButton(), COLOR_WHITE, pPlot->getX_INLINE(), pPlot->getY_INLINE(), true, true);
}

static bool isRough(const CvPlot& kPlot)
{
	static const TerrainTypes eMarsh = static_cast<TerrainTypes>(GC.getInfoTypeForString("TERRAIN_MARSH"));
	static const TerrainTypes eWetland = static_cast<TerrainTypes>(GC.getInfoTypeForString("TERRAIN_WETLAND"));
	return kPlot.isHills() || kPlot.getTerrainType() == eMarsh || kPlot.getTerrainType() == eWetland ||
		(kPlot.getFeatureType() != NO_FEATURE && GC.getFeatureInfo(kPlot.getFeatureType()).getDefenseModifier() > 0);
}

static bool isBound(const CvUnit& kUnit)
{
	return kUnit.getUnitInfo().LbD_canEscape();
}

// (territory of the natives is open to them, that of the colonies is not)
static bool isOpen(const CvPlot& kPlot)
{
	return kPlot.getOwnerINLINE() == NO_PLAYER || GET_PLAYER(kPlot.getOwnerINLINE()).isNative();
}

static CvCity* findVillage(const CvPlot& kPlot, PlayerTypes eMaster, int iRange)
{
	CvCity* pBest = NULL;
	int iBestValue = MAX_INT;
	for (PlayerTypes ePlayer = FIRST_PLAYER; ePlayer < NUM_PLAYER_TYPES; ++ePlayer)
	{
		CvPlayerAI& kNative = GET_PLAYER(ePlayer);
		if (!kNative.isAlive() || !kNative.isNative())
		{
			continue;
		}
		int iLoop;
		for (CvCity* pCity = kNative.firstCity(&iLoop); pCity != NULL; pCity = kNative.nextCity(&iLoop))
		{
			const int iDistance = plotDistance(kPlot.getX_INLINE(), kPlot.getY_INLINE(), pCity->getX_INLINE(), pCity->getY_INLINE());
			if (iDistance > iRange || pCity->plot()->getArea() != kPlot.getArea())
			{
				continue;
			}
			// people hear who is a friend of the master
			const int iValue = iDistance * 2 + (eMaster != NO_PLAYER ? static_cast<int>(kNative.AI_getAttitude(eMaster)) : 0);
			if (iValue < iBestValue)
			{
				iBestValue = iValue;
				pBest = pCity;
			}
		}
	}
	return pBest;
}

static int getColonyDistance(const CvPlot& kPlot)
{
	int iBest = MAX_INT;
	for (PlayerTypes ePlayer = FIRST_PLAYER; ePlayer < NUM_PLAYER_TYPES; ++ePlayer)
	{
		CvPlayer& kPlayer = GET_PLAYER(ePlayer);
		if (!kPlayer.isAlive() || kPlayer.isNative())
		{
			continue;
		}
		int iLoop;
		for (CvCity* pCity = kPlayer.firstCity(&iLoop); pCity != NULL; pCity = kPlayer.nextCity(&iLoop))
		{
			iBest = std::min(iBest, plotDistance(kPlot.getX_INLINE(), kPlot.getY_INLINE(), pCity->getX_INLINE(), pCity->getY_INLINE()));
		}
	}
	return iBest;
}

static PlayerTypes getMaster(const CvUnit& kUnit)
{
	return static_cast<PlayerTypes>(kUnit.getRunawayFrom() - 1); // (0: nobody)
}

bool CvRunaways::isActive()
{
	return GC.getDefineINT("MENFOLK_RUNAWAYS") != 0;
}

// ---- how often ----

static int getBoundPercent(const CvCity& kCity)
{
	int iBound = 0;
	for (int i = 0; i < kCity.getPopulation(); ++i)
	{
		const CvUnit* pUnit = kCity.getPopulationUnitByIndex(i);
		if (pUnit != NULL && isBound(*pUnit))
		{
			++iBound;
		}
	}
	return kCity.getPopulation() > 0 ? iBound * 100 / kCity.getPopulation() : 0;
}

int CvRunaways::getCauses(const CvCity& kCity)
{
	int iPercent = 100;
	iPercent += range((getBoundPercent(kCity) - 20) * 2, 0, 100);
	iPercent += range(kCity.getCityCrime() - kCity.getCityLaw(), 0, 100);
	iPercent -= std::min(50, kCity.plot()->getNumDefenders(kCity.getOwnerINLINE()) * 10);
	if (findVillage(*kCity.plot(), NO_PLAYER, VILLAGE_NEAR) != NULL)
	{
		iPercent += 25;
	}
	return std::max(25, iPercent);
}

// in the order: others of the same people in the colony, and has one of them just gone
static int getPeople(const CvCity& kCity, const CvUnit& kUnit)
{
	int iCount = 0;
	for (int i = 0; i < kCity.getPopulation(); ++i)
	{
		const CvUnit* pUnit = kCity.getPopulationUnitByIndex(i);
		if (pUnit != NULL && pUnit != &kUnit && isBound(*pUnit) && pUnit->getHeritage() == kUnit.getHeritage())
		{
			++iCount;
		}
	}
	return iCount;
}

static int countGone(const CvCity& kCity, const CvUnit& kUnit)
{
	const PlayerTypes eWild = GC.getGameINLINE().getBarbarianPlayer();
	if (eWild == NO_PLAYER)
	{
		return 0;
	}
	int iCount = 0;
	int iLoop;
	for (const CvUnit* pUnit = GET_PLAYER(eWild).firstUnit(&iLoop); pUnit != NULL; pUnit = GET_PLAYER(eWild).nextUnit(&iLoop))
	{
		if (pUnit->getHeritage() == kUnit.getHeritage() && pUnit->plot() != NULL && GC.getGameINLINE().getGameTurn() - pUnit->getGameTurnCreated() <= 1
			&& plotDistance(pUnit->getX_INLINE(), pUnit->getY_INLINE(), kCity.getX_INLINE(), kCity.getY_INLINE()) <= SAFE_DISTANCE)
		{
			++iCount;
		}
	}
	return iCount;
}

int CvRunaways::getChance(const CvCity& kCity, const CvUnit& kUnit, bool bRevolt)
{
	const CvPlayer& kPlayer = GET_PLAYER(kCity.getOwnerINLINE());
	const UnitClassTypes eClass = kUnit.getUnitClassType();
	int iBase;
	if (bRevolt)
	{
		const bool bSlave = eClass == GLOBAL_DEFINE_UNITCLASS_AFRICAN_SLAVE || eClass == GLOBAL_DEFINE_UNITCLASS_NATIVE_SLAVE;
		iBase = GC.getLBD_CHANCE_REVOLT() * (bSlave ? GC.getLBD_CHANCE_MOD_REVOLT_SLAVE() : GC.getLBD_CHANCE_MOD_REVOLT_CRIMINAL());
	}
	else
	{
		const bool bPrisoner = eClass == GLOBAL_DEFINE_UNITCLASS_PRISONER || eClass == GLOBAL_DEFINE_UNITCLASS_PRISONER_OF_WAR;
		iBase = GC.getLBD_CHANCE_ESCAPE() * (bPrisoner ? GC.getLBD_CHANCE_MOD_ESCAPE_CRIMINAL() : GC.getLBD_CHANCE_MOD_ESCAPE_SERVANT());
	}
	// (of 1000; nobody is so content in bondage that it never happens)
	iBase = std::max(1, iBase + (kCity.getCityUnHappiness() - kCity.getCityHappiness()) / 5);

	int iTraits = 100;
	for (TraitTypes eTrait = FIRST_TRAIT; eTrait < NUM_TRAIT_TYPES; ++eTrait)
	{
		if (kPlayer.hasTrait(eTrait))
		{
			iTraits += bRevolt ? GC.getTraitInfo(eTrait).getLearningByDoingRevoltModifier() : GC.getTraitInfo(eTrait).getLearningByDoingRunawayModifier();
		}
	}
	const bool bAfrican = CvHeritage::isAfrican(kUnit.getHeritage());
	if (bAfrican)
	{
		iTraits += std::min(PEOPLE_MAX, PEOPLE_PERCENT * getPeople(kCity, kUnit));
	}
	int iChance = iBase * 10 * getCauses(kCity) / 100;
	iChance = iChance * (100 - kCity.getSlaveRevoltReductionBonus()) / 100;
	iChance = iChance * std::max(0, iTraits) / 100;
	if (!kCity.isHuman())
	{
		iChance = iChance * GC.getDefineINT("MENFOLK_RUNAWAYS_AI_PERCENT") / 100;
	}
	iChance = range(iChance, 0, 1000);
	const int iGone = iChance > 0 && bAfrican ? countGone(kCity, kUnit) : 0;
	if (iGone > 0 && iGone < FOLLOW_MAX) // they speak one tongue, and go together
	{
		iChance = std::max(iChance, FOLLOW_CHANCE * (100 - range(kCity.getSlaveRevoltReductionBonus(), 0, 100)) / 100);
	}
	return iChance;
}

// ---- where to ----

bool CvRunaways::escape(CvCity& kCity, const CvUnit& kUnit)
{
	const PlayerTypes eWild = GC.getGameINLINE().getBarbarianPlayer();
	if (eWild == NO_PLAYER)
	{
		return false;
	}
	CvPlot* pBest = NULL;
	int iBestValue = MAX_INT;
	for (int i = 0; i < GC.getMap().numPlotsINLINE(); ++i)
	{
		CvPlot* pPlot = GC.getMap().plotByIndexINLINE(i);
		if (pPlot->getArea() != kCity.plot()->getArea() || pPlot->isWater() || pPlot->isPeak() || pPlot->isCity() || pPlot->isFort() || pPlot->isMonastery() ||
			pPlot->getNumUnits() > 0 || !isOpen(*pPlot))
		{
			continue;
		}
		const int iValue = plotDistance(kCity.getX_INLINE(), kCity.getY_INLINE(), pPlot->getX_INLINE(), pPlot->getY_INLINE()) * 2 - (isRough(*pPlot) ? 1 : 0);
		if (iValue < iBestValue)
		{
			iBestValue = iValue;
			pBest = pPlot;
		}
	}
	if (pBest == NULL)
	{
		return false; // an island that is all ours
	}
	const UnitTypes eUnit = kUnit.getUnitType();
	CvUnit* pRunaway = GET_PLAYER(eWild).initUnit(eUnit, static_cast<ProfessionTypes>(GC.getUnitInfo(eUnit).getDefaultProfession()), pBest->getX_INLINE(), pBest->getY_INLINE(), UNITAI_FLEEING);
	if (pRunaway == NULL)
	{
		return false;
	}
	pRunaway->setRunawayFrom(kCity.getOwnerINLINE() + 1);
	CvHeritage::inherit(*pRunaway, kUnit);
	return true;
}

bool CvRunaways::doMove(CvUnitAI& kUnit)
{
	const PlayerTypes eMaster = getMaster(kUnit);
	if (eMaster == NO_PLAYER)
	{
		return false;
	}
	const CvPlot& kPlot = *kUnit.plot();
	const CvCity* pVillage = findVillage(kPlot, eMaster, VILLAGE_RANGE);
	const bool bHidden = pVillage != NULL ? stepDistance(&kPlot, pVillage->plot()) <= 1 :
		isOpen(kPlot) && isRough(kPlot) && getColonyDistance(kPlot) >= SAFE_DISTANCE;
	CvPlot* pBest = NULL;
	if (!bHidden)
	{
		int iBestValue = MIN_INT;
		for (int i = 0; i < NUM_DIRECTION_TYPES; ++i)
		{
			CvPlot* pPlot = plotDirection(kPlot.getX_INLINE(), kPlot.getY_INLINE(), static_cast<DirectionTypes>(i));
			if (pPlot == NULL || pPlot->isWater() || pPlot->getArea() != kPlot.getArea() || pPlot->isCity() || pPlot->isVisibleEnemyUnit(&kUnit) || !kUnit.canMoveInto(*pPlot))
			{
				continue;
			}
			const int iDistance = pVillage != NULL ? -plotDistance(pPlot->getX_INLINE(), pPlot->getY_INLINE(), pVillage->getX_INLINE(), pVillage->getY_INLINE()) :
				std::min(SAFE_DISTANCE, getColonyDistance(*pPlot));
			// (the chance part leads them around lakes and mountains)
			const int iValue = iDistance * 10 + (isRough(*pPlot) ? 5 : 0) + GC.getGameINLINE().getSorenRandNum(25, "Menfolk runaway step");
			if (iValue > iBestValue)
			{
				iBestValue = iValue;
				pBest = pPlot;
			}
		}
	}
	if (pBest != NULL)
	{
		kUnit.getGroup()->pushMission(MISSION_MOVE_TO, pBest->getX_INLINE(), pBest->getY_INLINE());
	}
	else
	{
		kUnit.getGroup()->pushMission(MISSION_SKIP);
	}
	return true;
}

void CvRunaways::doTurn(CvPlayer& kPlayer)
{
	if (!GC.getGameINLINE().isBarbarianPlayer(kPlayer.getID()))
	{
		return;
	}
	std::vector<CvUnit*> apUnits;
	int iLoop;
	for (CvUnit* pUnit = kPlayer.firstUnit(&iLoop); pUnit != NULL; pUnit = kPlayer.nextUnit(&iLoop))
	{
		if (getMaster(*pUnit) != NO_PLAYER && pUnit->plot() != NULL && !pUnit->isDelayedDeath())
		{
			apUnits.push_back(pUnit);
		}
	}
	const int iFreeTurns = GC.getDefineINT("MENFOLK_RUNAWAYS_FREE_TURNS") * GC.getGameSpeedInfo(GC.getGameINLINE().getGameSpeedType()).getTrainPercent() / 100;
	for (size_t i = 0; i < apUnits.size(); ++i)
	{
		CvUnit& kUnit = *apUnits[i];
		const PlayerTypes eMaster = getMaster(kUnit);
		CvCity* pVillage = findVillage(*kUnit.plot(), eMaster, 2);
		if (pVillage != NULL && stepDistance(kUnit.plot(), pVillage->plot()) <= 1)
		{
			arrive(kUnit, *pVillage);
		}
		else if (GC.getGameINLINE().getGameTurn() - kUnit.getGameTurnCreated() >= iFreeTurns)
		{
			if (GET_PLAYER(eMaster).isHuman())
			{
				message(eMaster, kUnit.plot(), gDLL->getText("TXT_KEY_MENFOLK_RUNAWAY_FREE", kUnit.getNameKey()), kUnit.getUnitType());
			}
			kUnit.kill(false);
		}
	}
}

// ---- the village ----

int CvRunaways::getReturnChance(PlayerTypes eNative, PlayerTypes eMaster, UnitTypes eUnit)
{
	CvPlayerAI& kNative = GET_PLAYER(eNative);
	if (GET_TEAM(kNative.getTeam()).isAtWar(GET_PLAYER(eMaster).getTeam()) || !GET_TEAM(kNative.getTeam()).isHasMet(GET_PLAYER(eMaster).getTeam()))
	{
		return 0;
	}
	int iChance = 0;
	switch (kNative.AI_getAttitude(eMaster))
	{
	case ATTITUDE_ANNOYED: iChance = 10; break;
	case ATTITUDE_CAUTIOUS: iChance = 30; break;
	case ATTITUDE_PLEASED: iChance = 55; break;
	case ATTITUDE_FRIENDLY: iChance = 80; break;
	default: break;
	}
	if (GC.getUnitInfo(eUnit).getUnitClassType() == GLOBAL_DEFINE_UNITCLASS_NATIVE_SLAVE)
	{
		iChance /= 2; // people like themselves
	}
	return iChance;
}

bool CvRunaways::sendBack(UnitTypes eUnit, PlayerTypes eMaster, const CvPlot& kFrom, int iHeritage)
{
	CvCity* pCity = GC.getMap().findCity(kFrom.getX_INLINE(), kFrom.getY_INLINE(), eMaster);
	if (pCity == NULL)
	{
		return false;
	}
	CvUnit* pUnit = GET_PLAYER(eMaster).initUnit(eUnit, static_cast<ProfessionTypes>(GC.getUnitInfo(eUnit).getDefaultProfession()), pCity->getX_INLINE(), pCity->getY_INLINE());
	if (pUnit != NULL && iHeritage != CvHeritage::NO_HERITAGE)
	{
		pUnit->setHeritage(iHeritage);
	}
	return pUnit != NULL;
}

void CvRunaways::arrive(CvUnit& kUnit, CvCity& kVillage)
{
	const UnitTypes eUnit = kUnit.getUnitType();
	const PlayerTypes eMaster = getMaster(kUnit);
	const PlayerTypes eNative = kVillage.getOwnerINLINE();
	const bool bAlive = GET_PLAYER(eMaster).isAlive();
	const CvWString szName = GC.getUnitInfo(eUnit).getDescription();
	const int iHeritage = kUnit.getHeritage();
	kUnit.kill(false);

	const int iChance = bAlive ? getReturnChance(eNative, eMaster, eUnit) : 0;
	if (iChance > 0 && GC.getGameINLINE().getSorenRandNum(100, "Menfolk runaway sent back") < iChance && sendBack(eUnit, eMaster, *kVillage.plot(), iHeritage))
	{
		message(eMaster, kVillage.plot(), gDLL->getText("TXT_KEY_MENFOLK_RUNAWAY_RETURNED", szName.GetCString(), kVillage.getNameKey(), GET_PLAYER(eNative).getCivilizationAdjectiveKey()), eUnit);
		return;
	}
	kVillage.changePopulation(1);
	if (bAlive && GET_PLAYER(eMaster).isHuman())
	{
		message(eMaster, kVillage.plot(), gDLL->getText("TXT_KEY_MENFOLK_RUNAWAY_ADOPTED", szName.GetCString(), kVillage.getNameKey(), GET_PLAYER(eNative).getCivilizationAdjectiveKey()), eUnit);
		if (GET_TEAM(GET_PLAYER(eNative).getTeam()).isHasMet(GET_PLAYER(eMaster).getTeam()) && !GET_TEAM(GET_PLAYER(eNative).getTeam()).isAtWar(GET_PLAYER(eMaster).getTeam()))
		{
			gDLL->getInterfaceIFace()->addPopup(new CvPopupInfo(BUTTONPOPUP_RUNAWAY, eNative, kVillage.getID(), eUnit), eMaster);
		}
	}
}

static int getAskChance(int iReturnChance)
{
	return iReturnChance > 0 ? std::min(95, iReturnChance + ASK_BONUS) : 0;
}

bool CvRunaways::launchPopup(CvPopup* pPopup, const CvPopupInfo& kInfo)
{
	const PlayerTypes ePlayer = GC.getGameINLINE().getActivePlayer();
	const PlayerTypes eNative = static_cast<PlayerTypes>(kInfo.getData1());
	const UnitTypes eUnit = static_cast<UnitTypes>(kInfo.getData3());
	if (ePlayer == NO_PLAYER || eNative < 0 || eNative >= MAX_PLAYERS || eUnit < 0 || eUnit >= GC.getNumUnitInfos())
	{
		return false;
	}
	const CvCity* pVillage = GET_PLAYER(eNative).getCity(kInfo.getData2());
	if (pVillage == NULL)
	{
		return false;
	}
	CvDLLInterfaceIFaceBase* pInterface = gDLL->getInterfaceIFace();
	const wchar* szUnit = GC.getUnitInfo(eUnit).getDescription();
	pInterface->popupSetHeaderString(pPopup, gDLL->getText("TXT_KEY_MENFOLK_RUNAWAY_TITLE", pVillage->getNameKey()));
	pInterface->popupSetBodyString(pPopup, gDLL->getText("TXT_KEY_MENFOLK_RUNAWAY_BODY", szUnit, pVillage->getNameKey(), GET_PLAYER(eNative).getCivilizationAdjectiveKey()));
	pInterface->popupAddGenericButton(pPopup, gDLL->getText("TXT_KEY_MENFOLK_RUNAWAY_LET_STAY"), NULL, 0);
	const int iChance = getAskChance(getReturnChance(eNative, ePlayer, eUnit));
	if (iChance > 0)
	{
		pInterface->popupAddGenericButton(pPopup, gDLL->getText("TXT_KEY_MENFOLK_RUNAWAY_ASK", iChance), GC.getUnitInfo(eUnit).getButton(), 1);
	}
	pInterface->popupLaunch(pPopup, false, POPUPSTATE_IMMEDIATE);
	return true;
}

void CvRunaways::answer(PlayerTypes ePlayer, int iVillageAndChoice, int iCity, int iUnitType)
{
	const PlayerTypes eNative = static_cast<PlayerTypes>(iVillageAndChoice / 2);
	const UnitTypes eUnit = static_cast<UnitTypes>(iUnitType);
	if (iVillageAndChoice < 0 || eNative >= MAX_PLAYERS || eUnit < 0 || eUnit >= GC.getNumUnitInfos() || !GET_PLAYER(eNative).isNative())
	{
		return;
	}
	CvCity* pVillage = GET_PLAYER(eNative).getCity(iCity);
	if (pVillage == NULL)
	{
		return;
	}
	if (iVillageAndChoice % 2 == 0)
	{
		GET_PLAYER(eNative).AI_changeAttitudeExtra(ePlayer, 1);
		return;
	}
	const int iChance = getAskChance(getReturnChance(eNative, ePlayer, eUnit));
	GET_PLAYER(eNative).AI_changeAttitudeExtra(ePlayer, -1);
	const bool bReturned = GC.getGameINLINE().getSorenRandNum(100, "Menfolk runaway asked for") < iChance && sendBack(eUnit, ePlayer, *pVillage->plot());
	if (bReturned && pVillage->getPopulation() > 1)
	{
		pVillage->changePopulation(-1);
	}
	message(ePlayer, pVillage->plot(), gDLL->getText(bReturned ? "TXT_KEY_MENFOLK_RUNAWAY_RETURNED" : "TXT_KEY_MENFOLK_RUNAWAY_REFUSED", GC.getUnitInfo(eUnit).getDescription(),
		pVillage->getNameKey(), GET_PLAYER(eNative).getCivilizationAdjectiveKey()), eUnit);
}

// ---- texts ----

void CvRunaways::appendUnitHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit)
{
	const PlayerTypes eMaster = getMaster(kUnit);
	if (eMaster != NO_PLAYER)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_RUNAWAY_HELP", GET_PLAYER(eMaster).getCivilizationAdjectiveKey(), GC.getGameINLINE().getGameTurn() - kUnit.getGameTurnCreated()));
	}
}

void CvRunaways::appendCityHelp(CvWStringBuffer& szBuffer, const CvCity& kCity)
{
	if (!isActive() || kCity.isNative())
	{
		return;
	}
	int iEscape = 0;
	int iRevolt = 0;
	for (int i = 0; i < kCity.getPopulation(); ++i)
	{
		const CvUnit* pUnit = kCity.getPopulationUnitByIndex(i);
		if (pUnit != NULL && isBound(*pUnit))
		{
			iEscape = std::max(iEscape, getChance(kCity, *pUnit, false));
			iRevolt = std::max(iRevolt, getChance(kCity, *pUnit, true));
		}
	}
	if (iEscape == 0 && iRevolt == 0)
	{
		return;
	}
	CvWString szEscape;
	CvWString szRevolt;
	szEscape.Format(L"%.1f", iEscape / 100.0f);
	szRevolt.Format(L"%.1f", iRevolt / 100.0f);
	szBuffer.append(NEWLINE);
	szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_RUNAWAY_CITY", szEscape.GetCString(), szRevolt.GetCString()));
	szBuffer.append(NEWLINE);
	szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_RUNAWAY_CAUSES", getBoundPercent(kCity), std::max(0, kCity.getCityCrime() - kCity.getCityLaw()), kCity.plot()->getNumDefenders(kCity.getOwnerINLINE())));
}
