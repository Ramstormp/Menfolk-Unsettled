#pragma once

// Menfolk: professional soldiers want pay. Nothing is taken by itself: what they are owed adds up until the player pays with the button
// below the gold (PLAYER_ACTION_PAY_SOLDIERS). The button only comes up when a larger sum is owed: the bill. From then on the turns without
// pay count: soldiers who wait too long no longer heal, and later they fight worse.
// Paid are people whose trade is war, and with less gold all others who bear arms (militia). Town guards and scouts are not. The AI only
// pays the professionals.
// A soldier who works in a colony or stands on town guard earns nothing, but keeps what is owed.
// The amounts and turns are in GlobalDefinesAlt.xml (MENFOLK_PAY_...).
class CvSoldierPay
{
public:
	enum InfoTypes // (used by Python: CyPlayer::getSoldierPayInfo)
	{
		INFO_OWED,
		INFO_PER_TURN,
		INFO_SOLDIERS,
		INFO_LONGEST_WAIT,
		INFO_NO_HEAL_TURNS,
		INFO_WEAK_TURNS,
		INFO_BILL, // what is owed if the bill is there, otherwise 0
	};

	static int getClassRate(UnitClassTypes eUnitClass); // gold per turn under arms, 0 for those who are not professional soldiers
	static int getRate(const CvUnit& kUnit); // what it earns now
	static bool isRefusingToHeal(const CvUnit& kUnit);
	static int getStrengthModifier(const CvUnit& kUnit); // percent, 0 or less

	static void doTurn(PlayerTypes ePlayer);
	static int pay(PlayerTypes ePlayer, int iBudget); // the longest waiting first; returns how many got their pay
	static void payByOrder(PlayerTypes ePlayer); // of a human
	static int getInfo(PlayerTypes ePlayer, int iInfo);

	static void appendUnitHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit);
};
