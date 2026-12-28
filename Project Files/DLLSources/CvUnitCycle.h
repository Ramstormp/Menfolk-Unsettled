#pragma once

// Menfolk: which unit comes next when the last one is done. Units near it come first, and in the middle of a fight
// the view does not leave the field at all: once nobody close by can move, the player picks the next unit himself.
// The key and the button for the next unit work as ever.
class CvUnitCycle
{
public:
	static void noteFight(const CvUnit& kUnit, const CvPlot& kPlot);
	static void endFight(); // the player asked for the next unit
	static bool next(); // false: nobody close by and no fight, go through the list as before
};
