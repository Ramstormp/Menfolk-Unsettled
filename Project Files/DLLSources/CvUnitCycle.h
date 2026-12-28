#pragma once

// Menfolk: which unit comes next when the last one is done. Units near it come first, and in the middle of a fight
// the view does not leave the field before the blows are struck and everybody close by is done. Then the others follow by themselves.
class CvUnitCycle
{
public:
	static void noteFight(const CvUnit& kUnit, const CvPlot& kPlot);
	static void endFight(); // the player asked for the next unit
	static bool next(); // false: nobody close by has anything left to do, go through the list as before
};
