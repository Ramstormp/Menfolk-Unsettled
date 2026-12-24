#pragma once

// Menfolk: tactics, a kind of fortifying for land units at war. An idea of Ramstormp's; this replaces the tactic promotions.
// - A tactic is chosen once and stays until another one is chosen. It builds up by itself, a phase a turn, up to PHASES.
// - Every phase does something of its own; what, stands in the table in CvTactics.cpp, and the tooltips are made from it. Some tactics stay
//   in the last phase, others go round.
// - Each tactic has some marching phases: up to there it also builds up on the move. A unit that moves in a later phase falls back to them.
// - An attack uses up what has been built up. Without a war the phase is 0: nothing has any effect, but the choice is remembered.
// - Tactics are invented (MENFOLK_TACTIC_YEAR_... in GlobalDefinesAlt.xml). The one which is replaced loses its strength over the next
//   twenty years, and then can no longer be chosen. Natives only know the ambush, and theirs does not grow old.
class CvTactics
{
public:
	enum TacticTypes // (saved: new ones at the end) in the order of the commands: five from COMMAND_TACTIC_DIG_IN, the others from COMMAND_TACTIC_PIKE_BLOCK
	{
		NO_TACTIC = -1,
		TACTIC_DIG_IN,
		TACTIC_SQUARE,
		TACTIC_VOLLEY,
		TACTIC_AMBUSH,
		TACTIC_CARACOLE,
		TACTIC_PIKE_BLOCK,
		TACTIC_SHOT_VOLLEY,
		TACTIC_PLUG_BAYONET,
		TACTIC_SOCKET_BAYONET,
		TACTIC_RANGER,
		TACTIC_CUIRASSIER,
		TACTIC_HUSSAR,
		TACTIC_DEEP_COLUMN,
		NUM_TACTICS
	};
	static const int PHASES = 5;

	static bool isActive();
	static bool canHave(const CvUnit& kUnit, int iTactic); // the kind of unit
	static bool canChoose(const CvUnit& kUnit, int iTactic);
	static void choose(CvUnit& kUnit, int iTactic);
	static int getCommandTactic(CommandTypes eCommand); // NO_TACTIC for the command that ends a tactic
	static bool isTacticCommand(CommandTypes eCommand);

	static void announce(PlayerTypes ePlayer);
	static void doTurn(CvUnit& kUnit);
	static void onMoved(CvUnit& kUnit);

	static int getDefenseModifier(const CvUnit& kDefender, const CvUnit& kAttacker); // percent of the defender's strength
	static int getVolleyDamage(const CvUnit& kDefender, const CvUnit& kAttacker);
	static int getShotDamage(const CvUnit& kAttacker, const CvUnit& kDefender); // before the fight, to the defender
	static int getEscapeChance(const CvUnit& kAttacker);
	static void afterCombat(CvUnit& kAttacker, CvUnit& kDefender);

	static void appendUnitHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit);
	static void appendCombatHelp(CvWStringBuffer& szBuffer, const CvUnit& kAttacker, const CvUnit& kDefender);
	static void appendCommandHelp(CvWStringBuffer& szBuffer, CommandTypes eCommand);

private:
	static int getYear(int iTactic);
	static int getFadeYear(int iTactic);
	static int getStrength(int iTactic, bool bNative); // percent
	static bool isKnown(int iTactic, bool bNative);
	static int getAge(const CvUnit& kUnit); // the strength of its tactic
	static int getTrap(const CvUnit& kUnit);
	static int getAttackModifier(const CvUnit& kAttacker);
	static int AI_getNewest(const CvUnit& kUnit, const int* aiTactics, int iCount);
	static bool isCover(const CvPlot* pPlot);
	static int AI_getBest(const CvUnit& kUnit);
	static void ambush(CvUnit& kAmbusher, CvUnit& kTarget);
};
