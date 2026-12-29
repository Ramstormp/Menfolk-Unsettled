#include "CvGameCoreDLL.h"
#include "CvHardship.h"
#include "CvDLLInterfaceIFaceBase.h"
#include "CvPopupInfo.h"

// (all of these in percent, or in 1/1000 per turn at normal speed)
static const int LOSS_COLONIST = 15;
static const int LOSS_SLAVE = 35;
static const int LOSS_SLAVE_SHIP = 20;
static const int EXTRA_SLAVE_SLOTS = 3;
static const int FOOD_PER_PERSON = 10; // for one crossing, in a slot of 100; provisions count twice
static const int EXPOSED_TURNS = 20;
static const int CHANCE_CATCH = 80;
static const int CHANCE_CATCH_PER_ILL = 10; // for each ill one in the same settlement
static const int CHANCE_CATCH_MAX_EXTRA = 50;
static const int ILL_TURNS = 6;
static const int ILL_LOSS = 8;
static const int ILL_MIN_HEALTH = 20;
static const int CHANCE_DIE = 142; // 60 % in 6 turns
static const int CHANCE_DIE_HEALER = 58; // 30 % in 6 turns
static const int WEAK_HEALTH = 25;
static const int CHANCE_DIE_WEAK = 30;
static const int TREAT_HEALTH = 25; // what a doctor gives back

static int getSpeedPercent()
{
	return std::max(1, GC.getGameSpeedInfo(GC.getGameINLINE().getGameSpeedType()).getTrainPercent());
}

static int getHealthPercent(const CvUnit& kUnit)
{
	return kUnit.currHitPoints() * 100 / std::max(1, kUnit.maxHitPoints());
}

static bool isLucky(int iChance, const char* szLog)
{
	// (a slower game has more turns: a smaller chance in each)
	return GC.getGameINLINE().getSorenRandNum(10000, szLog) < iChance * 1000 / getSpeedPercent();
}

bool CvHardship::isActive()
{
	return GC.getGameINLINE().isOption(GAMEOPTION_DISEASE_AND_HARDSHIP);
}

bool CvHardship::isPerson(const CvUnit& kUnit)
{
	return kUnit.getDomainType() == DOMAIN_LAND && !kUnit.isGoods() && kUnit.cargoSpace() == 0 && kUnit.getUnitInfo().getDefaultProfession() != NO_PROFESSION
		&& !kUnit.getUnitInfo().isAnimal() && !kUnit.getUnitInfo().isTreasure();
}

bool CvHardship::isSlave(const CvUnit& kUnit)
{
	return kUnit.getUnitInfo().LbD_canRevolt();
}

bool CvHardship::isPatient(const CvUnit& kUnit)
{
	if (!isActive() || !isPerson(kUnit) || (!kUnit.isHuman() && kUnit.getDisease() != DISEASE_ILL))
	{
		return false;
	}
	const ProfessionTypes eProfession = kUnit.getProfession();
	return eProfession == NO_PROFESSION || GC.getProfessionInfo(eProfession).isCitizen() || GC.getProfessionInfo(eProfession).isUnarmed();
}

// (a little below full health is no wound: the ocean takes that much of everybody)
bool CvHardship::isBoundByWounds(const CvUnit& kUnit)
{
	static const int iMinHealth = GC.getDefineINT("MENFOLK_WOUNDED_KEEP_ARMS_HEALTH");
	if (iMinHealth <= 0 || !kUnit.isHurt() || !kUnit.isHuman() || !isPerson(kUnit) || getHealthPercent(kUnit) >= iMinHealth)
	{
		return false;
	}
	const ProfessionTypes eProfession = kUnit.getProfession();
	return eProfession != NO_PROFESSION && !GC.getProfessionInfo(eProfession).isCitizen() && !GC.getProfessionInfo(eProfession).isUnarmed();
}

bool CvHardship::isKeptInCalling(const CvUnit& kUnit)
{
	return kUnit.isMadeAttack() || isBoundByWounds(kUnit);
}

