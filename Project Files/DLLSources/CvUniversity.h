#pragma once

class CvPopup;
class CvPopupInfo;
class CvPlayer;
class CvUnit;

// Menfolk: the school in Europe. A human player pays for a colonist who waits on the dock, and some turns later the colonist is back on the dock
// as an expert. It is a guild school at first (simple trades), later a craft school and at last a university with the learned professions.
// The church next to it trains the clergy (a priest or preacher, and the missionary) from the beginning, it has its own place.
// It costs less than an expert from Europe, but it gives none of the discovery points of the own schools. For converted natives it is half price.
// Now and then the king, or the largest group of a town, asks for a converted native to be sent there, and thanks for it when the studies are done.
// The church can ask too: it pays the passage and the studies of a convert who is to become a priest. Not everyone lives to come home, and a priest
// has more success with missions among the people he comes from (CvHeritage::getMissionBonus).
// While they learn the students are in CvPlayer::m_aStudents, so nobody can load them.
// The numbers are in GlobalDefinesAlt.xml (MENFOLK_STUDY_...).
class CvUniversity
{
public:
	enum { WIDGET_DATA = 100, WIDGET_DATA_CHURCH = 101 }; // of WIDGET_CITY_VIEW: the places in front of the school and the church, where a colonist can be dropped (see CvEuropeScreen.py)

	static void doTurn(CvPlayer& kPlayer);
	static void enroll(CvPlayer& kPlayer, int iUnitId, UnitTypes eExpert);
	static void clear(CvPlayer& kPlayer);
	static void onLoad(CvPlayer& kPlayer); // m_aiStudyWish was read
	static void close(CvPlayer& kPlayer); // Europe is an enemy now

	static void openPopup(PlayerTypes ePlayer, int iUnitId, bool bChurch); // -1: choose the colonist first
	static bool launchPopup(CvPopup* pPopup, CvPopupInfo& info);
	static void onPopup(const CvPopupInfo& info, int iButton);

	static CvWString getHelp(const CvPlayer& kPlayer, bool bChurch);
	static const char* getButton();
	static int getPlaces(bool bChurch);
	static CvUnit* getStudent(const CvPlayer& kPlayer, int iIndex, bool bChurch); // NULL: a free place
	static bool isClergy(UnitTypes eExpert);

private:
	enum WishData // CvPlayer::m_aiStudyWish (saved: new ones at the end)
	{
		WISH_CITY, // or ASKED_BY_KING, ASKED_BY_CHURCH
		WISH_HERITAGE,
		WISH_LAST_TURN, // to begin the studies, 0: nobody asks for anything
		WISH_STUDENT, // unit, -1: not begun
		WISH_NEXT_TURN, // nobody asks before
		NUM_WISH_DATA
	};

	enum { ASKED_BY_KING = -1, ASKED_BY_CHURCH = -2 };

	static bool isConvert(const CvUnit& kUnit);
	static bool isChurchWish(const CvPlayer& kPlayer); // and nobody has been sent yet
	static CvWString getChurchText(const CvPlayer& kPlayer, const char* szKey);
	static int getChurchGold();
	static void changeChurchAttitude(const CvPlayer& kPlayer, int iChange);
	static bool dies(CvPlayer& kPlayer, CvUnit* pStudent); // (deletes the student)
	static bool hasWish(const CvPlayer& kPlayer);
	static void doWish(CvPlayer& kPlayer);
	static void endWish(CvPlayer& kPlayer);
	static void thank(CvPlayer& kPlayer, const CvUnit& kExpert);
	static int getGift(bool bKing, int iLevel);
	static CvWString getWishText(const CvPlayer& kPlayer);
	static void message(const CvPlayer& kPlayer, const CvWString& szText, const char* szButton, bool bMajor);
	static int getStage(); // 1 - 3: the highest level that is taught
	static CvWString getName(bool bChurch = false);
	static int getNumStudents(const CvPlayer& kPlayer, bool bChurch);
	static bool canStudy(const CvPlayer& kPlayer, const CvUnit& kUnit);
	static bool isTaught(const CvPlayer& kPlayer, UnitTypes eExpert, bool bChurch);
	static int getPrice(const CvPlayer& kPlayer, const CvUnit& kUnit, UnitTypes eExpert); // 0: the church pays
	static int getTurns(const CvUnit& kUnit, UnitTypes eExpert);
	static CvWString getStudentList(const CvPlayer& kPlayer, bool bChurch);
};
