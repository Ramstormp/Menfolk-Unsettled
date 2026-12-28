#pragma once

class CvPlayer;
class CvUnit;

// Menfolk: tactics, a kind of fortifying for land units at war. An idea of Ramstormp's; this replaces the tactic promotions.
// - A tactic is chosen once and stays until another one is chosen. It builds up by itself, a phase a turn, up to PHASES.
// - Every phase does something of its own. Some tactics stay in the last phase, others go round.
// - Each tactic has some marching phases: up to there it also builds up on the move. A unit that moves in a later phase falls back to them.
// - An attack uses up what has been built up. Without a war the phase is 0: nothing has any effect, but the choice is remembered.
// - Every nation has to find a new tactic for itself: the years, the battles it fights (most of all those against the new tactic), its military
//   fathers and what other nations do make the chance of each turn. From iCommonYear on everybody has it. Units with the tactic it replaces are
//   drilled in the new one at once.
// - A tactic outmaneuvers all those before it in its line (ReplacedBy), and those in Outmaneuvers. An outmaneuvered unit keeps only a part of its
//   strong points, and all of its weak ones.
// - Some tactics are follow-ups (From): they grow out of certain phases of another one, and keep all but one of the phases it has gathered.
//   They do not make the tactics obsolete which they come from.
// All of them are in Assets/XML/Units/Tactics.xml, with every number. The command COMMAND_TACTIC_X belongs to TACTIC_X.
class CvTactics
{
public:
	static const int NO_TACTIC = -1; // (saved: the place in Tactics.xml, new ones at the end)
	static const int PHASES = 5;

	static bool isActive();
	static bool canHave(const CvUnit& kUnit, int iTactic); // the kind of unit
	static bool canChoose(const CvUnit& kUnit, int iTactic, bool bVisible = false); // bVisible: also a follow-up whose moment has not come
	static void choose(CvUnit& kUnit, int iTactic);
	static int getCommandTactic(CommandTypes eCommand); // NO_TACTIC for the command that ends a tactic
	static bool isTacticCommand(CommandTypes eCommand);
	static const char* getButton(int iTactic);
	static const char* getMapIcon(const CvPlot& kPlot, CvWStringBuffer& szHelp, bool& bEnemy); // above the plot, with the number of the phase; or NULL

	static void doPlayerTurn(PlayerTypes ePlayer);
	static void doTurn(CvUnit& kUnit);
	static void onMoved(CvUnit& kUnit);

	static int getDefenseModifier(const CvUnit& kDefender, const CvUnit& kAttacker); // percent of the defender's strength
	static int getVolleyDamage(const CvUnit& kDefender, const CvUnit& kAttacker);
	static int getShotDamage(const CvUnit& kAttacker, const CvUnit& kDefender); // before the fight, to the defender
	static int getEscapeChance(const CvUnit& kAttacker, const CvUnit& kDefender);
	static void afterCombat(CvUnit& kAttacker, CvUnit& kDefender);

	static void appendPaneHelp(CvWStringBuffer& szBuffer); // of the selected units
	static void appendUnitHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit);
	static void appendCombatHelp(CvWStringBuffer& szBuffer, const CvUnit& kAttacker, const CvUnit& kDefender);
	static void appendCommandHelp(CvWStringBuffer& szBuffer, CommandTypes eCommand);
	static void appendFatherHelp(CvWStringBuffer& szBuffer, FatherTypes eFather);
	static CvWString getPanelText(const CvUnit& kUnit); // with the button in small
	static CvWString getOverview(const CvPlayer& kPlayer); // what the nation knows, and what may come

private:
	static bool isKnown(const CvPlayer& kPlayer, int iTactic);
	static bool isSuperseded(const CvUnit& kUnit, int iTactic); // the unit can have a newer one of the same line
	static int getEntryPhase(const CvUnit& kUnit, int iTactic); // where the unit would begin it now; 0: a follow-up it cannot change to yet
	static bool isWithinReach(const CvUnit& kUnit, int iTactic); // a follow-up of something the unit can begin with
	static bool isInEffect(const CvUnit& kUnit); // at war, and in the woods if it has to be
	static bool isOutmaneuvered(const CvUnit& kUnit, const CvUnit& kEnemy);
	static bool isOutmaneuvering(const CvUnit& kUnit, const CvUnit& kEnemy); // (it has to be formed: from phase 2)
	static int getStrength(const CvUnit& kUnit, const CvUnit& kEnemy); // percent of its strong points
	static int getTrap(const CvUnit& kUnit);
	static int getAttackModifier(const CvUnit& kAttacker, const CvUnit& kDefender);

	static bool isForPlayer(const CvPlayer& kPlayer, int iTactic);
	static int getInspiration(const CvPlayer& kPlayer, int iTactic); // percent, from the nation and its fathers
	static bool isFatherIn(const CvPlayer& kPlayer, int iTactic); // one of those who are named for it
	static int getChance(const CvPlayer& kPlayer, int iTactic); // of 10000 each turn
	static void start(CvPlayer& kPlayer);
	static void learn(CvPlayer& kPlayer, int iTactic, bool bInvented);
	static void addExperience(const CvUnit& kUnit, const CvUnit& kEnemy);

	static bool isCover(const CvPlot* pPlot);
	static int AI_getBest(const CvUnit& kUnit, bool bFollowUps = false); // bFollowUps: only the present one or what grows out of it now
	static int AI_getValue(const CvUnit& kUnit, int iTactic, const int* aiEnemies, const std::vector<int>& aiEnemyTactics);
	static void ambush(CvUnit& kAmbusher, CvUnit& kTarget);
};
