#include "CvGameCoreDLL.h"
#include "CvSpoilage.h"
#include "CvColonySkills.h"
#include "CvDLLInterfaceIFaceBase.h"

bool CvSpoilage::isActive()
{
	return GC.getGameINLINE().isOption(GAMEOPTION_SPOILAGE);
}

bool CvSpoilage::isSpoilingQuickly(YieldTypes eYield)
{
	return isActive() && GC.getYieldInfo(eYield).getSpoilAtSea() >= 25;
}

int CvSpoilage::getRemaining(YieldTypes eYield, int iAmount, const CvUnit& kShip, VoyageTypes eVoyage)
{
	const int iBase = GC.getYieldInfo(eYield).getSpoilAtSea();
	if (iBase <= 0 || iAmount <= 0)
	{
		return iAmount;
	}
	if (iBase >= 100 && eVoyage == VOYAGE_CROSSING)
	{
		return 0; // on no ship
	}

	// a ship with half of its health loses a quarter more
	const int iDamagePercent = kShip.getDamage() * 100 / std::max(1, kShip.maxHitPoints());
	int iLoss = iBase * std::max(0, 100 + kShip.getUnitInfo().getSpoilModifier() + iDamagePercent / 2 + CvColonySkills::getSpoilage(GET_PLAYER(kShip.getOwnerINLINE()))); // in 1/10000 of the amount
	switch (eVoyage)
	{
	case VOYAGE_PORT_ROYAL: iLoss /= 5; break;
	case VOYAGE_TURN: iLoss /= 10; break;
	default: break;
	}
	iLoss = std::min(iLoss, 10000);
	return iAmount - (iAmount * iLoss + 5000) / 10000;
}

void CvSpoilage::getCargo(const CvUnit& kShip, std::vector<CvUnit*>& apCargo)
{
	const CvPlot* pPlot = kShip.plot();
	if (pPlot == NULL || !kShip.hasCargo())
	{
		return;
	}
	for (CLLNode<IDInfo>* pUnitNode = pPlot->headUnitNode(); pUnitNode != NULL; pUnitNode = pPlot->nextUnitNode(pUnitNode))
	{
		CvUnit* pLoopUnit = ::getUnit(pUnitNode->m_data);
		if (pLoopUnit != NULL && pLoopUnit->getTransportUnit() == &kShip && pLoopUnit->getYield() != NO_YIELD && pLoopUnit->getYieldStored() > 0)
		{
			apCargo.push_back(pLoopUnit);
		}
	}
}

void CvSpoilage::doVoyage(CvUnit& kShip, VoyageTypes eVoyage)
{
	if (!isActive() || kShip.getDomainType() != DOMAIN_SEA || !kShip.isHuman())
	{
		return;
	}

	std::vector<CvUnit*> apCargo;
	getCargo(kShip, apCargo);

	int aiLost[NUM_YIELD_TYPES] = { 0 };
	bool bMessage = false;
	for (uint i = 0; i < apCargo.size(); ++i)
	{
		CvUnit& kCargo = *apCargo[i];
		const YieldTypes eYield = kCargo.getYield();
		const int iStored = kCargo.getYieldStored();
		const int iRemaining = getRemaining(eYield, iStored, kShip, eVoyage);
		if (iRemaining < iStored)
		{
			aiLost[eYield] += iStored - iRemaining;
			// on the map only the end of a cargo is worth a message
			bMessage = bMessage || eVoyage != VOYAGE_TURN || iRemaining == 0;
			kCargo.setYieldStored(iRemaining); // (without goods the cargo unit is gone)
		}
	}

	if (bMessage)
	{
		CvWString szLost;
		for (YieldTypes eYield = FIRST_YIELD; eYield < NUM_YIELD_TYPES; ++eYield)
		{
			if (aiLost[eYield] > 0)
			{
				szLost += CvWString::format(L" %d%c", aiLost[eYield], GC.getYieldInfo(eYield).getChar());
			}
		}
		const CvWString szBuffer = gDLL->getText("TXT_KEY_MENFOLK_SPOILED", kShip.getNameKey(), szLost.GetCString());
		gDLL->UI().addPlayerMessage(kShip.getOwnerINLINE(), false, GC.getEVENT_MESSAGE_TIME(), szBuffer, kShip.coord(), NULL, MESSAGE_TYPE_MINOR_EVENT, kShip.getButton(), COLOR_WHITE, true, true);
	}
}

