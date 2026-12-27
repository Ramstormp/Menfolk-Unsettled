#pragma once

class CvPopup;
class CvXMLLoadUtility;

// Menfolk: where in the mother country the colonists come from (the lists <Heritages> of the nations in CIV4CivilizationInfos.xml).
// Every European colonist has a heritage for life (CvUnit::getHeritage), a child takes after the people of the colony it is born in.
// The largest group of a colony, if it is a third of it or more, gives it a bonus, and now and then the two largest groups each want a building,
// or a master of some trade to live among them (only of a human player, <PeopleWishes>):
// the player promises one of them, or refuses both. A pleased group makes more of what it works on, a refused one less, and after a broken promise somebody leaves.
// The Africans have theirs too: their peoples are listed with the barbarians in that file, and which of them came depends on the nation that carried them
// and on the year. They keep it in bondage, in flight and in freedom. The enslaved ask for no building and lead no clan, the freed do.
// If one of the largest group is Clannish the colony is the clan town of that group and he leads it, as long as he lives there: a larger bonus and
// more of the same people from across the sea, but what they are promised and refused counts more, and the others move away one by one.
// The other numbers are in GlobalDefinesAlt.xml (MENFOLK_HERITAGE_..., MENFOLK_CLAN_...).
class CvHeritage
{
public:
	enum HeritageTypes
	{
		NO_HERITAGE = -1,
		NUM_HERITAGES = 96, // places for them, those of all nations together; the numbers follow the XML
		NUM_OLD_HERITAGES = 9, // in savegames without the names
		FOREIGN_NATION = 1000, // + civilization: he came from the colonies of another nation, and belongs to none of the groups
	};

	// what somebody thinks of the church and the king; about one in three thinks of it at all.
	// Who lives in a colony that suits him makes one more of what he works on, elsewhere nothing happens.
	enum CharacterTypes
	{
		CHARACTER_UNKNOWN = -1,
		CHARACTER_NONE,
		CHARACTER_LOYALIST, // for both: a large colony with a church
		CHARACTER_PATRIOT, // for the church, against the king: a colony with a town hall
		CHARACTER_NONCONFORMIST, // against the church, for the king: among other people
		CHARACTER_SEPARATIST, // against both: a small colony without a church
		CHARACTER_CLANNISH, // his own people before both: a colony where they lead, and he leads them
		NUM_CHARACTERS,
	};

	enum
	{
		NUM_BEACH_PLACES = 4, // people for sale on the beach of Africa
		WIDGET_DATA_BEACH = 102, // of WIDGET_CITY_VIEW, with the place (see CvAfricaScreen.py; the others are in CvUniversity)
	};

	enum MajorityTypes // (other values of CvCity::getHeritageMajority)
	{
		MAJORITY_MIXED = -2,
		MAJORITY_UNKNOWN = -3, // to be counted again
	};

	enum StateTypes // what a colony remembers (CvCity::getHeritageState), 0 is nothing; heritages and buildings are saved + 1
	{
		STATE_MOOD, // NUM_HERITAGES of them
		STATE_MOOD_TURNS = STATE_MOOD + NUM_HERITAGES,
		STATE_DEMAND_HERITAGE = STATE_MOOD_TURNS + NUM_HERITAGES, // 2
		STATE_DEMAND_BUILDING = STATE_DEMAND_HERITAGE + 2, // 2 (or a person, see PERSON_WISH)
		STATE_PROMISE_HERITAGE = STATE_DEMAND_BUILDING + 2,
		STATE_PROMISE_BUILDING,
		STATE_PROMISE_TURNS,
		STATE_PAUSE, // turns until somebody may want something again
		STATE_STARTED,
		STATE_OUTGROWN, // the player was told that it is too large for its Separatists
		STATE_CLAN, // whose clan town it was last turn
		NUM_STATES, // (new ones: see convertSavedStates)
	};

	static void readXML(CvXMLLoadUtility* pXML, const char* szCivilization);
	static std::vector<CvWString> getSaveNames();
	static void setSaveNames(std::vector<CvWString> aszNames); // before the units and colonies of a savegame are read; empty: an old one
	static int fromSave(int iHeritage);
	static void convertSavedStates(std::vector<int>& aiStates);

	static void assign(CvUnit& kUnit, const CvPlot* pPlot); // gives it a heritage if it should have one
	static void inherit(CvUnit& kUnit, const CvUnit& kFrom); // kUnit is the same person as kFrom, perhaps now with another nation
	static void setTribe(CvUnit& kUnit, PlayerTypes eTribe); // of a converted native
	static PlayerTypes getTribe(const CvUnit& kUnit);
	static void findTribe(CvUnit& kUnit, const CvPlot* pPlot = NULL); // if it is not known
	static int getMissionBonus(const CvUnit& kUnit, PlayerTypes eTribe); // percent, of a native priest among the own people
	static bool isAfrican(int iHeritage);
	static CvWString getOneName(int iHeritage); // one of the people: Finn
	static int getClergyDiscount(const CvUnit& kUnit); // percent, of the price of a priest's studies

	// who waits in Europe and in Africa (of human players)
	static void removeDock(CvPlayer& kPlayer, int iIndex); // CvPlayer::m_aDocksNextUnits lost that one
	static void leaveDock(CvPlayer& kPlayer, int iIndex, CvUnit* pUnit); // he became pUnit, and another one waits in his place
	static CvWString getDockHelp(const CvPlayer& kPlayer, int iIndex);
	static CvWString getHomeText(const CvUnit& kUnit); // the story of the land it comes from
	static bool isForSale(const CvPlayer& kPlayer, int iPlace);
	static UnitTypes getBeachUnit(const CvPlayer& kPlayer);
	static CvWString getBeachHelp(const CvPlayer& kPlayer, int iPlace);
	static void leaveBeach(CvPlayer& kPlayer, int iPlace, CvUnit& kUnit);
	static void convertSavedPeople(std::vector<int>& aiPeople);

	static void setNation(CvUnit& kUnit, PlayerTypes eFrom); // came from the colonies of that player
	static CvWString getName(int iHeritage); // the people: Finns
	static CvWString getMajorityName(const CvCity& kCity); // empty: no majority
	static int getPromiseTurnsLeft(const CvCity& kCity); // turns left to keep our word, 0: nothing is promised
	static CvWString getPromiseText(const CvCity& kCity, int iForm); // 0: with the people, 1: short, 2: for the tooltip

	static bool isContent(const CvCity& kCity, const CvUnit& kUnit);
	static const CvUnit* getClanLeader(const CvCity& kCity); // NULL: not a clan town
	static int countMajority(const CvCity& kCity); // (slow, use CvCity::getHeritageMajority)
	static int getYieldModifier(const CvCity& kCity, YieldTypes eYield); // percent
	static int getTradeModifier(const CvCity& kCity); // percent, domestic market
	static int getWorkModifier(const CvUnit& kUnit); // percent
	static int getPayDiscount(const CvUnit& kUnit); // gold per turn

	static void doPlayerTurn(PlayerTypes ePlayer);
	static void doTurn(CvCity& kCity);
	static void answer(CvCity& kCity, int iChoice); // 0 or 1: a promise to that group, 2: no to both
	static void pleased(CvCity& kCity, int iHeritage); // like after a kept promise
	static bool launchPopup(CvPopup* pPopup, const CvCity* pCity);

	static CvWString getEthnicityHelp(const CvUnit& kUnit); // the ethnicity in the tooltip, empty: no heritage
	static void appendUnitHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit);
	static void appendCityHelp(CvWStringBuffer& szBuffer, const CvCity& kCity);
};
