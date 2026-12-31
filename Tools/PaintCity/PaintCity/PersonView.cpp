/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/FileUtil.h"
#include "PersonView.h"
#include "PaintingSheets.h"
#include "PaintedFigure.h"
#include "SiberCityLib/CityNumbers.h"


static const SPaint	gsViewGround = {16, 24, 28};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EPaintedPerson SMixedPerson::GetLegs(void) const
{
	return gasPaintedPeople[eTop].IsOnePiece() ? eTop : eLegs;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SMixedPerson Alone(EPaintedPerson ePerson)
{
	return {ePerson, ePerson, ePerson};
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool FindPeople(CListOf<EPaintedPerson>* pcDest, int iNames, char** aszNames)
{
	EPaintedPerson	ePerson;
	int32			i;

	for (i = 0; i < iNames; i++)
	{
		ePerson = FindPerson(aszNames[i]);
		if (ePerson == PN_None)
		{
			printf("There's nobody called %s\n", aszNames[i]);
			return false;
		}
		pcDest->Add(ePerson);
	}
	for (i = PN_None + 1; (iNames == 0) && (i < PN_Whole); i++)
	{
		pcDest->Add((EPaintedPerson)i);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsOnFoot(EFigurePose ePose)
{
	return (GetLegsPose(ePose) == FP_Walking) || (GetLegsPose(ePose) == FP_Running);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 GetShownStep(EFigurePose ePose)
{
	return IsOnFoot(ePose) ? 1 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPaintedEveryone* MakeEveryone(bool bMended)
{
	CPaintedEveryone*	pcEveryone;

	pcEveryone = new CPaintedEveryone;
	if (!pcEveryone->Init())
	{
		ForgetEveryone(pcEveryone);
		return NULL;
	}
	pcEveryone->Make(bMended);
	return pcEveryone;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ForgetEveryone(CPaintedEveryone* pcEveryone)
{
	pcEveryone->Kill();
	delete pcEveryone;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPeopleViewer::Init(const CPaintings* pcPaintings, const SGamePerson (*aasGame)[PAINTED_SIDES])
{
	int32	i;

	maasGame = aasGame;
	maiFaces[PN_None] = 0;
	for (i = PN_None + 1; i < PN_Max; i++)
	{
		maiFaces[i] = GetFaceBright(pcPaintings, (EPaintedPerson)i);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPeopleViewer::AddPart(CGamePixels* pcDest, EPaintedPerson ePerson, ECutPart ePart, const SGameFrame* psFrame, const SPoint& sAt, int32 iNear, const SPaint* psSkin, const SPaint* psHair) const
{
	const SPaint*		psOther;
	const SGamePaint*	psThere;
	SGamePaint			sPaint;
	SPoint				sPlace;
	int32				iPercent;

	for (const SPixelOf<SGamePaint>& s : psFrame->ac[ePart])
	{
		sPaint = s.t;
		sPaint.iNear += iNear;
		psOther = (s.t.uiWhose == PW_Own) ? NULL : (s.t.uiWhose == PW_Skin) ? psSkin : psHair;
		if (psOther != NULL)
		{
			iPercent = GetPercent(ePerson, ePart, s.t, maiFaces[ePerson]);
			sPaint.sPaint = Rgb(Lesser(255, psOther->r * iPercent / 100), Lesser(255, psOther->g * iPercent / 100), Lesser(255, psOther->b * iPercent / 100));
		}
		sPlace = s.At() + sAt;
		psThere = pcDest->Get(sPlace);
		if ((psThere == NULL) || (sPaint.iNear >= psThere->iNear))
		{
			pcDest->Set(sPlace, sPaint);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With a line round them.
//
//////////////////////////////////////////////////////////////////////////
static CPixels Outline(const CGamePixels& cParts)
{
	CPixels	cDrawn;

	for (const SPixelOf<SGamePaint>& s : cParts)
	{
		cDrawn.Set(s.At(), s.t.sPaint);
	}
	for (const SPixelOf<SGamePaint>& s : cParts)
	{
		for (const SPoint& sBeside : gasLeftFirst)
		{
			if (!cDrawn.Has(s.At() + sBeside))
			{
				cDrawn.Set(s.At() + sBeside, PAINTED_OUTLINE);
			}
		}
	}
	return cDrawn;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPixels CPeopleViewer::Draw(const SMixedPerson& sPerson, EFigurePose ePose, int32 iStep, bool bBack, const SPaint* psSkin, const SPaint* psHair) const
{
	CGamePixels			cParts;
	const SGameFrame*	psLegs;
	const SGameFrame*	psTop;
	const SGameFrame*	psHead;
	const SGameJoints*	psHips;
	SPoint				sFeet;
	SPoint				sHips;
	bool				bGait;

	bGait = (ePose == FP_Walking) || (ePose == FP_Running);
	psLegs = maasGame[sPerson.GetLegs()][bBack ? 1 : 0].Get(GetLegsPose(ePose), IsOnFoot(ePose) ? iStep : 0);
	psTop = maasGame[sPerson.eTop][bBack ? 1 : 0].Get(ePose, bGait ? iStep : 0);
	psHead = maasGame[sPerson.eHead][bBack ? 1 : 0].Get((ePose == FP_Lying) ? FP_Lying : FP_Standing);
	psHips = &psLegs->sJoints;
	sFeet = {FIGURE_FEET_X, FIGURE_FEET_Y};
	sHips = sFeet + psHips->sHips;
	if (psSkin == NULL)
	{
		psSkin = &gasSkins[gasPaintedPeople[sPerson.eHead].eSkin];
	}
	AddPart(&cParts, sPerson.GetLegs(), CP_Legs, psLegs, sFeet, 0, psSkin, psHair);
	AddPart(&cParts, sPerson.eTop, CP_Pack, psTop, sHips, psHips->iHips, psSkin, psHair);
	AddPart(&cParts, sPerson.eTop, CP_Top, psTop, sHips, psHips->iHips, psSkin, psHair);
	AddPart(&cParts, sPerson.eHead, CP_Head, psHead, sHips + psTop->sJoints.sHead, psHips->iHips + psTop->sJoints.iHead, psSkin, psHair);
	return Outline(cParts);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPixels CPeopleViewer::Draw(EPaintedPerson ePerson, EFigurePose ePose, int32 iStep, bool bBack) const
{
	return Draw(Alone(ePerson), ePose, iStep, bBack);
}


//////////////////////////////////////////////////////////////////////////
//
// One picture, with its corner at xCell, yCell of a sheet that's not enlarged.
//
//////////////////////////////////////////////////////////////////////////
static void DrawCell(CSheet* pcSheet, const CPixels& cPixels, int32 xCell, int32 yCell, const SViewCell& sCell)
{
	int32	x;
	int32	y;

	for (const SPixelOf<SPaint>& s : cPixels)
	{
		x = s.x - sCell.xFrom;
		y = s.y - sCell.yFrom;
		if ((x >= 0) && (y >= 0) && (x < sCell.iWide) && (y < sCell.iHigh))
		{
			pcSheet->FillSquare((xCell + x) * sCell.iScale, (yCell + y) * sCell.iScale, sCell.iScale, sCell.iScale, s.t);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool MakeFolder(const char* szFolder)
{
	CFileUtil	cFileUtil;

	if (!cFileUtil.MakeDirs(false, szFolder, NULL))
	{
		printf("%s: the folder can't be made\n", szFolder);
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The folder that a file's in.
//
//////////////////////////////////////////////////////////////////////////
static bool MakeItsFolder(const char* szFile)
{
	char	szFolder[MOST_PATH];

	snprintf(szFolder, sizeof(szFolder), "%s", szFile);
	*strrchr(szFolder, '/') = 0;
	return MakeFolder(szFolder);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SaveView(const CViewRows& cRows, const char* szName, const SViewCell& sCell)
{
	CSheet	cSheet;
	char	szFile[MOST_PATH];
	size	uiAcross;
	size	uiRow;
	size	ui;
	bool	bResult;

	uiAcross = 0;
	for (const CViewRow& cRow : cRows)
	{
		uiAcross = (cRow.Num() > uiAcross) ? cRow.Num() : uiAcross;
	}
	if (uiAcross == 0)
	{
		return true;
	}
	cSheet.Init((int32)uiAcross * sCell.iWide * sCell.iScale, (int32)cRows.Num() * sCell.iHigh * sCell.iScale);
	cSheet.FillSquare(0, 0, cSheet.GetWidth(), cSheet.GetHeight(), gsViewGround);
	for (uiRow = 0; uiRow < cRows.Num(); uiRow++)
	{
		for (ui = 0; ui < cRows[uiRow].Num(); ui++)
		{
			DrawCell(&cSheet, cRows[uiRow][ui], (int32)ui * sCell.iWide, (int32)uiRow * sCell.iHigh, sCell);
		}
	}
	snprintf(szFile, sizeof(szFile), LOOK_FOLDER "%s", szName);
	bResult = MakeItsFolder(szFile) && cSheet.SaveChanged(szFile);
	cSheet.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SaveInLines(const CViewRow& cRow, int32 iAcross, const char* szName, const SViewCell& sCell)
{
	CViewRows	cRows;
	size		ui;

	for (ui = 0; ui < cRow.Num(); ui += iAcross)
	{
		cRows.Add(cRow.Slice(ui, ui + iAcross));
	}
	return SaveView(cRows, szName, sCell);
}

