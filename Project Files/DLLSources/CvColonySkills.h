#pragma once

class CvPopup;
class CvPopupInfo;
class CvPlayer;
class CvCity;

// Menfolk: what a colony gets better at by doing it. A trial with two fields: seafaring (voyages, ships built, fights won at sea) and crafts
// (goods made in workshops, buildings finished). The schools help the field the player chose. Each field has three steps, and at each step the
// player takes one of two small advantages, the other one is gone. Nothing which exists without this is locked. A step is cheaper if
// other colonies the player has met are further. The AI chooses at once.
// The numbers are in GlobalDefinesAlt.xml (MENFOLK_SKILL_..., MENFOLK_SKILLS 0: off).
class CvColonySkills
{
public:
	enum FieldTypes
	{
		FIELD_SEAFARING,
		FIELD_CRAFTS,
		NUM_FIELDS
	};
	enum { NUM_STEPS = 3, NUM_CHOICES = 2 };

	enum PerkTypes // by field, step and choice (see getPerk)
	{
		PERK_DRY_HOLDS, // with the option for spoilage, otherwise ships may cross the ocean with more damage
		PERK_TARRED_HULLS,
		PERK_SHIPWRIGHTS,
		PERK_CAREENING,
		PERK_GUNNERY,
		PERK_TRADE_WINDS,
		PERK_BUILDERS,
		PERK_APPRENTICES,
		PERK_SMITHS,
		PERK_FINE_GOODS,
		PERK_MASTERS,
		PERK_COTTAGE_WORK,
		NUM_PERKS
	};

	enum DeedTypes
	{
		DEED_CROSSING,
		DEED_PORT_ROYAL,
		DEED_SHIP_BUILT,
		DEED_SEA_FIGHT,
		DEED_BUILDING,
		NUM_DEEDS
	};

	static void doTurn(CvPlayer& kPlayer);
	static void doCityTurn(const CvCity& kCity, const int* aiProduced);
	static void onDeed(CvPlayer& kPlayer, DeedTypes eDeed);
	static void onAction(CvPlayer& kPlayer, int iField, int iStep, int iChoice); // field -1: iStep is the field the schools help

	// the advantages: 0 without them
	static int getPerk(const CvPlayer& kPlayer, PerkTypes ePerk);
	static int getSpoilage(const CvPlayer& kPlayer); // percent, negative
	static int getOceanHealth(const CvPlayer& kPlayer); // percent points a ship may have less
	static int getYieldModifier(const CvCity& kCity, YieldTypes eYield);
	static int getTravelTime(const CvPlayer& kPlayer, int iTurns);

	static bool launchPopup(CvPopup* pPopup, CvPopupInfo& info);
	static void onPopup(const CvPopupInfo& info, int iButton);
	static void openOverview(PlayerTypes ePlayer);
	static CvWString getOverview(const CvPlayer& kPlayer);

private:
	enum FieldData // of each field in CvPlayer::m_aiSkills (saved: do not change)
	{
		DATA_POINTS, // tenths
		DATA_CHOICES, // two bits for each step: 0 not taken yet, else the choice + 1
		DATA_ASKED, // turn
		NUM_FIELD_DATA
	};
	enum { DATA_SCHOOL = NUM_FIELDS * NUM_FIELD_DATA, NUM_DATA };

	static bool isActive(const CvPlayer& kPlayer);
	static int getData(const CvPlayer& kPlayer, int iField, FieldData eData);
	static void addPoints(CvPlayer& kPlayer, int iField, int iTenths);
	static int getSteps(const CvPlayer& kPlayer, int iField);
	static int getDiscount(const CvPlayer& kPlayer, int iField);
	static int getCost(const CvPlayer& kPlayer, int iField); // points of the next step
	static bool canChoose(const CvPlayer& kPlayer, int iField);
	static void choose(CvPlayer& kPlayer, int iField, int iChoice);
	static int chooseAI(const CvPlayer& kPlayer, int iField);
	static PerkTypes getPerkOf(int iField, int iStep, int iChoice);
	static CvWString getPerkText(PerkTypes ePerk, bool bHelp);
	static const char* getFieldButton(int iField);
	static CvWString getFieldName(int iField);
	static bool isWorkshopGood(YieldTypes eYield);
};