void CvHardship::showKeptInCalling(const CvUnit& kUnit, const CvCity& kCity)
{
	if (kUnit.isHuman() && kUnit.getProfession() != NO_PROFESSION && isKeptInCalling(kUnit))
	{
		// the popup says why instead of the list
		CvPopupInfo* pInfo = new CvPopupInfo(BUTTONPOPUP_CHOOSE_PROFESSION, kCity.getID(), kUnit.getID());
		gDLL->getInterfaceIFace()->addPopup(pInfo, kUnit.getOwnerINLINE(), true, true);
	}
}

bool CvHardship::isHealerIn(const CvCity* pCity)
{
	if (pCity != NULL)
	{
		for (int i = 0; i < pCity->getPopulation(); ++i)
		{
			const CvUnit* pUnit = pCity->getPopulationUnitByIndex(i);
			if (pUnit != NULL && pUnit->getProfession() != NO_PROFESSION)
			{
				const CvProfessionInfo& kProfession = GC.getProfessionInfo(pUnit->getProfession());
				if (kProfession.getNumYieldsProduced() > 0 && kProfession.getYieldsProduced(0) == YIELD_HEALTH)
				{
					return true;
				}
			}
		}
	}
	return false;
}

int CvHardship::getHealRate(const CvUnit& kUnit, const CvPlot* pPlot)
{
	if (kUnit.getDisease() == DISEASE_ILL || kUnit.isCargo())
	{
		return 0;
	}
	const CvCity* pCity = pPlot != NULL ? pPlot->getPlotCity() : NULL;
	if (pCity == NULL || pCity->getTeam() != kUnit.getTeam() || pCity->isOccupation())
	{
		return 2;
	}
	return 3 + pCity->getHealRate() + (isHealerIn(pCity) ? 4 : 0);
}

int CvHardship::getOutputPercent(const CvUnit& kUnit)
{
	return 50 + getHealthPercent(kUnit) / 2;
}

int CvHardship::getOutput(const CvUnit* pUnit, int iOutput)
{
	if (pUnit == NULL || iOutput <= 0 || pUnit->getDamage() <= 0 || !isPatient(*pUnit))
	{
		return iOutput;
	}
	return std::max(1, (iOutput * getOutputPercent(*pUnit) + 50) / 100);
}

// the production of a plot is stored: it has to be counted again
void CvHardship::onHealthChanged(CvUnit& kUnit)
{
	if (!isActive() || !isPerson(kUnit) || !GC.getGameINLINE().isFinalInitialized())
	{
		return;
	}
	CvCity* pCity = GET_PLAYER(kUnit.getOwnerINLINE()).getPopulationUnitCity(kUnit.getID());
	if (pCity != NULL)
	{
		CvPlot* pPlot = pCity->getPlotWorkedByUnit(&kUnit);
		if (pPlot != NULL)
		{
			pPlot->updateYield(true);
		}
		pCity->setYieldRateDirty();
	}
}

void CvHardship::getOnBoard(const CvUnit& kShip, std::vector<CvUnit*>& apPeople, std::vector<CvUnit*>& apFood)
{
	const CvPlot* pPlot = kShip.plot();
	if (pPlot == NULL || !kShip.hasCargo())
	{
		return;
	}
	for (CLLNode<IDInfo>* pUnitNode = pPlot->headUnitNode(); pUnitNode != NULL; pUnitNode = pPlot->nextUnitNode(pUnitNode))
	{
		CvUnit* pLoopUnit = ::getUnit(pUnitNode->m_data);
		if (pLoopUnit == NULL || pLoopUnit->getTransportUnit() != &kShip || pLoopUnit->isDead())
		{
			continue;
		}
		if (isPerson(*pLoopUnit))
		{
			apPeople.push_back(pLoopUnit);
		}
		else if (pLoopUnit->getYield() == YIELD_BAKERY_GOODS)
		{
			apFood.insert(apFood.begin(), pLoopUnit); // (provisions first: less of them is needed)
		}
		else if (pLoopUnit->getYield() == YIELD_FOOD)
		{
			apFood.push_back(pLoopUnit);
		}
	}
}

