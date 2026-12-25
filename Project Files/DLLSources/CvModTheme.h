#pragma once

// Menfolk: the theme of the windows and popups. The theme language needs paths from the folder of the game on, with the name of the folder of the mod
// in them. So that the mod works in a folder of any name, Assets/Resource/Civ4.thm is written anew at the start if the name has changed.
class CvModTheme
{
public:
	static void use(std::vector<CvArtInfoMisc*>& apArtInfos);
};
