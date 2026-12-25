#pragma once

// Menfolk: the monasteries of the nations without monks have another name: a Separatist Community in the colonies of England and the Netherlands,
// a Religious Community in those of Sweden and Denmark. All other improvements keep their name.
class CvChurchNames
{
public:
	static CvWString getImprovement(ImprovementTypes eImprovement, PlayerTypes eOwner); // NO_PLAYER: as the active player calls it
	static CvWString getBuild(BuildTypes eBuild, PlayerTypes ePlayer);
	static CvWString getAction(int iAction); // of the active player, with its key

private:
	enum ChurchTypes
	{
		CHURCH_MONASTIC,
		CHURCH_SEPARATIST,
		CHURCH_LUTHERAN,
	};
	static ChurchTypes getChurch(PlayerTypes ePlayer);
};
