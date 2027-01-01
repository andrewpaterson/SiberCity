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
#include <stdio.h>
#include "HeadMender.h"
#include "PaintingSheets.h"
#include "PersonFace.h"
#include "PersonGuides.h"
#include "SiberCityLib/CityNumbers.h"


#define SHEET_WIDE		(64 * PERSON_FRAMES)		//Half of it: the widest part's.
#define MOST_SKIN		112							//Percent.
#define MOST_HAIR		200

//The enforcers' lights were painted red, and they're the blue of the police's lamps.  They're only changed here, at the end, as what's a light and what's
//steel is told apart by colour before that.
#define RED_LEAST		40
#define RED_OVER_GREEN	1.3
#define RED_OVER_BLUE	1.25
#define BLUE_STRENGTH	.76			//Of the red's.
#define BLUE_GREEN		.483		//How far its green is from the strongest of its colours to the weakest.


const SPartCell			gasPartCells[CP_Max] = {{"Legs", 32, 33, 64, 50}, {"Top", 32, 32, 64, 61}, {"Pack", 28, 31, 54, 46}, {"Head", 13, 10, 26, 22}};
static const uint8		gauiWhose[PW_Max] = {0, 128, 255};			//As the game reads them.

//The leather of a gang's jacket, its armbands and the mark on its back are the colour of whoever's gang wears it.  They were painted black or brown, and
//pink or green.
#define GANG_WHOSE			48			//As the game reads it.
#define GANG_MARK_LEAST		115			//The brightest of its three colours.
#define GANG_MARK_STRONG	.6			//How much less the least of them is.
#define GANG_MARK_PERCENT	170
#define GANG_EDGE_OVER		14			//The edge of a mark is less strong: its colour's only this much over the others.
#define GANG_BELT			0			//Rows below their hips' joint: what's all lower is a bit of their trousers, and no sleeve.
#define LEATHER_LEAST		16			//What's darker is a seam or a line round it,
#define LEATHER_MOST		81			//and what's brighter is a stud.
#define LEATHER_WARM		.45			//Stronger than this it's skin in the shade.
#define LEATHER_DARK		12			//Percent of the gang's colour: it's dull, and only its marks shine.
#define LEATHER_LIGHT		58


static const EFigurePose	gaeHeads[SHEET_HEAD_FRAMES] = {FP_Standing, FP_Lying, FP_StandingBowed, FP_FallingHit};


