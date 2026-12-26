#pragma once

// Menfolk: the wars of the colonial era (option GAMEOPTION_HISTORICAL_WARS), after the War and Peace script of The_J and Platyping. The wars and
// their years are in Assets/XML/CustomXML/WarNPeace.xml, which is read when the first turn is done; what is told about them is in
// Assets/XML/Text/WarNPeace_GameText.xml. Nothing is saved: an event belongs to the turn in which its year begins.
class CvWarNPeace
{
public:
	static void doTurn();
};