// the people take what they need from the food on board; how much of their need it is, in percent
int CvHardship::eat(const std::vector<CvUnit*>& apFood, int iPeople, VoyageTypes eVoyage, bool bTest)
{
	int iNeed = iPeople * FOOD_PER_PERSON * GC.getGameINLINE().getCargoYieldCapacity() / 100;
	if (eVoyage == VOYAGE_PORT_ROYAL)
	{
		iNeed /= 5;
	}
	if (iNeed <= 0)
	{
		return 0;
	}
	int iLeft = iNeed;
	for (uint i = 0; i < apFood.size() && iLeft > 0; ++i)
	{
		const int iWorth = apFood[i]->getYield() == YIELD_BAKERY_GOODS ? 2 : 1;
		const int iStored = apFood[i]->getYieldStored();
		const int iEaten = std::min(iStored, (iLeft + iWorth - 1) / iWorth);
		iLeft -= iEaten * iWorth;
		if (!bTest)
		{
			apFood[i]->setYieldStored(iStored - iEaten); // (without goods the cargo unit is gone)
		}
	}
	return (iNeed - std::max(0, iLeft)) * 100 / iNeed;
}

int CvHardship::countSlaves(const CvUnit& kShip)
{
	const CvPlot* pPlot = kShip.plot();
	int iSlaves = 0;
	if (pPlot != NULL && kShip.hasCargo())
	{
		for (CLLNode<IDInfo>* pUnitNode = pPlot->headUnitNode(); pUnitNode != NULL; pUnitNode = pPlot->nextUnitNode(pUnitNode))
		{
			const CvUnit* pLoopUnit = ::getUnit(pUnitNode->m_data);
			if (pLoopUnit != NULL && pLoopUnit->getTransportUnit() == &kShip && isSlave(*pLoopUnit))
			{
				++iSlaves;
			}
		}
	}
	return iSlaves;
}

int CvHardship::getLoss(const CvUnit& kShip, bool bSlave, int iFedPercent, VoyageTypes eVoyage)
{
	int iLoss = LOSS_COLONIST;
	if (bSlave)
	{
		iLoss = kShip.getUnitInfo().isSlaveShip() && countSlaves(kShip) <= kShip.cargoSpace() ? LOSS_SLAVE_SHIP : LOSS_SLAVE;
	}
	iLoss = iLoss * (200 - iFedPercent) / 200;
	if (eVoyage == VOYAGE_PORT_ROYAL)
	{
		iLoss /= 5;
	}
	return std::max(1, iLoss);
}

void CvHardship::doVoyage(CvUnit& kShip, VoyageTypes eVoyage)
{
	if (!isActive() || kShip.getDomainType() != DOMAIN_SEA || !kShip.isHuman())
	{
		return;
	}
	std::vector<CvUnit*> apPeople;
	std::vector<CvUnit*> apFood;
	getOnBoard(kShip, apPeople, apFood);
	if (apPeople.empty())
	{
		return;
	}

	const int iFed = eat(apFood, apPeople.size(), eVoyage, false);
	const int iLossSlave = getLoss(kShip, true, iFed, eVoyage);
	const int iLossColonist = getLoss(kShip, false, iFed, eVoyage);
	for (uint i = 0; i < apPeople.size(); ++i)
	{
		CvUnit& kUnit = *apPeople[i];
		const int iDamage = kUnit.maxHitPoints() * (isSlave(kUnit) ? iLossSlave : iLossColonist) / 100;
		if (iDamage >= kUnit.currHitPoints())
		{
			message(kShip, gDLL->getText("TXT_KEY_MENFOLK_DIED_AT_SEA", kUnit.getNameKey(), kShip.getNameKey()), true);
			kUnit.kill(true);
		}
		else
		{
			kUnit.changeDamage(iDamage);
		}
	}
	if (eVoyage == VOYAGE_CROSSING)
	{
		message(kShip, gDLL->getText(iFed >= 100 ? "TXT_KEY_MENFOLK_CROSSING_FED" : "TXT_KEY_MENFOLK_CROSSING_HUNGRY", kShip.getNameKey()), false);
	}
}

