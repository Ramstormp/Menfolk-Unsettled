#pragma once

#include <vector>

class CvUnit;
class CvPromotionInfo;

// Menfolk: what a unit or a promotion is worth on the different kinds of ground, a line for all the woods together, one for the wetlands and so on
class CvGroundHelp
{
public:
	static void append(CvWStringBuffer& szBuffer, const CvUnit& kUnit);
	static void append(CvWStringBuffer& szBuffer, const CvPromotionInfo& kPromotion, const wchar* pcNewline);
	static void appendDoubleMoves(CvWStringBuffer& szBuffer, const CvUnit& kUnit);
	static void appendDoubleMoves(CvWStringBuffer& szBuffer, const CvPromotionInfo& kPromotion, const wchar* pcNewline);

	// the foes against whom he is worth the same share a line, the beasts of the land under one name
	static void appendFoes(CvWStringBuffer& szBuffer, const CvUnit& kUnit);
	static void appendFoes(CvWStringBuffer& szBuffer, const CvPromotionInfo& kPromotion, const wchar* pcNewline);

private:
	struct Foes
	{
		std::vector<UnitClassTypes> aeClasses;
		int iAttack;
		int iDefense;
	};
	static void addFoe(std::vector<Foes>& akFoes, UnitClassTypes eClass, int iAttack, int iDefense);
	static void writeFoes(CvWStringBuffer& szBuffer, const std::vector<Foes>& akFoes, const wchar* pcNewline);

	struct Ground
	{
		CvWString szName;
		int iAttack;
		int iDefense;
	};
	enum { NUM_KINDS = 6 };

	void add(const CvInfoBase& kInfo, int iAttack, int iDefense);
	void write(CvWStringBuffer& szBuffer, const wchar* pcNewline) const;
	void writeDoubleMoves(CvWStringBuffer& szBuffer, const wchar* pcNewline) const;

	static CvWString getKindName(int iKind, const std::vector<Ground>& akGround);

	std::vector<Ground> m_aakKinds[NUM_KINDS];
	std::vector<Ground> m_akOthers;
};
