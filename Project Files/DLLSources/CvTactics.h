#pragma once

// Menfolk: tactics, a kind of fortifying for land units at war. An idea of Ramstormp's; this replaces the tactic promotions.
// - A tactic is chosen once and stays until another one is chosen. It builds up by itself, a phase a turn, up to PHASES.
// - Each tactic has some marching phases: up to there it also builds up on the move. A unit that moves in a later phase falls back to them.
//   (Caracole only builds up on the move.)
// - An attack uses up what has been built up. Without a war the phase is 0: nothing has any effect, but the choice is remembered.
// - Each tactic does one thing the others do not:
//   Dig in:   everybody on the plot defends better against artillery
//   Square:   defends better against cavalry, but worse against guns and artillery
//   Volley:   an attacker loses health before the fight; then the unit has to reload (a phase less)
//   Ambush:   in forest, jungle or swamp: hurts an enemy who comes next to it, and attacks better from there
//   Caracole: rides away from an attack that goes wrong, but defends worse
class CvTactics
{
public:
	enum TacticTypes // in the order of the commands, from COMMAND_TACTIC_DIG_IN
	{
		NO_TACTIC = -1,
		TACTIC_DIG_IN,
		TACTIC_SQUARE,
		TACTIC_VOLLEY,
		TACTIC_AMBUSH,
		TACTIC_CARACOLE,
		NUM_TACTICS
	};
	static const int PHASES = 5;

	static bool isActive();
	static bool canHave(const CvUnit& kUnit, int iTactic); // the kind of unit
	static bool canChoose(const CvUnit& kUnit, int iTactic);
	static void choose(CvUnit& kUnit, int iTactic);
	static int getCommandTactic(CommandTypes eCommand); // NO_TACTIC for the command that ends a tactic
	static bool isTacticCommand(CommandTypes eCommand);

	static void doTurn(CvUnit& kUnit);
	static void onMoved(CvUnit& kUnit);

	static int getDefenseModifier(const CvUnit& kDefender, const CvUnit& kAttacker); // percent of the defender's strength
	static int getVolleyDamage(const CvUnit& kDefender, const CvUnit& kAttacker);
	static int getEscapeChance(const CvUnit& kAttacker);
	static void afterCombat(CvUnit& kAttacker, CvUnit& kDefender);

	static void appendUnitHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit);
	static void appendCombatHelp(CvWStringBuffer& szBuffer, const CvUnit& kAttacker, const CvUnit& kDefender);
	static void appendCommandHelp(CvWStringBuffer& szBuffer, CommandTypes eCommand);

private:
	static int getMarchPhases(int iTactic);
	static int getPhase(const CvUnit& kUnit, int iTactic); // 0 if it does not have this tactic
	static bool isCover(const CvPlot* pPlot);
	static int getDugIn(const CvUnit& kDefender);
	static int AI_getBest(const CvUnit& kUnit);
	static void ambush(CvUnit& kAmbusher, CvUnit& kTarget);
};
