#pragma once

// Menfolk: native scouts. A unit in or next to a native village can ask what its people see. Everything within some plots of the village is then visible
// until the turn is over, the moves of the others included. It costs gold, less the better they like us, and nothing where our missionary or trader lives.
// They refuse who they dislike, and do not tell on a friend of theirs we are at war with.
// Which team a village reports to is kept in the village (CvCity::getScoutTeam), so that the sight can be taken back.
class CvNativeScouts
{
public:
	static bool canAsk(const CvUnit& kUnit, bool bTestVisible);
	static void ask(CvUnit& kUnit);
	static void endReport(CvCity& kVillage);
	static void doTurn(); // of the game: all reports end

	static void appendCommandHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit);

private:
	static CvCity* findVillage(const CvUnit& kUnit);
	static bool isOwnPeopleThere(const CvCity& kVillage, PlayerTypes ePlayer);
	static bool isDisliked(const CvCity& kVillage, PlayerTypes ePlayer);
	static PlayerTypes getProtectedEnemy(const CvCity& kVillage, PlayerTypes ePlayer);
	static int getPrice(const CvCity& kVillage, PlayerTypes ePlayer);
	static void changeSight(const CvCity& kVillage, TeamTypes eTeam, int iChange);
	static int countEnemies(const CvCity& kVillage, TeamTypes eTeam);
};
