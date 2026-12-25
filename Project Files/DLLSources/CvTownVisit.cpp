#include "CvGameCoreDLL.h"
#include "CvTownVisit.h"
#include "CvTownHealth.h"
#include "CvHardship.h"
#include "CvUnitAI.h"
#include "CvPlayerAI.h"
#include "CvTeamAI.h"
#include "CvGameAI.h"
#include "CvDLLInterfaceIFaceBase.h"

static const int GLOW_TURNS = 3; // after the day of the sermon
static const int BAD_HEALTH = -5; // marked on the map

static int scaleTurns(const char* szDefine)
{
	return std::max(1, GC.getDefineINT(szDefine) * GC.getGameSpeedInfo(GC.getGameINLINE().getGameSpeedType()).getTrainPercent() / 100);
}

static UnitClassTypes getClass(const char* szType)
{
	return static_cast<UnitClassTypes>(GC.getInfoTypeForString(szType));
}

static bool isPreacher(const CvUnit& kUnit)
{
	static const UnitClassTypes eClass = getClass("UNITCLASS_PREACHER");
	return eClass != NO_UNITCLASS && kUnit.getUnitClassType() == eClass;
}

static void message(PlayerTypes ePlayer, const CvPlot* pPlot, const CvWString& szText, const char* szIcon, bool bMajor)
{
	gDLL->UI().addPlayerMessage(ePlayer, bMajor, GC.getEVENT_MESSAGE_TIME(), szText, "AS2D_POSITIVE_DINK", bMajor ? MESSAGE_TYPE_MAJOR_EVENT : MESSAGE_TYPE_INFO,
		szIcon, COLOR_WHITE, pPlot->getX_INLINE(), pPlot->getY_INLINE(), true, true);
}

static void updateCity(CvCity& kCity)
{
	kCity.setYieldRateDirty();
	kCity.setBillboardDirty(true);
	if (kCity.getOwnerINLINE() == GC.getGameINLINE().getActivePlayer())
	{
		gDLL->getInterfaceIFace()->setDirty(SelectionButtons_DIRTY_BIT, true);
		gDLL->getInterfaceIFace()->setDirty(GameData_DIRTY_BIT, true);
	}
}

bool CvTownVisit::isFirebrand(const CvUnit& kUnit)
{
	return kUnit.getCalling() > 0 && isPreacher(kUnit);
}

bool CvTownVisit::isDoctor(const CvUnit& kUnit)
{
	static const UnitClassTypes eClass = getClass("UNITCLASS_DOCTOR");
	return eClass != NO_UNITCLASS && kUnit.getUnitClassType() == eClass;
}

int CvTownVisit::getExtraMoves(const CvUnit& kUnit)
{
	return isFirebrand(kUnit) ? 1 : 0;
}

CvCity* CvTownVisit::getOwnCity(const CvUnit& kUnit)
{
	if (!kUnit.isOnMap() || kUnit.plot() == NULL)
	{
		return NULL;
	}
	CvCity* pCity = kUnit.plot()->getPlotCity();
	return pCity != NULL && pCity->getOwnerINLINE() == kUnit.getOwnerINLINE() && pCity->getPopulation() > 0 ? pCity : NULL;
}

// ---- the sermon ----

int CvTownVisit::getSermonCrosses(const CvCity& kCity)
{
	// a part of what the next immigrant needs, so that it is worth about the same early and late in the game
	const int iPercent = std::min(GC.getDefineINT("MENFOLK_SERMON_MAX_PERCENT"), kCity.getPopulation() * GC.getDefineINT("MENFOLK_SERMON_PERCENT_PER_COLONIST"));
	return std::max(kCity.getPopulation(), GET_PLAYER(kCity.getOwnerINLINE()).immigrationThreshold() * iPercent / 100);
}

bool CvTownVisit::canPreach(const CvUnit& kUnit, bool bTestVisible)
{
	if (!isFirebrand(kUnit))
	{
		return false;
	}
	const CvCity* pCity = getOwnCity(kUnit);
	if (pCity == NULL)
	{
		return false;
	}
	return bTestVisible || (kUnit.canMove() && pCity->getSermonWait() <= 0 && !pCity->isDisorder());
}

