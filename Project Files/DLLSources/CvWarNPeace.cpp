#include "CvGameCoreDLL.h"
#include "CvWarNPeace.h"
#include "CvDLLInterfaceIFaceBase.h"
#include "CvPopupInfo.h"
#include <fstream>
#include <sstream>

namespace
{
	enum EventKinds
	{
		EVENT_NEWS,
		EVENT_WAR,
		EVENT_PEACE,
	};

	struct WarEvent
	{
		int iYear;
		EventKinds eKind;
		std::string szMessage;
	};

	struct War
	{
		std::string szName;
		std::vector<CivilizationTypes> aeSides[2];
		std::vector<WarEvent> aEvents;
	};

	std::vector<War> aWars;

	std::string readFile(const std::string& szFile)
	{
		std::ifstream input(szFile.c_str());
		std::stringstream buffer;
		buffer << input.rdbuf();
		return buffer.str();
	}

	std::string trim(const std::string& szText)
	{
		const std::string::size_type iFirst = szText.find_first_not_of(" \t\r\n");
		if (iFirst == std::string::npos)
		{
			return "";
		}
		return szText.substr(iFirst, szText.find_last_not_of(" \t\r\n") - iFirst + 1);
	}

	// what stands between <tag> and </tag>, from iPos on; iPos is then behind it
	bool readTag(const std::string& szText, const char* szTag, std::string::size_type& iPos, std::string& szValue)
	{
		const std::string szOpen = std::string("<") + szTag + ">";
		const std::string szClose = std::string("</") + szTag + ">";
		const std::string::size_type iOpen = szText.find(szOpen, iPos);
		if (iOpen == std::string::npos)
		{
			return false;
		}
		const std::string::size_type iClose = szText.find(szClose, iOpen);
		if (iClose == std::string::npos)
		{
			return false;
		}
		szValue = trim(szText.substr(iOpen + szOpen.size(), iClose - iOpen - szOpen.size()));
		iPos = iClose + szClose.size();
		return true;
	}

	std::string getTag(const std::string& szText, const char* szTag)
	{
		std::string::size_type iPos = 0;
		std::string szValue;
		readTag(szText, szTag, iPos, szValue);
		return szValue;
	}

	void readSide(const std::string& szList, std::vector<CivilizationTypes>& aeSide)
	{
		std::stringstream list(szList);
		std::string szCivilization;
		while (std::getline(list, szCivilization, ','))
		{
			const int iCivilization = GC.getInfoTypeForString(trim(szCivilization).c_str(), true);
			if (iCivilization >= 0)
			{
				aeSide.push_back(static_cast<CivilizationTypes>(iCivilization));
			}
		}
	}

	void readWars()
	{
		static bool bRead = false;
		if (bRead)
		{
			return;
		}
		bRead = true;
		std::string szText = readFile(std::string(gDLL->getModName()) + "Assets/XML/CustomXML/WarNPeace.xml");
		std::string::size_type iComment;
		while ((iComment = szText.find("<!--")) != std::string::npos)
		{
			const std::string::size_type iEnd = szText.find("-->", iComment);
			szText.erase(iComment, iEnd == std::string::npos ? std::string::npos : iEnd + 3 - iComment);
		}
		std::string::size_type iPos = 0;
		std::string szWar;
		while (readTag(szText, "War", iPos, szWar))
		{
			War kWar;
			kWar.szName = getTag(szWar, "Name");
			readSide(getTag(szWar, "Attackers"), kWar.aeSides[0]);
			readSide(getTag(szWar, "Defenders"), kWar.aeSides[1]);
			std::string::size_type iEventPos = 0;
			std::string szEvent;
			while (readTag(szWar, "Event", iEventPos, szEvent))
			{
				const std::string szKind = getTag(szEvent, "bWar");
				WarEvent kEvent;
				kEvent.iYear = atoi(getTag(szEvent, "iDate").c_str());
				kEvent.eKind = szKind == "1" ? EVENT_WAR : (szKind == "0" ? EVENT_PEACE : EVENT_NEWS);
				kEvent.szMessage = getTag(szEvent, "Message");
				kWar.aEvents.push_back(kEvent);
			}
			aWars.push_back(kWar);
		}
	}

	bool isOnSide(const std::vector<CivilizationTypes>& aeSide, CivilizationTypes eCivilization)
	{
		return std::find(aeSide.begin(), aeSide.end(), eCivilization) != aeSide.end();
	}

	// the colonies and natives of this game on this side (not the kings: they have civilizations of their own)
	void getPlayers(const std::vector<CivilizationTypes>& aeSide, std::vector<PlayerTypes>& aePlayers)
	{
		for (PlayerTypes ePlayer = FIRST_PLAYER; ePlayer < NUM_PLAYER_TYPES; ++ePlayer)
		{
			const CvPlayer& kPlayer = GET_PLAYER(ePlayer);
			if (kPlayer.isAlive() && isOnSide(aeSide, kPlayer.getCivilizationType()))
			{
				aePlayers.push_back(ePlayer);
			}
		}
	}

	// a war with natives who are not in this game does not take place
	bool isNativeSide(const std::vector<CivilizationTypes>& aeSide)
	{
		for (unsigned int i = 0; i < aeSide.size(); ++i)
		{
			if (!GC.getCivilizationInfo(aeSide[i]).isNative())
			{
				return false;
			}
		}
		return !aeSide.empty();
	}

