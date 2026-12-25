#include "CvGameCoreDLL.h"
#include "CvModTheme.h"
#include <fstream>
#include <sstream>
#include <cstring>

static std::string readFile(const std::string& szFile)
{
	std::ifstream input(szFile.c_str());
	std::stringstream buffer;
	buffer << input.rdbuf();
	return buffer.str();
}

void CvModTheme::use(std::vector<CvArtInfoMisc*>& apArtInfos)
{
	if (GC.getDefineINT("MENFOLK_THEME") == 0)
	{
		return;
	}
	std::string szFolder = gDLL->getModName(); // Mods\\Name\\ with a backslash
	for (unsigned int i = 0; i < szFolder.size(); ++i)
	{
		if (szFolder[i] == '\\')
		{
			szFolder[i] = '/';
		}
	}
	if (szFolder.empty())
	{
		return;
	}
	if (szFolder[szFolder.size() - 1] != '/')
	{
		szFolder += '/';
	}
	szFolder += "Assets/Resource";

	const std::string szTheme = szFolder + "/Themes/Civ4/Civ4Theme.thm";
	if (readFile(szTheme).empty())
	{
		return; // no theme in the mod: that of the game
	}
	const std::string szFile = szFolder + "/Civ4.thm";
	const std::string szText = "// Menfolk: written by the DLL at the start (CvModTheme), with the folder the mod is in now\n\nresource_path \"" + szFolder + "\";\n\ninclude \"" + szTheme + "\";\n";
	if (readFile(szFile) != szText)
	{
		std::ofstream output(szFile.c_str());
		output << szText;
		output.close();
		if (readFile(szFile) != szText)
		{
			return; // (not allowed to write there)
		}
	}
	for (unsigned int i = 0; i < apArtInfos.size(); ++i)
	{
		if (apArtInfos[i] != NULL && strcmp(apArtInfos[i]->getTag(), "DEFAULT_THEME_NAME") == 0)
		{
			apArtInfos[i]->setPath(szFile.c_str());
		}
	}
}