void CvSpoilage::appendYieldHelp(CvWStringBuffer& szBuffer, YieldTypes eYield)
{
	const int iSpoil = GC.getYieldInfo(eYield).getSpoilAtSea();
	if (isActive() && GC.getYieldInfo(eYield).isCargo() && iSpoil > 0)
	{
		szBuffer.append(NEWLINE);
		if (iSpoil >= 100)
		{
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_SPOIL_ALL_HELP"));
		}
		else
		{
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_SPOIL_YIELD_HELP", iSpoil));
		}
	}
}

void CvSpoilage::appendCargoHelp(CvWStringBuffer& szBuffer, const CvUnit& kCargo)
{
	const YieldTypes eYield = kCargo.getYield();
	const CvUnit* pShip = kCargo.getTransportUnit();
	if (!isActive() || !kCargo.isHuman() || eYield == NO_YIELD || GC.getYieldInfo(eYield).getSpoilAtSea() <= 0 || pShip == NULL || pShip->getDomainType() != DOMAIN_SEA)
	{
		return;
	}
	const int iStored = kCargo.getYieldStored();
	szBuffer.append(NEWLINE);
	szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_SPOIL_CARGO_HELP", getRemaining(eYield, iStored, *pShip, VOYAGE_CROSSING), iStored,
		GC.getYieldInfo(eYield).getChar(), iStored - getRemaining(eYield, iStored, *pShip, VOYAGE_TURN)));
}

void CvSpoilage::appendShipHelp(CvWStringBuffer& szBuffer, const CvUnit& kShip)
{
	if (!isActive() || !kShip.isHuman() || kShip.getDomainType() != DOMAIN_SEA || kShip.getOwnerINLINE() != GC.getGameINLINE().getActivePlayer())
	{
		return;
	}
	std::vector<CvUnit*> apCargo;
	getCargo(kShip, apCargo);
	int aiStored[NUM_YIELD_TYPES] = { 0 };
	int aiRemaining[NUM_YIELD_TYPES] = { 0 };
	for (uint i = 0; i < apCargo.size(); ++i)
	{
		const YieldTypes eYield = apCargo[i]->getYield();
		aiStored[eYield] += apCargo[i]->getYieldStored();
		aiRemaining[eYield] += getRemaining(eYield, apCargo[i]->getYieldStored(), kShip, VOYAGE_CROSSING);
	}
	CvWString szList;
	for (YieldTypes eYield = FIRST_YIELD; eYield < NUM_YIELD_TYPES; ++eYield)
	{
		if (aiRemaining[eYield] < aiStored[eYield])
		{
			szList += CvWString::format(L" %d/%d%c", aiRemaining[eYield], aiStored[eYield], GC.getYieldInfo(eYield).getChar());
		}
	}
	if (!szList.empty())
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_SPOIL_SHIP_HELP", szList.GetCString()));
	}
}

void CvSpoilage::appendShipTypeHelp(CvWStringBuffer& szBuffer, const CvUnitInfo& kShip)
{
	const int iModifier = kShip.getSpoilModifier();
	if (iModifier != 0 && kShip.getDomainType() == DOMAIN_SEA)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText(iModifier < 0 ? "TXT_KEY_MENFOLK_SPOIL_LESS_HELP" : "TXT_KEY_MENFOLK_SPOIL_MORE_HELP", abs(iModifier)));
	}
}