#define BOWED_EYES	1		//The lowest row of the eyes, from the head's joint,
#define BOWED_LIPS	2
#define BOWED_ROWS	2		//and how many of those under them aren't seen.
#define HUNG_CHIN	4		//The row that's some people's chin, or the back of their head, and others' neck.
#define HUNG_NECK	4		//Pixels across.
#define HUNG_NAPE	5		//The same from behind, with what's in its shadow.
#define HUNG_HOOD	7		//A hood's or a helmet's wider than this until it's down to their neck.
#define HUNG_HAIR	7		//Hair that comes down to this row is long.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 GetFaceBright(const CPaintings* pcPaintings, EPaintedPerson ePerson)
{
	return (FindEyes(ePerson) == NULL) ? 0 : SumOf(GetFaceLight(ePerson, GetHead(pcPaintings, ePerson, false)));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 GetPercent(EPaintedPerson ePerson, ECutPart ePart, const SGamePaint& sPaint, int32 iFace)
{
	const SPaintedPerson*	psPerson;

	psPerson = &gasPaintedPeople[ePerson];
	if (sPaint.uiWhose == PW_Hair)
	{
		return Lesser(MOST_HAIR, 100 * SumOf(sPaint.sPaint) / SumOf(gasHair[psPerson->eHair]));
	}
	return Lesser(MOST_SKIN, 100 * SumOf(sPaint.sPaint) / (((ePart == CP_Head) && (iFace != 0)) ? iFace : SumOf(gasSkins[psPerson->eSkin])));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static const char* GetPaintingName(const SPaintingSheet* psPainting)
{
	return (psPainting->ePerson == PN_None) ? psPainting->psPack->szName : gasPaintedPeople[psPainting->ePerson].szName;
}


//////////////////////////////////////////////////////////////////////////
//
// As bright as it was.
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetPoliceBlue(const SPaint& sPaint)
{
	float64	fLeast;

	if ((sPaint.r <= RED_LEAST) || (sPaint.r <= sPaint.g * RED_OVER_GREEN) || (sPaint.r <= sPaint.b * RED_OVER_BLUE))
	{
		return sPaint;
	}
	fLeast = sPaint.r - (sPaint.r - Lesser(sPaint.g, sPaint.b)) * BLUE_STRENGTH;
	return Truncate(fLeast + .5, sPaint.r - (sPaint.r - fLeast) * BLUE_GREEN + .5, sPaint.r);
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody in police armour, private guards too, as they wear the same.  A guard's face may be seen, and isn't one of their lights.
//
//////////////////////////////////////////////////////////////////////////
static bool HasPoliceLights(EPaintedPerson ePerson, const SGamePaint& sPaint)
{
	return (ePerson == PN_Enforcer) || (((ePerson == PN_Guard) || (ePerson == PN_Guardwoman)) && (sPaint.uiWhose == PW_Own));
}


//////////////////////////////////////////////////////////////////////////
//
// An armband, or some of the mark on their back.
//
//////////////////////////////////////////////////////////////////////////
bool IsGangMark(const SPaint& sPaint)
{
	int32	iMost;
	int32	iLeast;

	iMost = Greater(sPaint.r, Greater(sPaint.g, sPaint.b));
	iLeast = Lesser(sPaint.r, Lesser(sPaint.g, sPaint.b));
	return (iMost >= GANG_MARK_LEAST) && (iMost - iLeast > iMost * GANG_MARK_STRONG) && ((iMost == sPaint.g) || (sPaint.b > sPaint.g));
}


//////////////////////////////////////////////////////////////////////////
//
// How bright a pixel of a gang's jacket is of the gang's colour, or 0 if it stays as it was painted.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetGangPercent(const SPaint& sPaint)
{
	int32	iMost;
	int32	iLeast;

	iMost = Greater(sPaint.r, Greater(sPaint.g, sPaint.b));
	iLeast = Lesser(sPaint.r, Lesser(sPaint.g, sPaint.b));
	if (IsGangMark(sPaint))
	{
		return GANG_MARK_PERCENT;
	}
	if ((sPaint.g > Greater(sPaint.r, sPaint.b) + GANG_EDGE_OVER) || (Lesser(sPaint.r, sPaint.b) > sPaint.g + GANG_EDGE_OVER))
	{
		return GANG_MARK_PERCENT * iMost / 255;
	}
	if ((iMost < LEATHER_LEAST) || (iMost > LEATHER_MOST) || ((iMost == sPaint.r) && (iMost - iLeast > iMost * LEATHER_WARM)))
	{
		return 0;
	}
	return LEATHER_DARK + (iMost - LEATHER_LEAST) * (LEATHER_LIGHT - LEATHER_DARK) / (LEATHER_MOST - LEATHER_LEAST);
}


//////////////////////////////////////////////////////////////////////////
//
// What of a top is some gang's jacket: each piece of it that isn't all below their belt.
//
//////////////////////////////////////////////////////////////////////////
static CPointSet FindJacket(const CGamePixels& cPixels)
{
	CPointSet	cAll;
	CPointSet	cJacket;
	int32		iTop;

	for (const SPixelOf<SGamePaint>& s : cPixels)
	{
		if ((s.t.uiWhose == PW_Own) && (GetGangPercent(s.t.sPaint) > 0))
		{
			cAll.Add(s.At());
		}
	}
	for (const CPointSet& cPiece : SortedPieces(cAll))
	{
		iTop = GANG_BELT + 1;
		for (const SPoint& s : cPiece)
		{
			iTop = Lesser(iTop, s.y);
		}
		if (iTop <= GANG_BELT)
		{
			for (const SPoint& s : cPiece)
			{
				cJacket.Add(s);
			}
		}
	}
	return cJacket;
}


//////////////////////////////////////////////////////////////////////////
//
// One picture of a part, with its corner at sCorner.
//
//////////////////////////////////////////////////////////////////////////
static void DrawFrame(CSheet* pcSheet, const SPaintingSheet* psPainting, ECutPart ePart, const CGamePixels& cPixels, const SPoint& sCorner, int32 iFace)
{
	const SPartCell*	psCell;
	CPointSet			cJacket;
	int32				iGang;
	int32				x;
	int32				y;

	psCell = &gasPartCells[ePart];
	if ((ePart == CP_Top) && (psPainting->ePerson != PN_None) && gasPaintedPeople[psPainting->ePerson].Is(PG_Gang))
	{
		cJacket = FindJacket(cPixels);
	}
	for (const SPixelOf<SGamePaint>& s : cPixels)
	{
		x = s.x + psCell->iLeft;
		y = s.y + psCell->iUp;
		if ((x < 0) || (y < 0) || (x >= psCell->iWide) || (y >= psCell->iHigh))
		{
			printf("%s's %s goes past the edge at %d, %d\n", GetPaintingName(psPainting), psCell->szName, (int)s.x, (int)s.y);
			continue;
		}
		pcSheet->SetPaint(sCorner.x + x, sCorner.y + y, HasPoliceLights(psPainting->ePerson, s.t) ? GetPoliceBlue(s.t.sPaint) : s.t.sPaint);
		iGang = cJacket.Has(s.At()) ? GetGangPercent(s.t.sPaint) : 0;
		if (iGang > 0)
		{
			pcSheet->SetPaint(SHEET_WIDE + sCorner.x + x, sCorner.y + y, Rgb(s.t.iNear, GANG_WHOSE, iGang));
			continue;
		}
		pcSheet->SetPaint(SHEET_WIDE + sCorner.x + x, sCorner.y + y, Rgb(s.t.iNear, gauiWhose[s.t.uiWhose], (s.t.uiWhose == PW_Own) ? 0 : GetPercent(psPainting->ePerson, ePart, s.t, iFace)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Their eyes are nearer to their chin, and all of it but the neck's a little further the way they face.  Red lips are seen all the
// same, right under them.
//
//////////////////////////////////////////////////////////////////////////
static CGamePixels BowHead(const CGamePixels& cHead, bool bBack)
{
	CGamePixels	cBowed;
	CGamePixels	cLips;

	for (const SPixelOf<SGamePaint>& s : cHead)
	{
		if (!bBack && (s.y == BOWED_LIPS) && (s.t.uiWhose == PW_Own) && IsLips(s))
		{
			cLips.Set(s.x + 1, s.y + 1, s.t);
		}
	}
	for (const SPixelOf<SGamePaint>& s : cHead)
	{
		if (s.y > BOWED_EYES + BOWED_ROWS)
		{
			cBowed.Set(s.At(), s.t);
		}
	}
	for (const SPixelOf<SGamePaint>& s : cHead)
	{
		if (s.y <= BOWED_EYES)
		{
			cBowed.Set(s.x + (bBack ? -1 : 1), s.y + BOWED_ROWS, s.t);
		}
	}
	cBowed.SetAll(cLips);
	return cBowed;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a row of a bowed head is of its neck, or of a collar round it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsNeckRow(const int32* aiCounts, const int32* aiAbove, int32 y, bool bBack)
{
	int32	iAcross;

	iAcross = aiCounts[PW_Own] + aiCounts[PW_Skin] + aiCounts[PW_Hair];
	if (y < HUNG_CHIN)
	{
		return false;
	}
	if (y > HUNG_CHIN)
	{
		return (y > HUNG_CHIN + 1) || (aiCounts[PW_Own] <= HUNG_NECK + 1) || (iAcross <= (bBack ? HUNG_HOOD : HUNG_NECK + 1));
	}
	if (!bBack)
	{
		return (aiCounts[PW_Skin] == HUNG_NECK) && (aiCounts[PW_Own] == 0);
	}
	if ((iAcross <= HUNG_NAPE) || (aiCounts[PW_Hair] == iAcross) || ((aiCounts[PW_Own] >= HUNG_NAPE) && (aiAbove[PW_Own] >= HUNG_NAPE)))
	{
		return iAcross <= HUNG_NAPE;
	}
	return (aiCounts[PW_Skin] < HUNG_NAPE) || (aiAbove[PW_Skin] <= aiAbove[PW_Own] + aiAbove[PW_Hair]);
}


//////////////////////////////////////////////////////////////////////////
//
// A bowed head without its neck, for whoever's going down: it hangs in front of that, or behind it.  Long hair still falls over it.
//
//////////////////////////////////////////////////////////////////////////
static CGamePixels HangHead(const CGamePixels& cBowed, bool bBack)
{
	CGamePixels	cHung;
	int32		aaiCounts[64][PW_Max];
	int32		iRow;
	int32		iMostHair;

	memset(aaiCounts, 0, sizeof(aaiCounts));
	for (const SPixelOf<SGamePaint>& s : cBowed)
	{
		aaiCounts[s.y + 32][s.t.uiWhose]++;
	}
	if (bBack && (aaiCounts[HUNG_HAIR + 32][PW_Hair] >= HUNG_NECK))
	{
		return cBowed;
	}
	for (const SPixelOf<SGamePaint>& s : cBowed)
	{
		if (bBack && (s.y >= HUNG_CHIN) && !cBowed.Has(s.x, HUNG_CHIN - 1))
		{
			continue;		//The end of a collar.
		}
		iRow = s.y + 32;
		iMostHair = bBack ? 0 : aaiCounts[iRow][PW_Hair];
		if (!IsNeckRow(aaiCounts[iRow], aaiCounts[iRow - 1], s.y, bBack) || ((s.t.uiWhose == PW_Hair) && (iMostHair > 1)))
		{
			cHung.Set(s.At(), s.t);
		}
	}
	return cHung;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsTurned(const SPaintingSheet* psPainting) { return psPainting->iFaces == TURNED_FACES; }


//////////////////////////////////////////////////////////////////////////
//
// As the game reads them: 128 more than each.
//
//////////////////////////////////////////////////////////////////////////
static void DrawJoints(CSheet* pcSheet, const SGamePerson* psPerson, int32 y)
{
	const SGameJoints*	psJoints;
	int32				i;

	for (i = 0; i < PERSON_FRAMES; i++)
	{
		psJoints = &psPerson->as[i].sJoints;
		pcSheet->SetPaint(i, y, Rgb(128 + psJoints->sHips.x, 128 + psJoints->sHips.y, 128 + psJoints->iHips));
		pcSheet->SetPaint(i, y + 1, Rgb(128 + psJoints->sHead.x, 128 + psJoints->sHead.y, 128 + psJoints->iHead));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void DrawPaintingSheet(CSheet* pcSheet, const SPaintingSheet* psPainting, int32 iFace)
{
	const SGameFrame*	psFrame;
	CGamePixels			cBowed;
	SPoint				sCorner;
	bool				bBack;
	int32				iHigh;
	int32				yJoints;
	int32				iPart;
	int32				iSide;
	int32				i;

	iHigh = 0;
	for (const SPartCell& s : gasPartCells)
	{
		iHigh += s.iHigh * psPainting->iFaces;
	}
	yJoints = iHigh;
	iHigh += IsTurned(psPainting) ? psPainting->iFaces * 2 : 0;
	pcSheet->Init(SHEET_WIDE * 2, iHigh);
	pcSheet->Fill(COLOUR_CLEAR);
	sCorner.y = 0;
	for (iPart = 0; iPart < CP_Max; iPart++)
	{
		for (iSide = 0; iSide < psPainting->iFaces; iSide++)
		{
			for (i = 0; i < ((iPart == CP_Head) ? SHEET_HEAD_FRAMES : PERSON_FRAMES); i++)
			{
				psFrame = (iPart == CP_Head) ? psPainting->apsSides[iSide]->Get(gaeHeads[i]) : &psPainting->apsSides[iSide]->as[i];
				sCorner.x = i * gasPartCells[iPart].iWide;
				if ((iPart == CP_Head) && ((gaeHeads[i] == FP_StandingBowed) || (gaeHeads[i] == FP_FallingHit)))
				{
					bBack = iSide >= psPainting->iFaces / 2;
					cBowed = BowHead(psPainting->apsSides[iSide]->Get(FP_Standing)->ac[CP_Head], bBack);
					DrawFrame(pcSheet, psPainting, CP_Head, (gaeHeads[i] == FP_FallingHit) ? HangHead(cBowed, bBack) : cBowed, sCorner, iFace);
					continue;
				}
				DrawFrame(pcSheet, psPainting, (ECutPart)iPart, psFrame->ac[iPart], sCorner, iFace);
			}
			sCorner.y += gasPartCells[iPart].iHigh;
		}
	}
	for (iSide = 0; IsTurned(psPainting) && (iSide < psPainting->iFaces); iSide++)
	{
		DrawJoints(pcSheet, psPainting->apsSides[iSide], yJoints + iSide * 2);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SavePaintingSheet(CSheet* pcSheet, const SPaintingSheet* psPainting)
{
	char	szName[MOST_PATH];

	snprintf(szName, sizeof(szName), PERSON_SHEETS_FOLDER "%s%s%s.png", (psPainting->ePerson == PN_None) ? "pack " : "", GetPaintingName(psPainting), IsTurned(psPainting) ? " turned" : "");
	return pcSheet->SaveChanged(szName);
}


//////////////////////////////////////////////////////////////////////////
//
// One picture of a part.
//
//////////////////////////////////////////////////////////////////////////
static void LoadFrame(CGamePixels* pcDest, CSheet* pcSheet, ECutPart ePart, const SPoint& sCorner)
{
	const SPartCell*	psCell;
	SPaint				sKept;
	int32				x;
	int32				y;

	psCell = &gasPartCells[ePart];
	for (y = 0; y < psCell->iHigh; y++)
	{
		for (x = 0; x < psCell->iWide; x++)
		{
			if (!pcSheet->IsClear(sCorner.x + x, sCorner.y + y))
			{
				sKept = pcSheet->GetPaint(SHEET_WIDE + sCorner.x + x, sCorner.y + y);
				pcDest->Set(x - psCell->iLeft, y - psCell->iUp, {pcSheet->GetPaint(sCorner.x + x, sCorner.y + y), (uint8)((sKept.g == gauiWhose[PW_Skin]) ? PW_Skin : (sKept.g == gauiWhose[PW_Hair]) ? PW_Hair : PW_Own), sKept.r});
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool LoadPaintingSheet(SGamePerson* asSides, const char* szFileName)
{
	CSheet	cSheet;
	SPoint	sCorner;
	int32	iPart;
	int32	iSide;
	int32	i;

	if (!cSheet.LoadWhole(szFileName))
	{
		return false;
	}
	sCorner.y = 0;
	for (iPart = 0; iPart < CP_Max; iPart++)
	{
		for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
		{
			for (i = 0; i < ((iPart == CP_Head) ? SHEET_HEAD_FRAMES : PERSON_FRAMES); i++)
			{
				sCorner.x = i * gasPartCells[iPart].iWide;
				LoadFrame((iPart == CP_Head) ? &asSides[iSide].Get(gaeHeads[i])->ac[iPart] : &asSides[iSide].as[i].ac[iPart], &cSheet, (ECutPart)iPart, sCorner);
			}
			sCorner.y += gasPartCells[iPart].iHigh;
		}
	}
	cSheet.Kill();
	return true;
}