int CvHardship::getCatchChance(const CvUnit& kUnit)
{
	if (kUnit.getDisease() != DISEASE_NONE || kUnit.getDiseaseTurns() * 100 >= EXPOSED_TURNS * getSpeedPercent())
	{
		return 0;
	}
	if (kUnit.getUnitClassType() == UNITCLASS_NATIVE_SLAVE)
	{
		return CHANCE_CATCH;
	}
	return kUnit.getUnitClassType() == GLOBAL_DEFINE_UNITCLASS_CONVERTED_NATIVE || kUnit.getUnitClassType() == UNITCLASS_FREED_NATIVE ? CHANCE_CATCH / 2 : 0;
}

void CvHardship::message(const CvUnit& kUnit, const CvWString& szText, bool bBad)
{
	gDLL->UI().addPlayerMessage(kUnit.getOwnerINLINE(), false, GC.getEVENT_MESSAGE_TIME(), szText, kUnit.coord(), NULL, MESSAGE_TYPE_MINOR_EVENT,
		kUnit.getButton(), bBad ? COLOR_RED : COLOR_WHITE, true, true);
}

void CvHardship::die(CvUnit& kUnit, CvCity* pCity, const char* szKey)
{
	message(kUnit, pCity != NULL ? gDLL->getText(szKey, kUnit.getNameKey(), pCity->getNameKey()) : gDLL->getText("TXT_KEY_MENFOLK_DIED_OUTSIDE", kUnit.getNameKey()), true);
	if (pCity != NULL && pCity->getPopulationUnitIndex(kUnit) >= 0)
	{
		pCity->removePopulationUnit(CREATE_ASSERT_DATA, &kUnit, true, NO_PROFESSION);
	}
	else
	{
		kUnit.kill(true);
	}
}

void CvHardship::doPerson(CvUnit& kUnit, CvCity* pCity, int iIllHere)
{
	const bool bLast = pCity != NULL && pCity->getPopulation() <= 1 && pCity->getPopulationUnitIndex(kUnit) >= 0; // (a settlement never dies out)

	if (kUnit.getDisease() == DISEASE_ILL)
	{
		if (!bLast && isLucky(isHealerIn(pCity) ? CHANCE_DIE_HEALER : CHANCE_DIE, "Menfolk disease death"))
		{
			die(kUnit, pCity, "TXT_KEY_MENFOLK_DIED_OF_DISEASE");
			return;
		}
		kUnit.setDisease(DISEASE_ILL, kUnit.getDiseaseTurns() + 1);
		if (kUnit.getDiseaseTurns() * 100 >= ILL_TURNS * getSpeedPercent())
		{
			kUnit.setDisease(DISEASE_IMMUNE, 0);
			message(kUnit, gDLL->getText("TXT_KEY_MENFOLK_RECOVERED", kUnit.getNameKey()), false);
			return;
		}
		const int iLoss = std::min(std::max(1, ILL_LOSS * 100 / getSpeedPercent()), getHealthPercent(kUnit) - ILL_MIN_HEALTH);
		if (iLoss > 0)
		{
			kUnit.changeDamage(kUnit.maxHitPoints() * iLoss / 100);
		}
		return;
	}

	const int iCatch = getCatchChance(kUnit);
	if (iCatch > 0)
	{
		if (isLucky(iCatch + std::min(CHANCE_CATCH_MAX_EXTRA, iIllHere * CHANCE_CATCH_PER_ILL), "Menfolk disease"))
		{
			kUnit.setDisease(DISEASE_ILL, 0);
			message(kUnit, pCity != NULL ? gDLL->getText("TXT_KEY_MENFOLK_FELL_ILL", kUnit.getNameKey(), pCity->getNameKey()) : gDLL->getText("TXT_KEY_MENFOLK_FELL_ILL_OUTSIDE", kUnit.getNameKey()), true);
			return;
		}
		kUnit.setDisease(DISEASE_NONE, kUnit.getDiseaseTurns() + 1);
	}

	if (!bLast && getHealthPercent(kUnit) < WEAK_HEALTH && isPatient(kUnit) && !isHealerIn(pCity) && isLucky(CHANCE_DIE_WEAK, "Menfolk weakness"))
	{
		die(kUnit, pCity, "TXT_KEY_MENFOLK_DIED_OF_WEAKNESS");
	}
}

