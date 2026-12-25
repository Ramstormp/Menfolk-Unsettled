#pragma once

// Menfolk: a colony of another nation taken in war can stand on land that it once stole from a tribe.
// The tribe does not blame us for the battle, but for what we do with the colony: burn it (they get their land back), keep it, or keep it and pay for the land.
// (the idea is from a suggestion by Loriel in the We The People forum)
class CvTribalLand
{
public:
	// while a colony changes hands after a battle: nobody goes to war with us over the land yet
	class CaptureScope
	{
	public:
		CaptureScope(bool bCapture);
		~CaptureScope();
	private:
		bool m_bOld;
	};
	static bool isCapturing();

	// for a colony taken from another colonial nation this turn
	static bool isTakenFromColonists(const CvCity& kCity);
	static PlayerTypes getClaimant(const CvCity& kCity); // the tribe that most of the stolen land belongs to
	static int getPrice(const CvCity& kCity, PlayerTypes eTribe);

	static void onRaze(const CvCity& kCity, PlayerTypes eTribe); // before it is gone
	static void keep(CvCity& kCity, bool bPay);
	static void decideAI(CvCity& kCity, bool& bRaze, bool& bPay);

	static CvWString getPopupText(const CvCity& kCity, PlayerTypes eTribe, bool bCanRaze);

private:
	static bool isClaimed(const CvCity& kCity, const CvPlot& kPlot, PlayerTypes eTribe);
	static bool isAlly(const CvCity& kCity, PlayerTypes eTribe);
	static int getPlotPrice(const CvCity& kCity, const CvPlot& kPlot, PlayerTypes eTribe);
};
