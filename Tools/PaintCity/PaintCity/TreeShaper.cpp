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
#include <math.h>
#include "SiberCityLib/CityNumbers.h"
#include "PlantPictures.h"
#include "Sheet.h"
#include "TreeShaper.h"


#define LINE_COLOUR			0x0d1111	//As the edge is, but not dark enough to be taken for the black that PlantPictures.cpp clears from under the roots.
#define MARK_OFF			2		//How much lighter or darker than its tone a leaf has to be, of 255, to have been marked.

#define CLUMP_BLUR			1.2		//How far the light's mixed before the lightest places are taken for the middles of clumps.
#define CLUMP_BLUR_MORE		.28		//The same, of a clump's size.
#define CLUMP_LIGHT			60		//How much that light counts for, to a random number up to 2.
#define CLUMP_APART			.95		//Of a clump's size, from its middle to the next one's.
#define CLUMP_REACH			.68		//And from its middle to its edge.
#define CLUMP_FLAT			.85		//How high one is to its width.
#define CLUMP_SHARE			.62		//How much of a leaf's light is from where it is in its clump.
#define LEAST_CLUMP_HIGH	6		//Pixels: a scrap of leaves isn't both light and dark.
#define SETTLE_CLUMPS		2

#define DRAWN_ROUND			2.5		//How far round a leaf in the drawing it's compared with, in pixels.
#define LEAF_LIGHT			.5
#define TOP_SHARE			.12		//How much lighter the top of the tree is than its bottom.
#define LINE_BLUR			1.1
#define LINE_TONE			14		//How different two tones are, for LINE_LEAST.
#define LINE_LEAST			7		//How much lighter it has to be under a line than over it.
#define LEAST_LINE			3		//Pixels.
#define LEAST_EVERY_LINE	5		//Where there's a line under every clump.
#define LEAST_BRANCH		10		//Pixels of a thick branch that shows.
#define LEAST_LEAFY			12		//Pixels of leaves together, and how many round one, for a branch's line to go on them.
#define LEAST_LEAVES		3


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeShaper::Shape(CPixels* pcLeaves, CPixels* pcLines, const CTreeSeen& cSeen, const CPixels& cMarks, const CLights& cDrawn, const STreePaint* psPaint, int32 iHealth, int32 iTurn)
{
	mpsPaint = psPaint;
	miHealth = iHealth;
	mpcSeen = &cSeen;
	mpcMarks = &cMarks;
	mpcDrawn = &cDrawn;
	miWidth = cSeen.GetWidth();
	miHeight = cSeen.GetHeight();
	mcRandom.Init((uint32)(3 + iTurn));
	ReadLeaves();
	if (!mcLeaves.IsEmpty())
	{
		ShapeClumps();
		PaintLeaves(pcLeaves);
		LineClumps(pcLines);
		LineBranches(pcLines);
	}
	mcRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeShaper::ReadLeaves(void)
{
	const STreeSeen*	psSeen;
	const SPaint*		psMark;
	float64				fLight;
	float64				fDarkest;
	int32				x;
	int32				y;

	mcLeaf.Init(miWidth, miHeight, false, false);
	mcLit.Init(miWidth, miHeight, 0, 0);
	mcOff = mcLit;
	mcDown = mcLit;
	mcClumps.Init(miWidth, miHeight, -1, -1);
	mcTones.Init(miWidth, miHeight, 0, 0);
	mcLeaves.Empty();
	miNumClumps = 0;
	for (y = 0; y < miHeight; y++)
	{
		for (x = 0; x < miWidth; x++)
		{
			psSeen = &mpcSeen->Get(x, y);
			if (psSeen->iTone < 0)
			{
				continue;
			}
			psMark = mpcMarks->Get(x, y);
			fLight = (psMark != NULL) ? GetLuminance(GetDusk(*psMark)) : GetToneLight(x, y, psSeen->iTone);
			fDarkest = GetToneLight(x, y, 0);
			mcLeaf.Set(x, y, true);
			mcLeaves.Add({x, y});
			mcLit.Set(x, y, (fLight - fDarkest) / (GetToneLight(x, y, TREE_TONES - 1) - fDarkest));
			mcOff.Set(x, y, fLight - GetToneLight(x, y, psSeen->iTone));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Of the leaf or flower at a place.  After the lightest is the tips'.
//
//////////////////////////////////////////////////////////////////////////
SPaint CTreeShaper::GetTone(int32 x, int32 y, int32 iTone)
{
	const STreeLeaves*	psLeaves;

	psLeaves = GetTreeLeaves(mpsPaint, miHealth, mpcSeen->Get(x, y).bFlower);
	return GetTreeColour((iTone < TREE_TONES) ? psLeaves->auiTones[iTone] : psLeaves->uiTip);
}


//////////////////////////////////////////////////////////////////////////
//
// As it is in the city.
//
//////////////////////////////////////////////////////////////////////////
float64 CTreeShaper::GetToneLight(int32 x, int32 y, int32 iTone)
{
	return GetLuminance(GetDusk(GetTone(x, y, iTone)));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeShaper::ShapeClumps(void)
{
	int32	i;

	GatherClumps(FindMiddles());
	for (i = 0; i < SETTLE_CLUMPS; i++)
	{
		SettleClumps();
	}
	MeasureClumps();
	LightClumps();
	for (i = 0; i < SETTLE_CLUMPS; i++)
	{
		SettleTones();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The lightest places that are far enough from each other, the lowest first.
//
//////////////////////////////////////////////////////////////////////////
CPoints CTreeShaper::FindMiddles(void)
{
	CPoints	cMiddles;
	CLights	cLights;
	CMarks	cLeft;
	SPoint	sMost;
	float64	fDown;
	float64	fApart;

	cLeft = mcLeaf;
	cLights = Blur(Blur(mcLit, mcLeaf, CLUMP_BLUR), mcLeaf, mpsPaint->fClump * CLUMP_BLUR_MORE);
	for (const SPoint& s : mcLeaves)
	{
		cLights.Set(s.x, s.y, cLights.Get(s.x, s.y) * CLUMP_LIGHT + mcRandom.Random() * 2);
	}
	fApart = PySquare(mpsPaint->fClump * CLUMP_APART);
	for (;;)
	{
		sMost = {-1, -1};
		for (const SPoint& s : mcLeaves)
		{
			if (cLeft.Get(s.x, s.y) && ((sMost.x < 0) || (cLights.Get(s.x, s.y) > cLights.Get(sMost.x, sMost.y))))
			{
				sMost = s;
			}
		}
		if (sMost.x < 0)
		{
			break;
		}
		cMiddles.Add(sMost);
		for (const SPoint& s : mcLeaves)
		{
			fDown = (s.y - sMost.y) / CLUMP_FLAT;
			if (fDown * fDown + (s.x - sMost.x) * (s.x - sMost.x) < fApart)
			{
				cLeft.Set(s.x, s.y, false);
			}
		}
	}
	cMiddles.Sort([](const SPoint& a, const SPoint& b) { return (a.y != b.y) ? (a.y > b.y) : (a.x < b.x); });
	return cMiddles;
}


//////////////////////////////////////////////////////////////////////////
//
// A leaf that none of them reaches is in the nearest one.
//
//////////////////////////////////////////////////////////////////////////
void CTreeShaper::GatherClumps(const CPoints& cMiddles)
{
	size	ui;
	int32	iFar;
	int32	iNearest;

	miNumClumps = (int32)cMiddles.Num();
	for (ui = 0; ui < cMiddles.Num(); ui++)
	{
		GatherClump((int32)ui, cMiddles[ui]);
	}
	for (const SPoint& s : mcLeaves)
	{
		if (mcClumps.Get(s.x, s.y) >= 0)
		{
			continue;
		}
		iNearest = 0x7fffffff;
		for (ui = 0; ui < cMiddles.Num(); ui++)
		{
			iFar = GetFarSquared(s, cMiddles[ui]);
			if (iFar < iNearest)
			{
				iNearest = iFar;
				mcClumps.Set(s.x, s.y, (int32)ui);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its edge goes in and out.
//
//////////////////////////////////////////////////////////////////////////
void CTreeShaper::GatherClump(int32 iClump, const SPoint& sMiddle)
{
	float64	fTurn;
	float64	fTurnMore;
	float64	fAngle;
	float64	fDown;
	float64	fReach;

	fTurn = mcRandom.Random() * 6;
	fTurnMore = mcRandom.Random() * 6;
	for (const SPoint& s : mcLeaves)
	{
		fAngle = atan2(s.y - sMiddle.y, s.x - sMiddle.x);
		fDown = (s.y - sMiddle.y) / CLUMP_FLAT;
		fReach = mpsPaint->fClump * CLUMP_REACH * (1 + .10 * sin(fAngle * 5 + fTurn) + .07 * sin(fAngle * 9 + fTurnMore));
		if (fDown * fDown + (s.x - sMiddle.x) * (s.x - sMiddle.x) < fReach * fReach)
		{
			mcClumps.Set(s.x, s.y, iClump);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A leaf with few of its own clump round it is in the one that most of them are in.
//
//////////////////////////////////////////////////////////////////////////
void CTreeShaper::SettleClumps(void)
{
	CTones	cOld;
	int32	iMost;
	int32	iMostNum;
	int32	iNum;
	int32	iOwn;
	int32	iClump;
	int32	i;
	int32	j;

	cOld = mcClumps;
	for (const SPoint& s : mcLeaves)
	{
		iMost = -1;
		iMostNum = 0;
		iOwn = 0;
		for (i = 0; i < AROUND; i++)
		{
			iClump = cOld.Get(s.x + gasAround[i].x, s.y + gasAround[i].y);
			iNum = 0;
			for (j = 0; j < AROUND; j++)
			{
				iNum += (cOld.Get(s.x + gasAround[j].x, s.y + gasAround[j].y) == iClump) ? 1 : 0;
			}
			iOwn += (iClump == cOld.Get(s.x, s.y)) ? 1 : 0;
			if ((iClump >= 0) && (iNum > iMostNum))
			{
				iMost = iClump;
				iMostNum = iNum;
			}
		}
		if ((iOwn <= 2) && (iMostNum > iOwn + 1))
		{
			mcClumps.Set(s.x, s.y, iMost);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// 0 is the top of a clump and 1 its bottom, but for a few leaves, and its sides are lower than its middle, the right one most.
//
//////////////////////////////////////////////////////////////////////////
void CTreeShaper::MeasureClumps(void)
{
	CListOf<CPoints>	cClumps;
	float64				fTop;
	float64				fHigh;
	float64				fMiddle;
	float64				fHalf;
	float64				fAcross;
	int32				iLeft;
	int32				iRight;
	int32				i;

	for (i = 0; i < miNumClumps; i++)
	{
		cClumps.Add(CPoints());
	}
	for (const SPoint& s : mcLeaves)
	{
		cClumps[mcClumps.Get(s.x, s.y)].Add(s);
	}
	for (const CPoints& cClump : cClumps)
	{
		if (cClump.IsEmpty())
		{
			continue;
		}
		fTop = cClump[(cClump.Num() - 1) * 3 / 100].y;		//They're a row at a time.
		fHigh = PyGreater(LEAST_CLUMP_HIGH, cClump[(cClump.Num() - 1) * 97 / 100].y + 1 - fTop);
		fMiddle = 0;
		iLeft = miWidth;
		iRight = 0;
		for (const SPoint& s : cClump)
		{
			fMiddle += s.x;
			iLeft = Lesser(iLeft, s.x);
			iRight = Greater(iRight, s.x);
		}
		fMiddle /= (float64)cClump.Num();
		fHalf = PyGreater(3, (iRight - iLeft) / 2.0);
		for (const SPoint& s : cClump)
		{
			fAcross = (s.x - fMiddle) / fHalf;
			mcDown.Set(s.x, s.y, (s.y - fTop) / fHigh + .25 * fAcross * fAcross + .12 * fAcross);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeShaper::LightClumps(void)
{
	static const float64	afShares[TREE_TONES - 1] = {.16, .44, .80};
	CLights					cLights;
	CLights					cDrawn;
	float64					fTop;
	float64					fHigh;
	float64					f;

	cDrawn = Blur(mcLit, mcLeaf, .7);
	cLights = cDrawn;
	fTop = mcLeaves[0].y;
	fHigh = PyGreater(1, mcLeaves[mcLeaves.Num() - 1].y - fTop);
	for (const SPoint& s : mcLeaves)
	{
		f = (1 - CLUMP_SHARE) * cDrawn.Get(s.x, s.y) + CLUMP_SHARE * (1.08 - mcDown.Get(s.x, s.y));
		cLights.Set(s.x, s.y, f + TOP_SHARE * (.5 - (s.y - fTop) / fHigh));
	}
	AddDrawnLeaves(&cLights);
	SetTones(cLights, afShares);
}


//////////////////////////////////////////////////////////////////////////
//
// By how much lighter or darker each is than those round it.
//
//////////////////////////////////////////////////////////////////////////
void CTreeShaper::AddDrawnLeaves(CLights* pcLights)
{
	CLights	cRound;
	float64	fMean;

	if (mpsPaint->fDrawnLeaves <= 0)
	{
		return;
	}
	cRound = Blur(*mpcDrawn, mcLeaf, DRAWN_ROUND);
	fMean = 0;
	for (const SPoint& s : mcLeaves)
	{
		fMean += fabs(mpcDrawn->Get(s.x, s.y) - cRound.Get(s.x, s.y));
	}
	fMean = PyGreater(1, fMean / (float64)mcLeaves.Num());
	for (const SPoint& s : mcLeaves)
	{
		pcLights->Set(s.x, s.y, pcLights->Get(s.x, s.y) + mpsPaint->fDrawnLeaves * LEAF_LIGHT * (mpcDrawn->Get(s.x, s.y) - cRound.Get(s.x, s.y)) / fMean);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the tree's leaves have each tone is always the same.
//
//////////////////////////////////////////////////////////////////////////
void CTreeShaper::SetTones(const CLights& cLights, const float64* afShares)
{
	CPoints	cSorted;
	size	ui;
	int32	iTone;

	cSorted = mcLeaves;
	cSorted.Sort([&cLights](const SPoint& a, const SPoint& b)
	{
		if (cLights.Get(a.x, a.y) != cLights.Get(b.x, b.y))
		{
			return cLights.Get(a.x, a.y) < cLights.Get(b.x, b.y);
		}
		return (a.y != b.y) ? (a.y < b.y) : (a.x < b.x);
	});
	for (ui = 0; ui < cSorted.Num(); ui++)
	{
		for (iTone = 0; (iTone < TREE_TONES - 1) && ((float64)ui / cSorted.Num() > afShares[iTone]); iTone++)
		{
		}
		mcTones.Set(cSorted[ui].x, cSorted[ui].y, iTone);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// No leaf's by itself in a tone.
//
//////////////////////////////////////////////////////////////////////////
void CTreeShaper::SettleTones(void)
{
	CTones	cOld;
	int32	aiNums[TREE_TONES];
	SPoint	sNear;
	int32	iMost;
	int32	i;

	cOld = mcTones;
	for (const SPoint& s : mcLeaves)
	{
		for (i = 0; i < TREE_TONES; i++)
		{
			aiNums[i] = 0;
		}
		for (i = 0; i < AROUND; i++)
		{
			sNear = s + gasAround[i];
			if (mcLeaf.Get(sNear.x, sNear.y))
			{
				aiNums[cOld.Get(sNear.x, sNear.y)]++;
			}
		}
		iMost = FindMost(aiNums, false);
		if ((iMost >= 0) && (aiNums[cOld.Get(s.x, s.y)] <= 1))
		{
			mcTones.Set(s.x, s.y, iMost);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each leaf that was marked is still a little lighter or darker than its tone, and the tops of the lightest are brighter.
//
//////////////////////////////////////////////////////////////////////////
void CTreeShaper::PaintLeaves(CPixels* pcLeaves)
{
	SPaint	sPaint;
	int32	iTone;
	bool	bTip;

	for (const SPoint& s : mcLeaves)
	{
		iTone = mcTones.Get(s.x, s.y);
		sPaint = GetTone(s.x, s.y, iTone);
		bTip = (iTone == TREE_TONES - 1) && (!mcLeaf.Get(s.x, s.y - 1) || (mcTones.Get(s.x, s.y - 1) < iTone));
		if (bTip)
		{
			sPaint = GetTone(s.x, s.y, TREE_TONES);
		}
		else if (mcOff.Get(s.x, s.y) > MARK_OFF)
		{
			sPaint = Blend(sPaint, GetTone(s.x, s.y, iTone + 1), .5);
		}
		else if ((mcOff.Get(s.x, s.y) < -MARK_OFF) && (iTone > 0))
		{
			sPaint = Blend(sPaint, GetTone(s.x, s.y, iTone - 1), .5);
		}
		pcLeaves->Set(s, sPaint);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Along the bottom of each clump that's over another, if it's lighter under it, or every one.  It's on the clump's own leaves, so that it moves with them.
//
//////////////////////////////////////////////////////////////////////////
void CTreeShaper::LineClumps(CPixels* pcLines)
{
	CLights	cLights;
	CMarks	cLines;
	CMarks	cThin;
	int32	iUnder;
	int32	iLeast;

	cLights = mcLit;
	for (const SPoint& s : mcLeaves)
	{
		cLights.Set(s.x, s.y, mcTones.Get(s.x, s.y) * LINE_TONE);
	}
	cLights = Blur(cLights, mcLeaf, LINE_BLUR);
	cLines.Init(miWidth, miHeight, false, false);
	for (const SPoint& s : mcLeaves)
	{
		if (!mcLeaf.Get(s.x, s.y + 1) || (mcClumps.Get(s.x, s.y + 1) == mcClumps.Get(s.x, s.y)))
		{
			continue;
		}
		for (iUnder = 1; (iUnder < 3) && mcLeaf.Get(s.x, s.y + iUnder + 1); iUnder++)
		{
		}
		cLines.Set(s.x, s.y, mpsPaint->bEveryLine || (mcLeaf.Get(s.x, s.y - 1) && (cLights.Get(s.x, s.y + iUnder) - cLights.Get(s.x, s.y - 1) > LINE_LEAST)));
	}
	cThin = cLines;
	for (const SPoint& s : mcLeaves)
	{
		if (cLines.Get(s.x, s.y) && cLines.Get(s.x - 1, s.y) && cLines.Get(s.x, s.y - 1) && cLines.Get(s.x - 1, s.y - 1))
		{
			cThin.Set(s.x, s.y, false);
		}
	}
	iLeast = mpsPaint->bEveryLine ? LEAST_EVERY_LINE : LEAST_LINE;
	for (const CPoints& cPatch : FindPatches(cThin, AROUND))
	{
		for (const SPoint& s : cPatch)
		{
			if ((int32)cPatch.Num() >= iLeast)
			{
				pcLines->Set(s, GetTreeColour(LINE_COLOUR));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It's on the leaves, and only by wood that's more than a pixel wide.  A scrap of leaves is left as it is, or it'd be a black speck on the branch.
//
//////////////////////////////////////////////////////////////////////////
void CTreeShaper::LineBranches(CPixels* pcLines)
{
	CMarks	cLeafy;
	CMarks	cWood;
	CMarks	cThick;
	SPoint	sNear;
	int32	x;
	int32	y;
	int32	i;

	cWood.Init(miWidth, miHeight, false, false);
	cThick = cWood;
	cLeafy = cWood;
	for (const CPoints& cPatch : FindPatches(mcLeaf))
	{
		for (const SPoint& s : cPatch)
		{
			cLeafy.Set(s.x, s.y, (cPatch.Num() >= LEAST_LEAFY) && (CountAround(mcLeaf, s.x, s.y) >= LEAST_LEAVES));
		}
	}
	for (y = 0; y < miHeight; y++)
	{
		for (x = 0; x < miWidth; x++)
		{
			cWood.Set(x, y, mpcSeen->Get(x, y).iTone == TREE_TONE_WOOD);
		}
	}
	for (y = 0; y < miHeight; y++)
	{
		for (x = 0; x < miWidth; x++)
		{
			cThick.Set(x, y, cWood.Get(x, y) && IsWide(cWood, x, y));
		}
	}
	for (const CPoints& cPatch : FindPatches(cThick, AROUND))
	{
		if (cPatch.Num() < LEAST_BRANCH)
		{
			continue;
		}
		for (const SPoint& s : cPatch)
		{
			for (i = 0; i < SIDES; i++)
			{
				sNear = s + gasAround[i];
				if (cLeafy.Get(sNear.x, sNear.y))
				{
					pcLines->Set(sNear, GetTreeColour(LINE_COLOUR));
				}
			}
		}
	}
}

