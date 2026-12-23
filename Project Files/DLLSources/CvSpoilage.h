#pragma once

// Menfolk: the game option GAMEOPTION_SPOILAGE: goods on ships spoil at sea. iSpoilAtSea of a yield is the part (percent) that is lost
// on one ocean crossing, iSpoilModifier of a ship changes it, and so does damage of the ship. The trip to Port Royal costs a fifth and a
// turn at sea on the map a tenth of that. No random numbers: the loss is the same every time and is shown before. The ships of the AI
// lose nothing, but they do not take goods to Europe which spoil quickly

class CvSpoilage
{
public:
	enum VoyageTypes
	{
		VOYAGE_CROSSING,
		VOYAGE_PORT_ROYAL,
		VOYAGE_TURN,
	};

	static bool isActive();
	static bool isSpoilingQuickly(YieldTypes eYield); // not worth a crossing (for the AI)
	static int getRemaining(YieldTypes eYield, int iAmount, const CvUnit& kShip, VoyageTypes eVoyage);
	static void doVoyage(CvUnit& kShip, VoyageTypes eVoyage);

	static void appendYieldHelp(CvWStringBuffer& szBuffer, YieldTypes eYield);
	static void appendCargoHelp(CvWStringBuffer& szBuffer, const CvUnit& kCargo);
	static void appendShipHelp(CvWStringBuffer& szBuffer, const CvUnit& kShip);
	static void appendShipTypeHelp(CvWStringBuffer& szBuffer, const CvUnitInfo& kShip);

private:
	static void getCargo(const CvUnit& kShip, std::vector<CvUnit*>& apCargo);
};