	void changeWar(PlayerTypes eFirst, PlayerTypes eSecond, bool bWar)
	{
		TeamTypes eAttacker = GET_PLAYER(eFirst).getTeam();
		TeamTypes eDefender = GET_PLAYER(eSecond).getTeam();
		if (eAttacker == eDefender || GET_TEAM(eAttacker).isAtWar(eDefender) == bWar || GET_TEAM(eAttacker).isPermanentWarPeace(eDefender)
			|| GET_TEAM(eAttacker).isInRevolution() || GET_TEAM(eDefender).isInRevolution())
		{
			return;
		}
		if (!bWar)
		{
			GET_TEAM(eAttacker).makePeace(eDefender);
			return;
		}
		const bool bNatives = GET_PLAYER(eFirst).isNative() && GET_PLAYER(eSecond).isNative();
		if ((!bNatives && !GET_TEAM(eAttacker).isHasMet(eDefender)) || GET_TEAM(eAttacker).isNativeWarTooEarly(eDefender) || GET_TEAM(eDefender).isNativeWarTooEarly(eAttacker))
		{
			return;
		}
		if (GET_TEAM(eAttacker).isHuman()) // the player does not declare war without wanting to: the others do
		{
			std::swap(eAttacker, eDefender);
		}
		GET_TEAM(eAttacker).declareWar(eDefender, false, WARPLAN_TOTAL);
	}

	void tell(const War& kWar, const WarEvent& kEvent, const std::vector<PlayerTypes>& aeFirst, const std::vector<PlayerTypes>& aeSecond)
	{
		std::vector<PlayerTypes> aeAll(aeFirst);
		aeAll.insert(aeAll.end(), aeSecond.begin(), aeSecond.end());
		for (PlayerTypes ePlayer = FIRST_PLAYER; ePlayer < NUM_PLAYER_TYPES; ++ePlayer)
		{
			const CvPlayer& kPlayer = GET_PLAYER(ePlayer);
			if (!kPlayer.isAlive() || !kPlayer.isHuman())
			{
				continue;
			}
			const bool bOwn = isOnSide(kWar.aeSides[0], kPlayer.getCivilizationType()) || isOnSide(kWar.aeSides[1], kPlayer.getCivilizationType());
			bool bKnown = bOwn;
			for (unsigned int i = 0; i < aeAll.size(); ++i)
			{
				bKnown = bKnown || GET_TEAM(kPlayer.getTeam()).isHasMet(GET_PLAYER(aeAll[i]).getTeam());
			}
			if (!bKnown)
			{
				continue;
			}
			const CvWString szName = gDLL->getText(kWar.szName.c_str());
			const CvWString szMessage = gDLL->getText(kEvent.szMessage.c_str());
			// the wars of others only as news, except when they break out among the peoples of this game
			if (bOwn || (kEvent.eKind == EVENT_WAR && !aeFirst.empty() && !aeSecond.empty()))
			{
				CvPopupInfo* pInfo = new CvPopupInfo(BUTTONPOPUP_TEXT);
				pInfo->setText(gDLL->getText("TXT_KEY_WNP_POPUP", szName.GetCString(), kEvent.iYear, szMessage.GetCString()));
				gDLL->getInterfaceIFace()->addPopup(pInfo, ePlayer);
			}
			gDLL->UI().addPlayerMessage(ePlayer, false, GC.getEVENT_MESSAGE_TIME(), gDLL->getText("TXT_KEY_WNP_NEWS", szName.GetCString(), szMessage.GetCString()), "AS2D_POSITIVE_DINK", MESSAGE_TYPE_INFO);
		}
	}
}

void CvWarNPeace::doTurn()
{
	const CvGame& kGame = GC.getGameINLINE();
	if (!kGame.isOption(GAMEOPTION_HISTORICAL_WARS) || kGame.getGameTurn() <= 0)
	{
		return;
	}
	readWars();
	const int iLastYear = kGame.getTurnYear(kGame.getGameTurn() - 1);
	const int iYear = kGame.getTurnYear(kGame.getGameTurn());
	for (unsigned int i = 0; i < aWars.size(); ++i)
	{
		const War& kWar = aWars[i];
		for (unsigned int j = 0; j < kWar.aEvents.size(); ++j)
		{
			const WarEvent& kEvent = kWar.aEvents[j];
			if (kEvent.iYear <= iLastYear || kEvent.iYear > iYear)
			{
				continue;
			}
			std::vector<PlayerTypes> aeFirst;
			std::vector<PlayerTypes> aeSecond;
			getPlayers(kWar.aeSides[0], aeFirst);
			getPlayers(kWar.aeSides[1], aeSecond);
			if ((isNativeSide(kWar.aeSides[0]) && aeFirst.empty()) || (isNativeSide(kWar.aeSides[1]) && aeSecond.empty()))
			{
				continue;
			}
			tell(kWar, kEvent, aeFirst, aeSecond);
			if (kEvent.eKind != EVENT_NEWS)
			{
				for (unsigned int iFirst = 0; iFirst < aeFirst.size(); ++iFirst)
				{
					for (unsigned int iSecond = 0; iSecond < aeSecond.size(); ++iSecond)
					{
						changeWar(aeFirst[iFirst], aeSecond[iSecond], kEvent.eKind == EVENT_WAR);
					}
				}
			}
		}
	}
}