void CvTownVisit::preach(CvUnit& kUnit)
{
	if (!canPreach(kUnit, false))
	{
		return;
	}
	CvCity& kCity = *getOwnCity(kUnit);
	CvPlayer& kOwner = GET_PLAYER(kUnit.getOwnerINLINE());
	const int iCrosses = getSermonCrosses(kCity);

	// (as CvPlayer::doCrosses, which brings the immigrants at the end of the turn)
	for (int i = 0; i < GC.getNumFatherPointInfos(); ++i)
	{
		const FatherPointTypes ePointType = static_cast<FatherPointTypes>(i);
		kOwner.changeFatherPoints(ePointType, iCrosses * GC.getFatherPointInfo(ePointType).getYieldPoints(YIELD_CROSSES));
	}
	if (kOwner.getImmigrationConversion() == YIELD_CROSSES)
	{
		kOwner.changeCrossesStored(iCrosses);
	}
	kCity.setSermon(scaleTurns("MENFOLK_SERMON_CITY_TURNS"), GLOW_TURNS + 1);
	kUnit.finishMoves();
	message(kUnit.getOwnerINLINE(), kUnit.plot(), gDLL->getText("TXT_KEY_MENFOLK_SERMON_DONE", kUnit.getNameKey(), kCity.getNameKey(), iCrosses, GC.getYieldInfo(YIELD_CROSSES).getChar()), kUnit.getButton(), false);
	updateCity(kCity);
}

int CvTownVisit::getCrossesModifier(const CvCity& kCity)
{
	return kCity.getSermonGlow() > 0 && kCity.getSermonGlow() <= GLOW_TURNS ? GC.getDefineINT("MENFOLK_SERMON_GLOW_PERCENT") : 0;
}

void CvTownVisit::beginYields(const CvCity& kCity, std::vector<int>& aiKeep)
{
	if (kCity.getSermonGlow() <= GLOW_TURNS)
	{
		return;
	}
	// what the carpenters would use up stays in the store
	aiKeep.assign(NUM_YIELD_TYPES, 0);
	for (int i = 0; i < kCity.getPopulation(); ++i)
	{
		const CvUnit* pUnit = kCity.getPopulationUnitByIndex(i);
		if (pUnit == NULL || pUnit->getProfession() == NO_PROFESSION)
		{
			continue;
		}
		const CvProfessionInfo& kProfession = GC.getProfessionInfo(pUnit->getProfession());
		if (kProfession.getNumYieldsProduced() > 0 && kProfession.getYieldsProduced(0) == YIELD_HAMMERS)
		{
			for (int j = 0; j < kProfession.getNumYieldsConsumed(); ++j)
			{
				const int iYield = kProfession.getYieldsConsumed(j);
				if (iYield > NO_YIELD && iYield < NUM_YIELD_TYPES && iYield != YIELD_HAMMERS)
				{
					aiKeep[iYield] += kCity.getProfessionInput(pUnit->getProfession(), pUnit);
				}
			}
		}
	}
	for (int iYield = 0; iYield < NUM_YIELD_TYPES; ++iYield)
	{
		aiKeep[iYield] = std::min(aiKeep[iYield], std::max(0, kCity.getYieldStored(static_cast<YieldTypes>(iYield))));
	}
	aiKeep[YIELD_HAMMERS] = kCity.getYieldStored(YIELD_HAMMERS);
}

void CvTownVisit::endYields(CvCity& kCity, const std::vector<int>& aiKeep)
{
	if (aiKeep.empty())
	{
		return;
	}
	for (int iYield = 0; iYield < NUM_YIELD_TYPES; ++iYield)
	{
		const YieldTypes eYield = static_cast<YieldTypes>(iYield);
		if (eYield == YIELD_HAMMERS)
		{
			kCity.changeYieldStored(eYield, std::min(0, aiKeep[iYield] - kCity.getYieldStored(eYield)));
		}
		else if (aiKeep[iYield] > 0)
		{
			kCity.changeYieldStored(eYield, aiKeep[iYield]);
		}
	}
}

// ---- the doctor ----

int CvTownVisit::getHealthGain(const CvCity& kCity)
{
	return std::max(0, GC.getMAX_CITY_HEALTH() - kCity.getCityHealth() + 1) / 2;
}

int CvTownVisit::getTreatGold(const CvCity& kCity)
{
	return kCity.getPopulation() * GC.getDefineINT("MENFOLK_TREAT_GOLD_PER_COLONIST");
}

