#pragma once

// Menfolk: named places at sea. The player names the water plot a ship is on. The place can then be chosen in the "go to" list of
// the ships and as the destination of a ship that leaves Europe, Africa or Port Royal. The list is kept in CvPlayer.
class CvSeaPlaces
{
public:
	static bool canName(const CvUnit& kUnit, bool bTestVisible);
	static void askName(const CvUnit& kUnit); // opens the window for the name on the computer of the owner
};
