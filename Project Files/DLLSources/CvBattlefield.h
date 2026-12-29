#pragma once

class CvPlot;
class CvUnit;
class CvWStringBuffer;

// Menfolk: who sees the field, and who carries the word across it. Ideas of Ramstormp's.
// - Overview: a scout, a leader or men on a hill near the unit have sight of the enemy's line. The grand tactics (Tactics.xml, bOverview) come no
//   further than iOverviewPhase without it.
// - Orders: a scout or mounted man who rides away from a leader bears his orders for some turns. The soldiers he comes to take heart, and until their
//   next turn they are led as if their leader stood beside them. A leader who comes himself does the same.
// - Long sight: scouts, and men with certain promotions, look further than the others. That lifts the fog from land we know already, it never
//   uncovers new land: the points for exploring are earned by going there.
// The numbers are among the Rules in Assets/XML/Units/Tactics.xml.
class CvBattlefield
{
public:
	struct Rules
	{
		int iOverviewPhase; // so far the grand tactics come without an overview
		int iOverviewNear; // plots from the unit to the one who watches
		int iOverviewSight; // plots from him to the enemy: scouts, leaders and those with long sight
		int iOverviewHill; // the same for other men on a hill
		int iOrdersTurns;
		int iOrdersMorale; // from a messenger
		int iLeaderMorale; // from a leader who comes himself
		int iOrdersMostMorale; // nobody gets more than this from orders
		int iScoutSight; // plots more
		int iPromotionSight;
		std::vector<int> aiSightPromotions; // PromotionTypes
	};
	static Rules& getRules(); // (CvTactics reads them)

	static bool hasOverview(const CvUnit& kUnit);

	static void onMoved(CvUnit& kUnit, const CvPlot& kFrom);
	static void doTurn(CvUnit& kUnit); // after its tactic and its morale had theirs

	static int getLongSight(const CvUnit& kUnit); // plots more
	static void changeSight(CvUnit& kUnit, const CvPlot& kPlot, bool bIncrement); // together with the usual sight
	static void updateSight(CvUnit& kUnit); // its profession or promotions may have changed

	static void appendUnitHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit);
	static void appendPromotionHelp(CvWStringBuffer& szBuffer, PromotionTypes ePromotion);

private:
	static bool isBearer(const CvUnit& kUnit);
	static bool hasLeader(const CvPlot& kPlot, const CvUnit& kUnit); // somebody else
	static void bringOrders(CvUnit& kUnit);
	static void collectSight(const CvUnit& kUnit, const CvPlot& kPlot, std::vector<int>& aiPlots);
	static void changeCounts(const CvUnit& kUnit, const std::vector<int>& aiPlots, int iChange);
};