bool CvTownVisit::canTreat(const CvUnit& kUnit, bool bTestVisible)
{
	if (!isDoctor(kUnit))
	{
		return false;
	}
	CvCity* pCity = getOwnCity(kUnit);
	if (pCity == NULL)
	{
		return false;
	}
	return bTestVisible || (kUnit.canMove() && kUnit.getCalling() <= 0 && (pCity->getTreatWait() <= 0 || CvTownHealth::hasFever(*pCity)) && GET_PLAYER(kUnit.getOwnerINLINE()).getGold() >= getTreatGold(*pCity)
		&& (getHealthGain(*pCity) > 0 || CvTownHealth::hasFever(*pCity) || CvHardship::treat(*pCity, true) > 0));
}

void CvTownVisit::treat(CvUnit& kUnit)
{
	if (!canTreat(kUnit, false))
	{
		return;
	}
	CvCity& kCity = *getOwnCity(kUnit);
	const int iGain = getHealthGain(kCity);
	GET_PLAYER(kUnit.getOwnerINLINE()).changeGold(-getTreatGold(kCity));
	kCity.changeCityHealth(iGain);
	const bool bFever = CvTownHealth::hasFever(kCity);
	CvTownHealth::endFever(kCity);
	const int iPeople = CvHardship::treat(kCity, false);
	kCity.setTreatWait(scaleTurns("MENFOLK_TREAT_CITY_TURNS"));
	kUnit.setCalling(scaleTurns("MENFOLK_TREAT_REST_TURNS"));
	kUnit.finishMoves();
	message(kUnit.getOwnerINLINE(), kUnit.plot(), gDLL->getText("TXT_KEY_MENFOLK_TREAT_DONE", kUnit.getNameKey(), kCity.getNameKey(), iGain, kCity.getCityHealth(), iPeople)
		+ (bFever ? L" " + gDLL->getText("TXT_KEY_MENFOLK_FEVER_CURED") : CvWString()), kUnit.getButton(), false);
	updateCity(kCity);
}

// ---- turns ----

void CvTownVisit::startFirebrand(CvPlayer& kPlayer)
{
	const int iYear = GC.getGameINLINE().getGameTurnYear();
	const bool bAwakening = iYear >= GC.getDefineINT("MENFOLK_FIREBRAND_YEAR_FROM") && iYear <= GC.getDefineINT("MENFOLK_FIREBRAND_YEAR_TO");
	const int iChance = GC.getDefineINT(bAwakening ? "MENFOLK_FIREBRAND_CHANCE_AWAKENING" : "MENFOLK_FIREBRAND_CHANCE"); // in 1/1000 per turn at normal speed

	std::vector<std::pair<CvCity*, CvUnit*> > aPreachers;
	int iLoop;
	for (CvCity* pCity = kPlayer.firstCity(&iLoop); pCity != NULL; pCity = kPlayer.nextCity(&iLoop))
	{
		for (int i = 0; i < pCity->getPopulation(); ++i)
		{
			CvUnit* pUnit = pCity->getPopulationUnitByIndex(i);
			if (pUnit == NULL || !isPreacher(*pUnit) || pUnit->getProfession() == NO_PROFESSION)
			{
				continue;
			}
			const CvProfessionInfo& kProfession = GC.getProfessionInfo(pUnit->getProfession());
			if (kProfession.getNumYieldsProduced() > 0 && kProfession.getYieldsProduced(0) == YIELD_CROSSES && (pCity->getPopulation() > 3 || kPlayer.isHuman()))
			{
				aPreachers.push_back(std::make_pair(pCity, pUnit));
			}
		}
	}
	if (aPreachers.empty() || kPlayer.getNumCities() < 2)
	{
		return;
	}
	const int iPreachers = static_cast<int>(aPreachers.size());
	const int iSpeed = std::max(1, GC.getGameSpeedInfo(GC.getGameINLINE().getGameSpeedType()).getTrainPercent());
	if (GC.getGameINLINE().getSorenRandNum(10000, "Menfolk firebrand") >= iChance * (3 + std::min(3, iPreachers)) / 4 * 1000 / iSpeed)
	{
		return;
	}
	const std::pair<CvCity*, CvUnit*>& kChosen = aPreachers[GC.getGameINLINE().getSorenRandNum(iPreachers, "Menfolk which firebrand")];
	CvCity& kCity = *kChosen.first;
	CvUnit& kUnit = *kChosen.second;
	const int iTurns = scaleTurns("MENFOLK_FIREBRAND_TURNS");
	kUnit.setCalling(iTurns);
	if (kPlayer.isHuman())
	{
		message(kPlayer.getID(), kCity.plot(), gDLL->getText("TXT_KEY_MENFOLK_FIREBRAND", kUnit.getNameKey(), kCity.getNameKey(), iTurns), kUnit.getButton(), true);
	}
	else
	{
		const ProfessionTypes eProfession = static_cast<ProfessionTypes>(GC.getCivilizationInfo(kPlayer.getCivilizationType()).getDefaultProfession());
		if (!kUnit.canHaveProfession(eProfession, false) || !kCity.removePopulationUnit(CREATE_ASSERT_DATA, &kUnit, false, eProfession))
		{
			kUnit.setCalling(0);
		}
	}
}

