#include "CvGameCoreDLL.h"
#include "CvShipLoad.h"

bool CvShipLoad::isActive()
{
	return GC.getGameINLINE().isOption(GAMEOPTION_WEIGHT_AND_BULK);
}

bool CvShipLoad::isLimited(const CvUnit& kShip)
{
	return isActive() && kShip.isHuman() && kShip.getDomainType() == DOMAIN_SEA && kShip.cargoSpace() > 0
		&& kShip.getUnitInfo().getWeightPerSlot() > 0 && kShip.getUnitInfo().getBulkPerSlot() > 0;
}

int CvShipLoad::getSize(YieldTypes eYield, bool bBulk)
{
	const CvYieldInfo& kYield = GC.getYieldInfo(eYield);
	return std::max(1, bBulk ? kYield.getBulk() : kYield.getWeight());
}

// (limits and loads are counted in hundredths)
int CvShipLoad::getLimit(const CvUnit& kShip, bool bBulk)
{
	const int iPerSlot = bBulk ? kShip.getUnitInfo().getBulkPerSlot() : kShip.getUnitInfo().getWeightPerSlot();
	return kShip.cargoSpace() * GC.getGameINLINE().getCargoYieldCapacity() * iPerSlot;
}

int CvShipLoad::getUsed(const CvUnit& kShip, bool bBulk)
{
	const CvPlot* pPlot = kShip.plot();
	if (pPlot == NULL || !kShip.hasCargo())
	{
		return 0;
	}
	int iUsed = 0;
	for (CLLNode<IDInfo>* pUnitNode = pPlot->headUnitNode(); pUnitNode != NULL; pUnitNode = pPlot->nextUnitNode(pUnitNode))
	{
		const CvUnit* pLoopUnit = ::getUnit(pUnitNode->m_data);
		if (pLoopUnit != NULL && pLoopUnit->getTransportUnit() == &kShip && pLoopUnit->getYield() != NO_YIELD)
		{
			iUsed += pLoopUnit->getYieldStored() * getSize(pLoopUnit->getYield(), bBulk);
		}
	}
	return iUsed;
}

int CvShipLoad::getRoom(const CvUnit& kShip, YieldTypes eYield)
{
	const int iWeight = (getLimit(kShip, false) - getUsed(kShip, false)) / getSize(eYield, false);
	const int iBulk = (getLimit(kShip, true) - getUsed(kShip, true)) / getSize(eYield, true);
	return std::max(0, std::min(iWeight, iBulk));
}

// how much of its limits a ship can load in one turn where it is
int CvShipLoad::getPlacePercent(const CvUnit& kShip)
{
	if (kShip.getUnitTravelState() == UNIT_TRAVEL_STATE_IN_AFRICA)
	{
		static const int iAfrica = GC.getDefineINT("AFRICA_LOADING_PERCENT");
		return iAfrica;
	}
	if (kShip.getUnitTravelState() == NO_UNIT_TRAVEL_STATE && kShip.plot() != NULL)
	{
		const CvCity* pCity = kShip.plot()->getPlotCity();
		if (pCity != NULL && pCity->isNative())
		{
			static const int iNative = GC.getDefineINT("NATIVE_LOADING_PERCENT");
			return iNative;
		}
	}
	return 100;
}

int CvShipLoad::getAmount(const CvUnit& kShip, YieldTypes eYield, int iAmount)
{
	if (iAmount <= 0 || !isLimited(kShip))
	{
		return iAmount;
	}
	iAmount = std::min(iAmount, getRoom(kShip, eYield));

	const int iPercent = getPlacePercent(kShip);
	if (iPercent < 100)
	{
		const int iWeight = (getLimit(kShip, false) / 100 * iPercent - kShip.getLoadedThisTurn(false)) / getSize(eYield, false);
		const int iBulk = (getLimit(kShip, true) / 100 * iPercent - kShip.getLoadedThisTurn(true)) / getSize(eYield, true);
		iAmount = std::min(iAmount, std::max(0, std::min(iWeight, iBulk)));
	}
	return iAmount;
}

void CvShipLoad::onLoaded(CvUnit& kShip, YieldTypes eYield, int iAmount)
{
	if (iAmount > 0 && isLimited(kShip) && getPlacePercent(kShip) < 100)
	{
		kShip.changeLoadedThisTurn(iAmount * getSize(eYield, false), iAmount * getSize(eYield, true));
	}
}

int CvShipLoad::getPercent(const CvUnit& kShip, bool bBulk)
{
	if (!isLimited(kShip))
	{
		return -1;
	}
	return getUsed(kShip, bBulk) / std::max(1, getLimit(kShip, bBulk) / 100);
}

void CvShipLoad::appendYieldHelp(CvWStringBuffer& szBuffer, YieldTypes eYield)
{
	if (isActive() && GC.getYieldInfo(eYield).isCargo())
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_LOAD_YIELD_HELP", getSize(eYield, false), getSize(eYield, true)));
	}
}

void CvShipLoad::appendShipHelp(CvWStringBuffer& szBuffer, const CvUnit& kShip)
{
	if (!isLimited(kShip) || kShip.getOwnerINLINE() != GC.getGameINLINE().getActivePlayer())
	{
		return;
	}
	szBuffer.append(NEWLINE);
	szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_LOAD_SHIP_HELP", getUsed(kShip, false) / 100, getLimit(kShip, false) / 100,
		getUsed(kShip, true) / 100, getLimit(kShip, true) / 100));

	const int iPercent = getPlacePercent(kShip);
	if (iPercent < 100)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_LOAD_PLACE_HELP",
			std::max(0, getLimit(kShip, false) / 100 * iPercent - kShip.getLoadedThisTurn(false)) / 100,
			std::max(0, getLimit(kShip, true) / 100 * iPercent - kShip.getLoadedThisTurn(true)) / 100));
	}
}

void CvShipLoad::appendShipTypeHelp(CvWStringBuffer& szBuffer, const CvUnitInfo& kShip)
{
	if (isActive() && kShip.getDomainType() == DOMAIN_SEA && kShip.getWeightPerSlot() > 0 && kShip.getBulkPerSlot() > 0)
	{
		const int iSlots = kShip.getCargoSpace() * GC.getGameINLINE().getCargoYieldCapacity();
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_LOAD_TYPE_HELP", iSlots * kShip.getWeightPerSlot() / 100, iSlots * kShip.getBulkPerSlot() / 100));
	}
}