int CvHardship::treat(CvCity& kCity, bool bTest)
{
	if (!isActive())
	{
		return 0;
	}
	std::vector<CvUnit*> apPeople;
	for (int i = 0; i < kCity.getPopulation(); ++i)
	{
		apPeople.push_back(kCity.getPopulationUnitByIndex(i));
	}
	for (CLLNode<IDInfo>* pNode = kCity.plot()->headUnitNode(); pNode != NULL; pNode = kCity.plot()->nextUnitNode(pNode))
	{
		CvUnit* pUnit = ::getUnit(pNode->m_data);
		if (pUnit != NULL && pUnit->getOwnerINLINE() == kCity.getOwnerINLINE() && !pUnit->isDelayedDeath())
		{
			apPeople.push_back(pUnit);
		}
	}
	int iPatients = 0;
	for (uint i = 0; i < apPeople.size(); ++i)
	{
		CvUnit* pUnit = apPeople[i];
		if (pUnit == NULL || !isPerson(*pUnit) || (pUnit->getDisease() != DISEASE_ILL && (pUnit->getDamage() <= 0 || !isPatient(*pUnit))))
		{
			continue;
		}
		++iPatients;
		if (!bTest)
		{
			if (pUnit->getDisease() == DISEASE_ILL)
			{
				pUnit->setDisease(DISEASE_IMMUNE, 0);
			}
			pUnit->changeDamage(-std::min(pUnit->getDamage(), std::max(1, pUnit->maxHitPoints() * TREAT_HEALTH / 100)));
		}
	}
	return iPatients;
}

void CvHardship::doTurn(CvPlayer& kPlayer)
{
	if (!isActive() || kPlayer.getParent() == NO_PLAYER) // only colonies
	{
		return;
	}

	// (all of them first: people can disappear on the way)
	std::vector<std::pair<CvUnit*, CvCity*> > aPeople;
	int iLoop;
	for (CvUnit* pUnit = kPlayer.firstUnit(&iLoop); pUnit != NULL; pUnit = kPlayer.nextUnit(&iLoop))
	{
		if (isPerson(*pUnit) && !pUnit->isDead() && !pUnit->isDelayedDeath() && pUnit->plot() != NULL && pUnit->getUnitTravelState() == NO_UNIT_TRAVEL_STATE)
		{
			CvCity* pCity = pUnit->plot()->getPlotCity();
			aPeople.push_back(std::make_pair(pUnit, pCity != NULL && pCity->getOwnerINLINE() == kPlayer.getID() ? pCity : (CvCity*)NULL));
		}
	}
	for (CvCity* pCity = kPlayer.firstCity(&iLoop); pCity != NULL; pCity = kPlayer.nextCity(&iLoop))
	{
		for (int i = 0; i < pCity->getPopulation(); ++i)
		{
			CvUnit* pUnit = pCity->getPopulationUnitByIndex(i);
			if (pUnit != NULL && isPerson(*pUnit))
			{
				aPeople.push_back(std::make_pair(pUnit, pCity));
			}
		}
	}

	std::map<CvCity*, int> aiIll;
	for (uint i = 0; i < aPeople.size(); ++i)
	{
		if (aPeople[i].second != NULL && aPeople[i].first->getDisease() == DISEASE_ILL)
		{
			++aiIll[aPeople[i].second];
		}
	}
	for (uint i = 0; i < aPeople.size(); ++i)
	{
		CvCity* pCity = aPeople[i].second;
		doPerson(*aPeople[i].first, pCity, pCity != NULL ? aiIll[pCity] : 0);
	}
}

