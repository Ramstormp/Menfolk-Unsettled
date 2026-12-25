#pragma once

// Menfolk: outposts. A pioneer builds one on a resource on land outside the reach of the colonies. While a colonist stays there it gathers the main good
// of the resource. As soon as a cart is full it sets out for the nearest colony, unloads there and is gone. If no way leads home, it waits for orders.
// Only human players build outposts so far. The stock is kept in the plot, everything else follows from the plot and who is there.
class CvOutpost
{
public:
	static bool isOutpost(ImprovementTypes eImprovement);
	static bool canBuild(const CvPlot& kPlot, BuildTypes eBuild, PlayerTypes ePlayer); // true for all other builds

	static void doPlotTurn(CvPlot& kPlot);
	static bool doCartTurn(CvUnit& kUnit); // true if the cart is gone
	static int getLoot(const CvPlot& kPlot); // gold for who pillages it

	static void appendPlotHelp(CvWStringBuffer& szBuffer, const CvPlot& kPlot);
	static void appendBuildHelp(CvWStringBuffer& szBuffer, const CvPlot& kPlot, ImprovementTypes eImprovement, PlayerTypes ePlayer);

private:
	static YieldTypes getYield(const CvPlot& kPlot);
	static int getRate(const CvPlot& kPlot, YieldTypes eYield, const CvUnit* pColonist);
	static CvUnit* getColonist(const CvPlot& kPlot);
	static bool isCart(const CvUnit& kUnit);
	static bool isCartWaiting(const CvPlot& kPlot, PlayerTypes ePlayer);
	static void sendCart(CvPlot& kPlot, YieldTypes eYield, PlayerTypes ePlayer);
};
