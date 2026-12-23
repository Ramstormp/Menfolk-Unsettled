#pragma once

// Menfolk: the game option GAMEOPTION_WEIGHT_AND_BULK: beside its slots a ship has a limit for the weight and one for the bulk of its goods, so
// that heavy and bulky goods together make the fullest load. iWeight and iBulk of a yield are per 100 units (100: normal), iWeightPerSlot and
// iBulkPerSlot of a ship are what each of its slots adds to the limits, as a percentage of a full slot of a normal good (0: no limit).
// Without a real dock (native villages, Africa) only a part of the limits can be loaded in one turn (NATIVE_LOADING_PERCENT,
// AFRICA_LOADING_PERCENT). Passengers only need their slots. The AI loads by slots alone
class CvShipLoad
{
public:
	static bool isLimited(const CvUnit& kShip);
	static int getRoom(const CvUnit& kShip, YieldTypes eYield); // units of the good that weight and bulk allow
	static int getAmount(const CvUnit& kShip, YieldTypes eYield, int iAmount); // iAmount, but not more than can be loaded here now
	static void onLoaded(CvUnit& kShip, YieldTypes eYield, int iAmount);
	static int getPercent(const CvUnit& kShip, bool bBulk); // how full the ship is, -1: no limit

	static void appendYieldHelp(CvWStringBuffer& szBuffer, YieldTypes eYield);
	static void appendShipHelp(CvWStringBuffer& szBuffer, const CvUnit& kShip);
	static void appendShipTypeHelp(CvWStringBuffer& szBuffer, const CvUnitInfo& kShip);

private:
	static bool isActive();
	static int getPlacePercent(const CvUnit& kShip);
	static int getLimit(const CvUnit& kShip, bool bBulk);
	static int getUsed(const CvUnit& kShip, bool bBulk);
	static int getSize(YieldTypes eYield, bool bBulk);
};