int CvHardship::getExtraSlaveSlots(const CvUnit& kShip)
{
	return kShip.getUnitInfo().isSlaveShip() && kShip.isHuman() && isActive() ? EXTRA_SLAVE_SLOTS : 0;
}

int CvHardship::getUsedSlots(const CvUnit& kShip)
{
	const int iExtra = getExtraSlaveSlots(kShip);
	return iExtra > 0 ? kShip.getCargo() - std::min(iExtra, countSlaves(kShip)) : kShip.getCargo();
}

int CvHardship::getFreeSlots(const CvUnit& kShip, const CvUnit& kPassenger)
{
	// building material goes on carts and wagons too, which otherwise take only goods
	if (kPassenger.getUnitInfo().getProductionWhenUsed() > 0 || kPassenger.getUnitInfo().getExpeditionSuppliesWhenUsed() > 0)
	{
		return std::max(0, kShip.cargoSpace() - getUsedSlots(kShip));
	}
	const int iFree = kShip.cargoSpaceAvailable(kPassenger.getSpecialUnitType(), kPassenger.getDomainType());
	const int iExtra = getExtraSlaveSlots(kShip);
	return iExtra > 0 && isSlave(kPassenger) ? std::max(iFree, kShip.cargoSpace() + iExtra - kShip.getCargo()) : iFree;
}

void CvHardship::appendUnitHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit)
{
	if (!isActive() || !isPerson(kUnit) || kUnit.getOwnerINLINE() != GC.getGameINLINE().getActivePlayer())
	{
		return;
	}
	if (kUnit.isHurt() && isPatient(kUnit))
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_HEALTH_HELP", getHealthPercent(kUnit), getOutputPercent(kUnit)));
	}
	if (kUnit.getDisease() == DISEASE_ILL)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_ILL_HELP"));
	}
	else if (kUnit.getDisease() == DISEASE_IMMUNE)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_IMMUNE_HELP"));
	}
	else if (getCatchChance(kUnit) > 0)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_EXPOSED_HELP"));
	}
}

void CvHardship::appendShipHelp(CvWStringBuffer& szBuffer, const CvUnit& kShip)
{
	if (!isActive() || !kShip.isHuman() || kShip.getDomainType() != DOMAIN_SEA || kShip.getOwnerINLINE() != GC.getGameINLINE().getActivePlayer())
	{
		return;
	}
	const int iExtra = getExtraSlaveSlots(kShip);
	if (iExtra > 0)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_SLAVE_SLOTS_HELP", iExtra, kShip.cargoSpace()));
	}
	std::vector<CvUnit*> apPeople;
	std::vector<CvUnit*> apFood;
	getOnBoard(kShip, apPeople, apFood);
	if (apPeople.empty())
	{
		return;
	}
	const int iSlaves = countSlaves(kShip);
	const int iFed = eat(apFood, apPeople.size(), VOYAGE_CROSSING, true);
	if (iSlaves < (int)apPeople.size())
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_CROSSING_COLONIST_HELP", getLoss(kShip, false, iFed, VOYAGE_CROSSING)));
	}
	if (iSlaves > 0)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_CROSSING_SLAVE_HELP", getLoss(kShip, true, iFed, VOYAGE_CROSSING)));
	}
	if (iFed < 100)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_CROSSING_FOOD_HELP", (int)apPeople.size() * FOOD_PER_PERSON * GC.getGameINLINE().getCargoYieldCapacity() / 100));
	}
}