void CvTownVisit::doTurn(CvPlayer& kPlayer)
{
	if (kPlayer.getParent() == NO_PLAYER) // only colonies
	{
		return;
	}

	bool bFirebrand = false;
	std::vector<CvUnit*> apUnits;
	int iLoop;
	for (CvUnit* pUnit = kPlayer.firstUnit(&iLoop); pUnit != NULL; pUnit = kPlayer.nextUnit(&iLoop))
	{
		if (pUnit->getCalling() > 0)
		{
			apUnits.push_back(pUnit);
		}
	}
	for (CvCity* pCity = kPlayer.firstCity(&iLoop); pCity != NULL; pCity = kPlayer.nextCity(&iLoop))
	{
		CvUnit* pDoctor = NULL;
		for (int i = 0; i < pCity->getPopulation(); ++i)
		{
			CvUnit* pUnit = pCity->getPopulationUnitByIndex(i);
			if (pUnit != NULL && pUnit->getCalling() > 0)
			{
				apUnits.push_back(pUnit);
			}
			else if (pUnit != NULL && isDoctor(*pUnit))
			{
				pDoctor = pUnit;
			}
		}
		// the doctors of the AI do not travel (its colonies are never unhealthy): they cure the ill where they live
		if (pDoctor != NULL && !kPlayer.isHuman() && pCity->getTreatWait() <= 0 && CvHardship::treat(*pCity, true) > 0)
		{
			CvHardship::treat(*pCity, false);
			pCity->setTreatWait(scaleTurns("MENFOLK_TREAT_CITY_TURNS"));
			pDoctor->setCalling(scaleTurns("MENFOLK_TREAT_REST_TURNS"));
		}
	}
	for (size_t i = 0; i < apUnits.size(); ++i)
	{
		CvUnit& kUnit = *apUnits[i];
		const bool bWasFirebrand = isFirebrand(kUnit);
		kUnit.setCalling(kUnit.getCalling() - 1);
		if (kUnit.getCalling() > 0)
		{
			bFirebrand = bFirebrand || bWasFirebrand;
		}
		else if (bWasFirebrand && kPlayer.isHuman() && kUnit.plot() != NULL)
		{
			message(kPlayer.getID(), kUnit.plot(), gDLL->getText("TXT_KEY_MENFOLK_FIREBRAND_OVER", kUnit.getNameKey()), kUnit.getButton(), false);
		}
	}
	if (!bFirebrand)
	{
		startFirebrand(kPlayer);
	}
	if (kPlayer.getID() == GC.getGameINLINE().getActivePlayer())
	{
		kPlayer.setCityBillboardDirty(true);
	}
}

