#pragma once

// Menfolk: maps have to be brought home (option GAMEOPTION_MAPS_BROUGHT_HOME, or MENFOLK_FIELD_MAP_ALWAYS). What a human player's people see
// on land for the first time is only on their own map (CvUnit::m_aiFieldMap) until they come to a colony of ours or to Europe. If they die before that,
// the plots nobody else has seen are unknown again. The points for the Founding Fathers are given when a plot is known at home.
// What ships (and those on board), colonies and natives show us is known at home at once, and so is everything before the first colony.

class CvPlot;
class CvUnit;
class CvWStringBuffer;

class CvFieldMap
{
public:
	// while a unit looks around
	class Look
	{
	public:
		Look(const CvUnit* pUnit, TeamTypes eTeam);
		~Look();
	private:
		CvUnit* m_pBefore;
	};

	static void setDirty(); // another map or game
	static bool isLooking(TeamTypes eTeam); // on behalf of somebody who has to bring it home
	static void see(const CvPlot& kPlot, TeamTypes eTeam, bool bNew);
	static bool isOnlyOnFieldMap(const CvPlot& kPlot, TeamTypes eTeam);
	static void grantFatherPoints(const CvPlot& kPlot, TeamTypes eTeam);

	static void arrive(CvUnit& kUnit); // if it is at home now its map is known there
	static void deliver(CvUnit& kUnit);
	static void inherit(CvUnit& kUnit, const CvUnit& kFrom); // kUnit has the map of kFrom too
	static void lose(CvUnit& kUnit); // it died

	static void showPlots();
	static void appendUnitHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit);
};