bool CvTownVisit::doAI(CvUnitAI& kUnit)
{
	if (!isFirebrand(kUnit) || !kUnit.isOnMap() || kUnit.isCargo() || !kUnit.canMove() || kUnit.getGroup()->getNumUnits() > 1)
	{
		return false;
	}
	if (canPreach(kUnit, false))
	{
		preach(kUnit);
		return true;
	}
	const CvPlayer& kOwner = GET_PLAYER(kUnit.getOwnerINLINE());
	const CvCity* pBest = NULL;
	int iBestTurns = MAX_INT;
	int iLoop;
	for (CvCity* pCity = kOwner.firstCity(&iLoop); pCity != NULL; pCity = kOwner.nextCity(&iLoop))
	{
		int iTurns = 0;
		if (pCity->getSermonWait() <= 0 && !kUnit.atPlot(pCity->plot()) && kUnit.generatePath(pCity->plot(), MOVE_NO_ENEMY_TERRITORY, true, &iTurns, kUnit.getCalling())
			&& iTurns <= kUnit.getCalling() && iTurns < iBestTurns)
		{
			iBestTurns = iTurns;
			pBest = pCity;
		}
	}
	if (pBest == NULL)
	{
		kUnit.setCalling(0); // nowhere to go any more: he looks for work again
		return false;
	}
	kUnit.getGroup()->pushMission(MISSION_MOVE_TO, pBest->getX_INLINE(), pBest->getY_INLINE(), MOVE_NO_ENEMY_TERRITORY);
	return true;
}

// ---- texts ----

void CvTownVisit::appendUnitHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit)
{
	if (isFirebrand(kUnit))
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_FIREBRAND_HELP", kUnit.getCalling()));
	}
	else if (kUnit.getCalling() > 0 && isDoctor(kUnit))
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_DOCTOR_RESTS", kUnit.getCalling()));
	}
}

void CvTownVisit::appendCommandHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit, CommandTypes eCommand)
{
	CvCity* pCity = getOwnCity(kUnit);
	if (pCity == NULL || (eCommand != COMMAND_INSPIRED_SERMON && eCommand != COMMAND_TREAT_COLONY))
	{
		return;
	}
	szBuffer.append(NEWLINE);
	int iWait = 0;
	if (eCommand == COMMAND_INSPIRED_SERMON)
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_SERMON_HELP", getSermonCrosses(*pCity), GC.getYieldInfo(YIELD_CROSSES).getChar(), GC.getDefineINT("MENFOLK_SERMON_GLOW_PERCENT"), GLOW_TURNS));
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_FIREBRAND_HELP", kUnit.getCalling()));
		iWait = pCity->getSermonWait();
	}
	else
	{
		const int iGold = getTreatGold(*pCity);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TREAT_HELP", pCity->getCityHealth(), pCity->getCityHealth() + getHealthGain(*pCity), CvHardship::treat(*pCity, true), iGold));
		if (CvTownHealth::hasFever(*pCity))
		{
			szBuffer.append(NEWLINE);
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_FEVER_TREAT"));
		}
		else
		{
			iWait = pCity->getTreatWait();
		}
		if (kUnit.getCalling() > 0)
		{
			szBuffer.append(NEWLINE);
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_DOCTOR_RESTS", kUnit.getCalling()));
		}
		if (GET_PLAYER(kUnit.getOwnerINLINE()).getGold() < iGold)
		{
			szBuffer.append(NEWLINE);
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TREAT_NO_GOLD"));
		}
	}
	if (iWait > 0)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_VISIT_WAIT", pCity->getNameKey(), iWait));
	}
}

// on the map: a colony that needs a doctor, and while a firebrand is on tour the colonies that have not heard him
void CvTownVisit::appendBillboard(CvWStringBuffer& szBuffer, const CvCity& kCity)
{
	const PlayerTypes ePlayer = kCity.getOwnerINLINE();
	if (ePlayer != GC.getGameINLINE().getActivePlayer() || GET_PLAYER(ePlayer).getParent() == NO_PLAYER || kCity.getPopulation() <= 0)
	{
		return;
	}
	if (kCity.getCityHealth() <= BAD_HEALTH || CvTownHealth::hasFever(kCity))
	{
		szBuffer.append(CvWString::format(L" %d%c", kCity.getCityHealth(), GC.getYieldInfo(YIELD_HEALTH).getChar()));
	}
	if (kCity.getSermonWait() <= 0)
	{
		int iLoop;
		for (CvUnit* pUnit = GET_PLAYER(ePlayer).firstUnit(&iLoop); pUnit != NULL; pUnit = GET_PLAYER(ePlayer).nextUnit(&iLoop))
		{
			if (isFirebrand(*pUnit))
			{
				szBuffer.append(CvWString::format(L" %c", GC.getYieldInfo(YIELD_CROSSES).getChar()));
				return;
			}
		}
	}
}
