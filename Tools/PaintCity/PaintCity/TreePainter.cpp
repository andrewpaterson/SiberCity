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
#include "TreePainter.h"
#include "TreeShaper.h"


#define FILL_TIMES			3
#define SMALL_HOLE			7		//Pixels.
#define FOOT_LEFT			10		//Rows at the bottom of a turn that no hole's filled in: a tree stands on the middle of what's in them.
#define TIDY_TIMES			3
#define DARK_CRUMB			6
#define WOOD_CRUMB			4
#define LEAF_SPOT			6
#define SPECK_TIMES			10		//Each takes what's now by the leaves that were found the last time.
#define SETTLE_TIMES		2
#define LEAST_PATCH			4		//Pixels of one tone.
#define LEAST_TWIG			3
#define NEEDLE_SPECK		20

#define LEAF_BLUR			1.15
#define BARK_BLUR			.8
#define TONE_1_LIGHT		.24		//Leaves less light than this are the darkest.
#define TONE_2_LIGHT		.42
#define TONE_3_LIGHT		.66
#define TONE_2_SHARE		.65		//Of the places that are light enough for one, how many a leaf's started from.
#define TONE_3_SHARE		.59
#define STRAND_2_LIGHT		.34		//The same for what hangs in strands, which are only seen with some shade between them.
#define STRAND_3_LIGHT		.58
#define STRAND_2_SHARE		.55
#define STRAND_3_SHARE		.30
#define STRAND_SHORTEST		8		//Pixels.
#define STRAND_LONGEST		20
#define STRAND_CONTRAST		.7
#define LEAF_REACH			.2		//How much darker a place may be for a leaf to go on over it.
#define ROOT_HIGH			9		//Rows at a trunk's foot that have no bars, as one across a root looks like a line under it.
#define FURROW_AREA			16		//Pixels of a trunk for each.
#define TIP_SHARE			.8		//Of the tops of the lightest leaves, how many are brighter still.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreePainter::Paint(CSheet* pcSheet, CSheet* pcDead, CSwayPlaces* pcPlaces, const STreePaint* psPaint, int32 iHealth)
{
	int32	iTurn;
	int32	i;

	mpcSheet = pcSheet;
	miSheetWide = pcSheet->GetWidth() / SWAY_TURNS;
	mpcDead = pcDead;
	mpcPlaces = pcPlaces;
	mpsPaint = psPaint;
	miHealth = iHealth;
	FindSize();
	for (iTurn = 0; iTurn < SWAY_TURNS; iTurn++)
	{
		for (i = 0; (i < FILL_TIMES) && FillHoles(iTurn); i++)
		{
		}
	}
	FindLight(false);
	FindLight(true);
	for (iTurn = 0; iTurn < SWAY_TURNS; iTurn++)
	{
		ReadDrawn(iTurn);
		for (i = 0; i < mpcPlaces->NumLayers(iTurn); i++)
		{
			PaintLayer(iTurn, i);
		}
		for (i = 0; (i < TIDY_TIMES) && DropDots(iTurn); i++)
		{
		}
		DropCrumbs(iTurn, 0, DARK_CRUMB);
		DropCrumbs(iTurn, TREE_TONE_WOOD, WOOD_CRUMB);
		AddDetail(iTurn);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreePainter::FindSize(void)
{
	SSwayPlace*	psPlace;
	int32				iTurn;
	int32				i;

	msSize.Init(0, 0);
	for (iTurn = 0; iTurn < SWAY_TURNS; iTurn++)
	{
		for (i = 0; i < mpcPlaces->NumLayers(iTurn); i++)
		{
			psPlace = mpcPlaces->Get(iTurn, i);
			msSize.x = Greater(msSize.x, psPlace->sPlace.x + psPlace->sSize.x);
			msSize.y = Greater(msSize.y, psPlace->sPlace.y + psPlace->sSize.y);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Over all the turns, so that none is lighter than another.
//
//////////////////////////////////////////////////////////////////////////
void CTreePainter::FindLight(bool bFlower)
{
	CListOf<float64>	cLights;
	int32				x;
	int32				y;

	for (y = 0; y < mpcSheet->GetHeight(); y++)
	{
		for (x = 0; x < mpcSheet->GetWidth(); x++)
		{
			if (!mpcSheet->IsClear(x, y) && !IsDrawnWood(x, y) && (IsDrawnFlower(x, y) == bFlower))
			{
				cLights.Add(GetLuminance(mpcSheet->GetPaint(x, y)));
			}
		}
	}
	mafDark[bFlower] = 0;
	mafLight[bFlower] = 1;
	if (!cLights.IsEmpty())
	{
		cLights.Sort([](float64 a, float64 b) { return a < b; });
		mafDark[bFlower] = cLights[(cLights.Num() - 1) * 8 / 100];
		mafLight[bFlower] = cLights[(cLights.Num() - 1) * 95 / 100] + .001;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTreePainter::IsDrawnWood(int32 x, int32 y)
{
	return IsDrawnIn(x, y, mpsPaint->psWood->auiDrawn);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTreePainter::IsDrawnFlower(int32 x, int32 y)
{
	return (mpsPaint->apsFlowers[miHealth] != NULL) && IsDrawnIn(x, y, mpsPaint->apsFlowers[miHealth]->auiDrawn);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTreePainter::IsDrawnIn(int32 x, int32 y, const uint32* auiColours)
{
	SPaint	sPaint;
	int32	i;

	sPaint = mpcSheet->GetPaint(x, y);
	for (i = 0; i < TREE_DRAWN; i++)
	{
		if (IsSame(sPaint, GetTreeColour(auiColours[i])))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const STreeLeaves* CTreePainter::GetLeaves(bool bFlower)
{
	return GetTreeLeaves(mpsPaint, miHealth, bFlower);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPaint CTreePainter::GetTone(bool bFlower, int32 iTone)
{
	return GetTreeColour(GetLeaves(bFlower)->auiTones[iTone]);
}


//////////////////////////////////////////////////////////////////////////
//
// The layers are in the order they're drawn in, so the last at a place is what's seen.
//
//////////////////////////////////////////////////////////////////////////
void CTreePainter::Look(CTreeSeen* pcDest, int32 iTurn)
{
	SSwayPlace*	psPlace;
	STreeSeen			sSeen;
	int32				iLayer;
	int32				x;
	int32				y;

	sSeen.sSheet.Init(0, 0);
	sSeen.iTone = TREE_TONE_CLEAR;
	sSeen.bFlower = false;
	pcDest->Init(msSize.x, msSize.y, sSeen, sSeen);
	for (iLayer = 0; iLayer < mpcPlaces->NumLayers(iTurn); iLayer++)
	{
		psPlace = mpcPlaces->Get(iTurn, iLayer);
		for (y = 0; y < psPlace->sSize.y; y++)
		{
			for (x = 0; x < psPlace->sSize.x; x++)
			{
				sSeen.sSheet.Init(iTurn * miSheetWide + psPlace->sSheet.x + x, psPlace->sSheet.y + y);
				if (mpcSheet->IsClear(sSeen.sSheet.x, sSeen.sSheet.y))
				{
					continue;
				}
				ReadTone(&sSeen);
				pcDest->Set(psPlace->sPlace.x + x, psPlace->sPlace.y + y, sSeen);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Before any of the turn is painted.
//
//////////////////////////////////////////////////////////////////////////
void CTreePainter::ReadDrawn(int32 iTurn)
{
	CTreeSeen			cSeen;
	const STreeSeen*	psSeen;
	int32				x;
	int32				y;

	Look(&cSeen, iTurn);
	mcDrawn.Init(msSize.x, msSize.y, 0, 0);
	for (y = 0; y < msSize.y; y++)
	{
		for (x = 0; x < msSize.x; x++)
		{
			psSeen = &cSeen.Get(x, y);
			if (psSeen->iTone != TREE_TONE_CLEAR)
			{
				mcDrawn.Set(x, y, GetLuminance(mpcSheet->GetPaint(psSeen->sSheet.x, psSeen->sSheet.y)));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's at a place on the sheet.  Anything that isn't one of the tones is wood.
//
//////////////////////////////////////////////////////////////////////////
void CTreePainter::ReadTone(STreeSeen* psSeen)
{
	SPaint	sPaint;
	int32	i;

	sPaint = mpcSheet->GetPaint(psSeen->sSheet.x, psSeen->sSheet.y);
	psSeen->iTone = TREE_TONE_WOOD;
	psSeen->bFlower = false;
	for (i = 0; i < TREE_TONES; i++)
	{
		if (IsSame(sPaint, GetTone(false, i)))
		{
			psSeen->iTone = i;
		}
		else if ((mpsPaint->apsFlowers[miHealth] != NULL) && IsSame(sPaint, GetTone(true, i)))
		{
			psSeen->iTone = i;
			psSeen->bFlower = true;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreePainter::SetTone(const STreeSeen& sSeen, int32 iTone)
{
	mpcSheet->SetPaint(sSeen.sSheet.x, sSeen.sSheet.y, GetTone(sSeen.bFlower, iTone));
}


//////////////////////////////////////////////////////////////////////////
//
// Those between leaves that are a pixel wide, or only a few pixels, in the tree as it's put together: they're filled by the leaves beside them.  False if none was.
//
//////////////////////////////////////////////////////////////////////////
bool CTreePainter::FillHoles(int32 iTurn)
{
	CTreeSeen	cSeen;
	CMarks		cClear;
	CMarks		cSmall;
	bool		bFilled;
	bool		bBetween;
	int32		iLowest;
	int32		x;
	int32		y;

	Look(&cSeen, iTurn);
	cClear.Init(msSize.x, msSize.y, false, true);
	cSmall.Init(msSize.x, msSize.y, false, false);
	iLowest = 0;
	for (y = 0; y < msSize.y; y++)
	{
		for (x = 0; x < msSize.x; x++)
		{
			cClear.Set(x, y, cSeen.Get(x, y).iTone == TREE_TONE_CLEAR);
			iLowest = cClear.Get(x, y) ? iLowest : y;
		}
	}
	for (const CPoints& cPatch : FindPatches(cClear))
	{
		for (const SPoint& s : cPatch)
		{
			cSmall.Set(s.x, s.y, cPatch.Num() <= SMALL_HOLE);
		}
	}
	bFilled = false;
	for (y = 0; y <= iLowest - FOOT_LEFT; y++)
	{
		for (x = 0; x < msSize.x; x++)
		{
			//What's open to one side is the tree's outline.
			bBetween = (!cClear.Get(x - 1, y) && !cClear.Get(x + 1, y)) || (!cClear.Get(x, y - 1) && !cClear.Get(x, y + 1));
			if (cClear.Get(x, y) && (cSmall.Get(x, y) || (bBetween && !IsWide(cClear, x, y))))
			{
				bFilled = FillHole(iTurn, x, y) || bFilled;
			}
		}
	}
	return bFilled;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTreePainter::FillHole(int32 iTurn, int32 x, int32 y)
{
	size	ui;
	int32	i;

	for (ui = 0; ui < AROUND; ui++)
	{
		for (i = 0; i < mpcPlaces->NumLayers(iTurn); i++)
		{
			if (FillFrom(iTurn, i, x, y, gasAround[ui]))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Only inside the layer's own box, as there's another's next to it on the sheet.
//
//////////////////////////////////////////////////////////////////////////
bool CTreePainter::FillFrom(int32 iTurn, int32 iLayer, int32 x, int32 y, const SPoint& sFrom)
{
	SSwayPlace*	psPlace;
	int32				iLeft;

	psPlace = mpcPlaces->Get(iTurn, iLayer);
	x -= psPlace->sPlace.x;
	y -= psPlace->sPlace.y;
	if ((psPlace->iLayer == SWAY_TRUNK) || (x < 0) || (y < 0) || (x >= psPlace->sSize.x) || (y >= psPlace->sSize.y) ||
		(x + sFrom.x < 0) || (y + sFrom.y < 0) || (x + sFrom.x >= psPlace->sSize.x) || (y + sFrom.y >= psPlace->sSize.y))
	{
		return false;
	}
	iLeft = iTurn * miSheetWide + psPlace->sSheet.x;
	y += psPlace->sSheet.y;
	if (mpcSheet->IsClear(iLeft + x + sFrom.x, y + sFrom.y) || IsDrawnWood(iLeft + x + sFrom.x, y + sFrom.y))
	{
		return false;
	}
	mpcSheet->SetPaint(iLeft + x, y, mpcSheet->GetPaint(iLeft + x + sFrom.x, y + sFrom.y));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreePainter::PaintLayer(int32 iTurn, int32 iLayer)
{
	STreeLayerPaint		sLayer;
	SSwayPlace*	psPlace;
	int32				i;

	psPlace = mpcPlaces->Get(iTurn, iLayer);
	mcRandom.Init((uint32)(1000 * iTurn + psPlace->iLayer));
	ReadLayer(&sLayer, iTurn, psPlace);
	for (i = 0; (i < SPECK_TIMES) && DropSpecks(&sLayer); i++)
	{
	}
	GatherFlowers(&sLayer);
	LightLeaves(&sLayer);
	if (mpsPaint->eLeaf == TL_Hanging)
	{
		StampLeaves(&sLayer, 2, STRAND_2_LIGHT, STRAND_2_SHARE);
		StampLeaves(&sLayer, 3, STRAND_3_LIGHT, STRAND_3_SHARE);
	}
	else
	{
		StampLeaves(&sLayer, 2, TONE_2_LIGHT, TONE_2_SHARE);
		StampLeaves(&sLayer, 3, TONE_3_LIGHT, TONE_3_SHARE);
	}
	SettleTones(&sLayer);
	PaintLeaves(&sLayer);
	PaintTwigs(&sLayer);
	PaintBark(&sLayer);
	if (sLayer.bTrunk && (mpsPaint->psWood->eBark == TB_Bars))
	{
		PaintBars(&sLayer);
	}
	else if (sLayer.bTrunk && (mpsPaint->psWood->eBark != TB_Plain))
	{
		PaintFurrows(&sLayer);
	}
	mcRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreePainter::ReadLayer(STreeLayerPaint* psLayer, int32 iTurn, SSwayPlace* psPlace)
{
	int32	iAcross;
	int32	iDown;
	int32	x;
	int32	y;
	bool	bWood;

	psLayer->sSheet.Init(iTurn * miSheetWide + psPlace->sSheet.x, psPlace->sSheet.y);
	psLayer->bTrunk = psPlace->iLayer == SWAY_TRUNK;
	psLayer->cLeaf.Init(psPlace->sSize.x, psPlace->sSize.y, false, false);
	psLayer->cFlower = psLayer->cLeaf;
	psLayer->cWood = psLayer->cLeaf;
	psLayer->cTwig = psLayer->cLeaf;
	psLayer->cDrawn.Init(psPlace->sSize.x, psPlace->sSize.y, 0, 0);
	psLayer->cLit = psLayer->cDrawn;
	psLayer->cTones.Init(psPlace->sSize.x, psPlace->sSize.y, 0, 0);
	psLayer->cBark = psLayer->cTones;
	for (y = 0; y < psPlace->sSize.y; y++)
	{
		for (x = 0; x < psPlace->sSize.x; x++)
		{
			iAcross = psLayer->sSheet.x + x;
			iDown = psLayer->sSheet.y + y;
			psLayer->cTwig.Set(x, y, !mpcDead->IsClear(iAcross, iDown));
			if (!mpcSheet->IsClear(iAcross, iDown))
			{
				//A dying pine's brown needles are like its bark, and GetPlantKind has taken its whole trunk for them.
				bWood = IsDrawnWood(iAcross, iDown) || (psLayer->bTrunk && (miHealth == TREE_HEALTHS - 1) && psLayer->cTwig.Get(x, y));
				psLayer->cWood.Set(x, y, bWood);
				psLayer->cLeaf.Set(x, y, !bWood);
				psLayer->cFlower.Set(x, y, !bWood && IsDrawnFlower(iAcross, iDown));
				psLayer->cDrawn.Set(x, y, GetLuminance(mpcSheet->GetPaint(iAcross, iDown)));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A leaf that's as pale or as brown as the bark was taken for wood by GetPlantKind, most of all on a thin tree.  The dead tree has the real branches: what's wood
// where it has none is a leaf, but for the edge of a branch, and one a pixel wide with few leaves by it.  False if there were none.
//
//////////////////////////////////////////////////////////////////////////
bool CTreePainter::DropSpecks(STreeLayerPaint* psLayer)
{
	CPoints	cSpecks;
	int32	iLeafy;
	int32	x;
	int32	y;

	for (y = 0; y < psLayer->cWood.GetHeight(); y++)
	{
		for (x = 0; x < psLayer->cWood.GetWidth(); x++)
		{
			if (psLayer->cWood.Get(x, y) && !psLayer->cTwig.Get(x, y) && ((CountAround(psLayer->cWood, x, y) < 2) || (CountAround(psLayer->cLeaf, x, y) >= 5) ||
				(!psLayer->bTrunk && (CountAround(psLayer->cLeaf, x, y) >= 3)) || (IsWide(psLayer->cWood, x, y) && (CountAround(psLayer->cTwig, x, y) == 0))))
			{
				cSpecks.Add({x, y});
			}
		}
	}
	if (mpsPaint->eLeaf == TL_Needle)		//They're thin enough in the drawing for bits of every branch to show through them.
	{
		for (const CPoints& cPatch : FindPatches(psLayer->cWood))
		{
			iLeafy = 0;
			for (const SPoint& s : cPatch)
			{
				iLeafy += (CountAround(psLayer->cLeaf, s.x, s.y) >= 3) ? 1 : 0;
			}
			if ((cPatch.Num() <= NEEDLE_SPECK) && (iLeafy * 2 > (int32)cPatch.Num()))
			{
				cSpecks.AddAll(cPatch);
			}
		}
	}
	for (const SPoint& s : cSpecks)
	{
		psLayer->cWood.Set(s.x, s.y, false);
		psLayer->cLeaf.Set(s.x, s.y, true);
	}
	return !cSpecks.IsEmpty();
}


//////////////////////////////////////////////////////////////////////////
//
// A leaf that most of those round it are flowers is one too, and the other way round, so that neither's a speckle on the other.
//
//////////////////////////////////////////////////////////////////////////
void CTreePainter::GatherFlowers(STreeLayerPaint* psLayer)
{
	CMarks	cFlower;
	int32	iFlowers;
	int32	iLeaves;
	int32	x;
	int32	y;

	cFlower = psLayer->cFlower;
	for (y = 0; y < cFlower.GetHeight(); y++)
	{
		for (x = 0; x < cFlower.GetWidth(); x++)
		{
			iFlowers = CountAround(cFlower, x, y);
			iLeaves = CountAround(psLayer->cLeaf, x, y) - iFlowers;
			if (psLayer->cLeaf.Get(x, y) && (abs(iFlowers - iLeaves) > 1))
			{
				psLayer->cFlower.Set(x, y, iFlowers > iLeaves);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From how light they're drawn, and how far they are under the top of their clump and over the bottom of it.  Half of it is how light a leaf is among all of the
//
//////////////////////////////////////////////////////////////////////////
//layer's, so that each has light leaves and dark ones.
void CTreePainter::LightLeaves(STreeLayerPaint* psLayer)
{
	CLights				cBlurred;
	CPoints				cLeaves;
	float64				f;
	size				ui;
	int32				iOver;
	int32				iUnder;
	int32				x;
	int32				y;
	bool				bFlower;

	for (y = 0; y < psLayer->cDrawn.GetHeight(); y++)
	{
		for (x = 0; x < psLayer->cDrawn.GetWidth(); x++)
		{
			bFlower = IsDrawnFlower(psLayer->sSheet.x + x, psLayer->sSheet.y + y);
			psLayer->cLit.Set(x, y, (psLayer->cDrawn.Get(x, y) - mafDark[bFlower]) / (mafLight[bFlower] - mafDark[bFlower]));
		}
	}
	cBlurred = Blur(psLayer->cLit, psLayer->cLeaf, LEAF_BLUR);
	for (y = 0; y < cBlurred.GetHeight(); y++)
	{
		for (x = 0; x < cBlurred.GetWidth(); x++)
		{
			if (!psLayer->cLeaf.Get(x, y))
			{
				continue;
			}
			for (iOver = 0; (iOver < 9) && psLayer->cLeaf.Get(x, y - iOver - 1); iOver++)
			{
			}
			for (iUnder = 0; (iUnder < 4) && psLayer->cLeaf.Get(x, y + iUnder + 1); iUnder++)
			{
			}
			psLayer->cLit.Set(x, y, .62 * cBlurred.Get(x, y) + .38 * (1 - iOver / 9.0) + .10 * (iUnder / 4.0 - 1));
			cLeaves.Add({x, y});
		}
	}
	if (mpsPaint->eLeaf == TL_Hanging)
	{
		LightStrands(psLayer);
	}
	cBlurred = psLayer->cLit;
	cLeaves.Sort([&cBlurred](const SPoint& a, const SPoint& b) { return cBlurred.Get(a.x, a.y) < cBlurred.Get(b.x, b.y); });
	for (ui = 0; ui < cLeaves.Num(); ui++)
	{
		x = cLeaves[ui].x;
		y = cLeaves[ui].y;
		f = .5 * ui / PyGreater(1, (float64)cLeaves.Num() - 1) + .5 * PyGreater(0, PyLesser(1, cBlurred.Get(x, y)));
		psLayer->cLit.Set(x, y, f);
		psLayer->cTones.Set(x, y, (f > TONE_1_LIGHT) ? 1 : 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each column's a little lighter or darker than those next to it for some of its way down.
//
//////////////////////////////////////////////////////////////////////////
void CTreePainter::LightStrands(STreeLayerPaint* psLayer)
{
	float64	fMore;
	int32	iLeft;
	int32	x;
	int32	y;

	for (x = 0; x < psLayer->cLit.GetWidth(); x++)
	{
		iLeft = 0;
		fMore = 0;
		for (y = 0; y < psLayer->cLit.GetHeight(); y++)
		{
			if (iLeft == 0)
			{
				iLeft = mcRandom.Range(STRAND_SHORTEST, STRAND_LONGEST + 1);
				fMore = (mcRandom.Random() - .5) * STRAND_CONTRAST;
			}
			iLeft--;
			psLayer->cLit.Set(x, y, psLayer->cLit.Get(x, y) + fMore);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Small pointed leaves of one tone wherever it's light enough, in no order and not on top of each other.
//
//////////////////////////////////////////////////////////////////////////
void CTreePainter::StampLeaves(STreeLayerPaint* psLayer, int32 iTone, float64 fLeast, float64 fShare)
{
	CPoints	cPlaces;
	CMarks	cUsed;
	SPoint	sAt;
	size	ui;
	size	uiOther;
	int32	x;
	int32	y;

	for (y = 0; y < psLayer->cLit.GetHeight(); y++)
	{
		for (x = 0; x < psLayer->cLit.GetWidth(); x++)
		{
			if (psLayer->cLeaf.Get(x, y) && (psLayer->cLit.Get(x, y) > fLeast))
			{
				cPlaces.Add({x, y});
			}
		}
	}
	cUsed.Init(psLayer->cLit.GetWidth(), psLayer->cLit.GetHeight(), false, false);
	for (ui = cPlaces.Num(); ui > 0; ui--)
	{
		uiOther = mcRandom.Below((int32)ui);
		sAt = cPlaces[uiOther];
		cPlaces[uiOther] = cPlaces[ui - 1];
		if (!cUsed.Get(sAt.x, sAt.y) && (mcRandom.Random() <= fShare))
		{
			StampLeaf(psLayer, &cUsed, sAt, iTone, fLeast);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreePainter::StampLeaf(STreeLayerPaint* psLayer, CMarks* pcUsed, const SPoint& sAt, int32 iTone, float64 fLeast)
{
	float64	fAngle;
	float64	fAcross;
	float64	fDown;
	float64	fAlong;
	int32	iLength;
	int32	iWide;
	int32	x;
	int32	y;
	int32	i;
	int32	j;

	fAngle = FindAngle(psLayer, sAt);
	iLength = mcRandom.Range(mpsPaint->iShortest, mpsPaint->iLongest + 1) - ((iTone == TREE_TONES - 1) ? 1 : 0);
	fAcross = cos(fAngle);
	fDown = sin(fAngle);
	for (fAlong = 0; fAlong < iLength; fAlong += .5)
	{
		iWide = ((mpsPaint->eLeaf == TL_Pointed) && (fAlong >= .5) && (fAlong < iLength - 1.2)) ? 2 : 1;
		for (i = 0; i < iWide; i++)
		{
			x = PyRound(sAt.x + fAcross * fAlong + ((fabs(fDown) > fabs(fAcross)) ? i : 0));
			y = PyRound(sAt.y + fDown * fAlong + i * fabs(fAcross));
			if (!psLayer->cLeaf.Get(x, y))
			{
				continue;
			}
			if (psLayer->cLit.Get(x, y) > fLeast - LEAF_REACH)
			{
				psLayer->cTones.Set(x, y, iTone);
			}
			for (j = 0; j < (int32)AROUND; j++)
			{
				pcUsed->Set(x + gasAround[j].x, y + gasAround[j].y, true);
			}
			pcUsed->Set(x, y, true);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which way a leaf points, clockwise from the right: away from the nearest twig and a little up, or down if it hangs.
//
//////////////////////////////////////////////////////////////////////////
float64 CTreePainter::FindAngle(STreeLayerPaint* psLayer, const SPoint& sAt)
{
	SPoint	sTwig;
	int32	iNearest;
	int32	iFar;
	int32	x;
	int32	y;

	if (mpsPaint->eLeaf == TL_Hanging)
	{
		return ONCE_ROUND / 4 + Normal() * .08;
	}
	sTwig = {psLayer->cLit.GetWidth() / 2, psLayer->cLit.GetHeight() / 2};
	iNearest = 0x7fffffff;
	for (y = 0; y < psLayer->cLit.GetHeight(); y++)
	{
		for (x = 0; x < psLayer->cLit.GetWidth(); x++)
		{
			iFar = GetFarSquared({x, y}, sAt);
			if ((iFar < iNearest) && (psLayer->cTwig.Get(x, y) || psLayer->cWood.Get(x, y)))
			{
				iNearest = iFar;
				sTwig = {x, y};
			}
		}
	}
	return atan2(sAt.y - sTwig.y - .6, sAt.x - sTwig.x + .01) + Normal() * .45;
}


//////////////////////////////////////////////////////////////////////////
//
// A number about 0 that's seldom over 2 either way.
//
//////////////////////////////////////////////////////////////////////////
float64 CTreePainter::Normal(void)
{
	float64	fFar;

	fFar = sqrt(-2 * log(1 - mcRandom.Random()));
	return fFar * cos(ONCE_ROUND * mcRandom.Random());
}


//////////////////////////////////////////////////////////////////////////
//
// Small patches, and lines a pixel wide in the two darkest tones, are what most of the leaves round them are.
//
//////////////////////////////////////////////////////////////////////////
void CTreePainter::SettleTones(STreeLayerPaint* psLayer)
{
	CTones	cOld;
	CMarks	acTones[TREE_TONES];
	CMarks	cBad;
	int32	aiNums[TREE_TONES];
	int32	iTimes;
	int32	iTone;
	int32	iMost;
	int32	x;
	int32	y;
	int32	i;
	size	ui;

	for (iTimes = 0; iTimes < SETTLE_TIMES; iTimes++)
	{
		cOld = psLayer->cTones;
		cBad.Init(cOld.GetWidth(), cOld.GetHeight(), false, false);
		for (iTone = 0; iTone < TREE_TONES; iTone++)
		{
			acTones[iTone] = cBad;
		}
		for (y = 0; y < cOld.GetHeight(); y++)
		{
			for (x = 0; x < cOld.GetWidth(); x++)
			{
				acTones[cOld.Get(x, y)].Set(x, y, psLayer->cLeaf.Get(x, y));
			}
		}
		for (iTone = 0; iTone < TREE_TONES; iTone++)
		{
			for (const CPoints& cPatch : FindPatches(acTones[iTone]))
			{
				for (const SPoint& s : cPatch)
				{
					if ((cPatch.Num() < LEAST_PATCH) || ((iTone < 2) && (mpsPaint->eLeaf != TL_Hanging) && !IsWide(acTones[iTone], s.x, s.y)))
					{
						cBad.Set(s.x, s.y, true);
					}
				}
			}
		}
		for (y = 0; y < cOld.GetHeight(); y++)
		{
			for (x = 0; x < cOld.GetWidth(); x++)
			{
				if (!cBad.Get(x, y))
				{
					continue;
				}
				for (i = 0; i < TREE_TONES; i++)
				{
					aiNums[i] = 0;
				}
				for (ui = 0; ui < AROUND; ui++)
				{
					iTone = cOld.Get(x + gasAround[ui].x, y + gasAround[ui].y);
					if (psLayer->cLeaf.Get(x + gasAround[ui].x, y + gasAround[ui].y) && (iTone != cOld.Get(x, y)))
					{
						aiNums[iTone]++;
					}
				}
				iMost = FindMost(aiNums, false);
				psLayer->cTones.Set(x, y, (iMost >= 0) ? iMost : cOld.Get(x, y));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreePainter::PaintLeaves(STreeLayerPaint* psLayer)
{
	int32	x;
	int32	y;

	for (y = 0; y < psLayer->cLeaf.GetHeight(); y++)
	{
		for (x = 0; x < psLayer->cLeaf.GetWidth(); x++)
		{
			if (psLayer->cLeaf.Get(x, y))
			{
				mpcSheet->SetPaint(psLayer->sSheet.x + x, psLayer->sSheet.y + y, GetTone(psLayer->cFlower.Get(x, y), psLayer->cTones.Get(x, y)));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The ones that go through shaded leaves, but for bits of them.
//
//////////////////////////////////////////////////////////////////////////
void CTreePainter::PaintTwigs(STreeLayerPaint* psLayer)
{
	CMarks	cShown;
	CMarks	cWood;
	int32	x;
	int32	y;

	cShown.Init(psLayer->cLeaf.GetWidth(), psLayer->cLeaf.GetHeight(), false, false);
	cWood = psLayer->cWood;
	for (y = 0; y < cShown.GetHeight(); y++)
	{
		for (x = 0; x < cShown.GetWidth(); x++)
		{
			if (psLayer->cLeaf.Get(x, y) && psLayer->cTwig.Get(x, y) && (psLayer->cTones.Get(x, y) <= 1) && ((mpsPaint->eLeaf != TL_Needle) || !IsWide(psLayer->cTwig, x, y)))
			{
				cShown.Set(x, y, true);
				cWood.Set(x, y, true);
			}
		}
	}
	for (y = 0; y < cShown.GetHeight(); y++)
	{
		for (x = 0; x < cShown.GetWidth(); x++)
		{
			cShown.Set(x, y, cShown.Get(x, y) && (CountAround(cWood, x, y) > 0));
		}
	}
	for (const CPoints& cPatch : FindPatches(cShown))
	{
		for (const SPoint& s : cPatch)
		{
			if (cPatch.Num() >= LEAST_TWIG)
			{
				mpcSheet->SetPaint(psLayer->sSheet.x + s.x, psLayer->sSheet.y + s.y, GetTreeColour(mpsPaint->psWood->auiBark[mpsPaint->psWood->iTwig]));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreePainter::PaintBark(STreeLayerPaint* psLayer)
{
	CLights	cBlurred;
	int32	iTone;
	int32	x;
	int32	y;

	cBlurred = Blur(psLayer->cDrawn, psLayer->cWood, BARK_BLUR);
	for (y = 0; y < cBlurred.GetHeight(); y++)
	{
		for (x = 0; x < cBlurred.GetWidth(); x++)
		{
			if (psLayer->cWood.Get(x, y))
			{
				for (iTone = 0; (iTone < TREE_TONES - 1) && (cBlurred.Get(x, y) > mpsPaint->psWood->afLights[iTone]); iTone++)
				{
				}
				if (psLayer->bTrunk && (iTone > 1) && !psLayer->cWood.Get(x + 1, y))		//The trunk's round, and lit from the left.
				{
					iTone = 1;
				}
				mpcSheet->SetPaint(psLayer->sSheet.x + x, psLayer->sSheet.y + y, GetTreeColour(mpsPaint->psWood->auiBark[iTone]));
				psLayer->cBark.Set(x, y, iTone);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Dark lines from one side of the trunk or the other, up all of it but its roots.
//
//////////////////////////////////////////////////////////////////////////
void CTreePainter::PaintBars(STreeLayerPaint* psLayer)
{
	int32	iFirst;
	int32	iLast;
	int32	iNum;
	int32	iLong;
	int32	iFrom;
	int32	x;
	int32	y;

	for (y = psLayer->cWood.GetHeight() - 4; y > 0; y -= mcRandom.Range(3, 7))
	{
		iFirst = -1;
		iLast = -1;
		iNum = 0;
		for (x = 0; x < psLayer->cWood.GetWidth(); x++)
		{
			if (psLayer->cWood.Get(x, y))
			{
				iFirst = (iFirst < 0) ? x : iFirst;
				iLast = x;
				iNum++;
			}
		}
		if (iNum < 3)
		{
			continue;
		}
		iLong = mcRandom.Range(iNum / 3, Greater(2, iNum * 7 / 10 + 1));
		iFrom = (mcRandom.Random() < .5) ? iFirst : (iLast - iLong + 1);
		for (x = iFrom; x < iFrom + iLong; x++)
		{
			if (psLayer->cWood.Get(x, y) && (y < psLayer->cWood.GetHeight() - ROOT_HIGH))
			{
				mpcSheet->SetPaint(psLayer->sSheet.x + x, psLayer->sSheet.y + y, GetTreeColour(mpsPaint->psWood->uiBar));
			}
		}
		if ((mcRandom.Random() < .3) && psLayer->cWood.Get(iFrom, y - 1) && (y < psLayer->cWood.GetHeight() - ROOT_HIGH))
		{
			mpcSheet->SetPaint(psLayer->sSheet.x + iFrom, psLayer->sSheet.y + y - 1, GetTreeColour(mpsPaint->psWood->auiBark[0]));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Short lines up the trunk a tone darker than it is there, or flakes of it two pixels wide, some of them lighter.  Never at its edge.
//
//////////////////////////////////////////////////////////////////////////
void CTreePainter::PaintFurrows(STreeLayerPaint* psLayer)
{
	CPoints	cInside;
	SPoint	sAt;
	int32	iTone;
	int32	iWay;
	int32	iWide;
	int32	iLong;
	int32	x;
	int32	y;
	size	ui;

	for (y = 0; y < psLayer->cWood.GetHeight(); y++)
	{
		for (x = 0; x < psLayer->cWood.GetWidth(); x++)
		{
			if (psLayer->cWood.Get(x - 1, y) && psLayer->cWood.Get(x, y) && psLayer->cWood.Get(x + 1, y) && psLayer->cWood.Get(x + 2, y))
			{
				cInside.Add({x, y});
			}
		}
	}
	iWide = (mpsPaint->psWood->eBark == TB_Patches) ? 2 : 1;
	for (ui = 0; ui < cInside.Num() / FURROW_AREA; ui++)
	{
		sAt = cInside[mcRandom.Below((int32)cInside.Num())];
		iWay = ((iWide > 1) && (mcRandom.Random() < .5)) ? 1 : -1;
		iLong = (iWide > 1) ? mcRandom.Range(2, 4) : mcRandom.Range(3, 7);
		for (y = sAt.y; y < sAt.y + iLong; y++)
		{
			for (x = sAt.x; x < sAt.x + iWide; x++)
			{
				if (psLayer->cWood.Get(x - 1, y) && psLayer->cWood.Get(x, y) && psLayer->cWood.Get(x + 1, y))
				{
					iTone = Lesser(Greater(psLayer->cBark.Get(x, y) + iWay, 0), TREE_TONES - 1);
					mpcSheet->SetPaint(psLayer->sSheet.x + x, psLayer->sSheet.y + y, GetTreeColour(mpsPaint->psWood->auiBark[iTone]));
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where one layer shows through another a pixel's left by itself, or a dark line between lighter leaves.  They're what most of the leaves round them are.  False if
//
//////////////////////////////////////////////////////////////////////////
//there were none.
bool CTreePainter::DropDots(int32 iTurn)
{
	CTreeSeen	cSeen;
	int32		aiNums[TREE_TONES];
	int32		iTone;
	int32		iNear;
	int32		iLeaves;
	int32		iWood;
	int32		iMost;
	int32		x;
	int32		y;
	int32		i;
	size		ui;
	bool		bAlone;
	bool		bAny;

	Look(&cSeen, iTurn);
	bAny = false;
	for (y = 0; y < msSize.y; y++)
	{
		for (x = 0; x < msSize.x; x++)
		{
			iTone = cSeen.Get(x, y).iTone;
			if (iTone == TREE_TONE_CLEAR)
			{
				continue;
			}
			for (i = 0; i < TREE_TONES; i++)
			{
				aiNums[i] = 0;
			}
			iLeaves = 0;
			iWood = 0;
			for (ui = 0; ui < AROUND; ui++)
			{
				iNear = cSeen.Get(x + gasAround[ui].x, y + gasAround[ui].y).iTone;
				if (iNear >= 0)
				{
					aiNums[iNear]++;
					iLeaves++;
				}
				iWood += (iNear == TREE_TONE_WOOD) ? 1 : 0;
			}
			if (iLeaves < 5)
			{
				continue;
			}
			if (iTone == TREE_TONE_WOOD)
			{
				bAlone = iWood <= 1;
			}
			else
			{
				bAlone = (aiNums[iTone] <= 1) || ((iTone <= 1) && (mpsPaint->eLeaf != TL_Hanging) && (((cSeen.Get(x - 1, y).iTone > iTone) && (cSeen.Get(x + 1, y).iTone > iTone)) ||
																	((cSeen.Get(x, y - 1).iTone > iTone) && (cSeen.Get(x, y + 1).iTone > iTone))));
				aiNums[iTone] = 0;
			}
			iMost = FindMost(aiNums, true);
			if (bAlone && (iMost >= 0))
			{
				SetTone(cSeen.Get(x, y), iMost);
				bAny = true;
			}
		}
	}
	return bAny;
}


//////////////////////////////////////////////////////////////////////////
//
// Small patches of a tone that are among lighter leaves, and not at the edge or by a branch.
//
//////////////////////////////////////////////////////////////////////////
void CTreePainter::DropCrumbs(int32 iTurn, int32 iTone, int32 iMost)
{
	CTreeSeen	cSeen;
	CMarks		cMarks;
	SPoint		sNear;
	int32		aiNums[TREE_TONES];
	int32		iNear;
	int32		iAll;
	int32		iLeaves;
	int32		x;
	int32		y;
	int32		i;

	Look(&cSeen, iTurn);
	cMarks.Init(msSize.x, msSize.y, false, false);
	for (y = 0; y < msSize.y; y++)
	{
		for (x = 0; x < msSize.x; x++)
		{
			cMarks.Set(x, y, cSeen.Get(x, y).iTone == iTone);
		}
	}
	for (const CPoints& cPatch : FindPatches(cMarks))
	{
		if ((int32)cPatch.Num() > iMost)
		{
			continue;
		}
		for (i = 0; i < TREE_TONES; i++)
		{
			aiNums[i] = 0;
		}
		iAll = 0;
		iLeaves = 0;
		for (const SPoint& s : cPatch)
		{
			for (i = 0; i < SIDES; i++)
			{
				sNear = s + gasAround[i];
				iNear = cSeen.Get(sNear.x, sNear.y).iTone;
				if (iNear != iTone)
				{
					iAll++;
				}
				if ((iNear != iTone) && (iNear > 0))
				{
					aiNums[iNear]++;
					iLeaves++;
				}
			}
		}
		if ((iLeaves > 0) && (iLeaves * 3 >= iAll * 2))
		{
			for (const SPoint& s : cPatch)
			{
				SetTone(cSeen.Get(s.x, s.y), FindMost(aiNums, false));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The other way round: a few pixels of leaf that are on a trunk or a branch, by themselves.  Each is to be painted as the wood next to it, once the detail's on, as that would
// be another wherever there's one leaf fewer.
//
//////////////////////////////////////////////////////////////////////////
void CTreePainter::FindSpots(CPixels* pcSpots, int32 iTurn)
{
	CTreeSeen			cSeen;
	CMarks				cMarks;
	SPoint				sNear;
	const STreeSeen*	psNear;
	const STreeSeen*	psWood;
	int32				iAll;
	int32				iWood;
	int32				x;
	int32				y;
	int32				i;

	Look(&cSeen, iTurn);
	cMarks.Init(msSize.x, msSize.y, false, false);
	for (y = 0; y < msSize.y; y++)
	{
		for (x = 0; x < msSize.x; x++)
		{
			cMarks.Set(x, y, cSeen.Get(x, y).iTone >= 0);
		}
	}
	for (const CPoints& cPatch : FindPatches(cMarks))
	{
		if (cPatch.Num() > LEAF_SPOT)
		{
			continue;
		}
		iAll = 0;
		iWood = 0;
		psWood = NULL;
		for (const SPoint& s : cPatch)
		{
			for (i = 0; i < SIDES; i++)
			{
				sNear = s + gasAround[i];
				psNear = &cSeen.Get(sNear.x, sNear.y);
				if (psNear->iTone < 0)
				{
					iAll++;
				}
				if (psNear->iTone == TREE_TONE_WOOD)
				{
					iWood++;
					psWood = psNear;
				}
			}
		}
		if ((psWood != NULL) && (iWood * 4 >= iAll * 3))
		{
			for (const SPoint& s : cPatch)
			{
				pcSpots->Set(s.x, s.y, mpcSheet->GetPaint(psWood->sSheet.x, psWood->sSheet.y));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Small leaves that are little enough lighter or darker than what they're on that the tones still show as they are, and then the shape of the whole.
//
//////////////////////////////////////////////////////////////////////////
void CTreePainter::AddDetail(int32 iTurn)
{
	CTreeShaper	cShaper;
	CTreeSeen	cSeen;
	CPixels		cMarks;
	CPixels		cLeaves;
	CPixels		cLines;
	CPixels		cSpots;

	Look(&cSeen, iTurn);
	FindSpots(&cSpots, iTurn);
	mcRandom.Init((uint32)(5 + iTurn));
	MarkLeaves(&cMarks, cSeen);
	MarkRims(&cMarks, cSeen);
	mcRandom.Kill();
	cShaper.Shape(&cLeaves, &cLines, cSeen, cMarks, mcDrawn, mpsPaint, miHealth, iTurn);
	PaintShaped(iTurn, cLeaves);
	for (const SPixelOf<SPaint>& s : cLines)
	{
		mpcSheet->SetPaint(cSeen.Get(s.x, s.y).sSheet.x, cSeen.Get(s.x, s.y).sSheet.y, s.t);
	}
	for (const SPixelOf<SPaint>& s : cSpots)
	{
		mpcSheet->SetPaint(cSeen.Get(s.x, s.y).sSheet.x, cSeen.Get(s.x, s.y).sSheet.y, s.t);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Leaves that are behind others are painted as those are, so that nothing else shows when the wind moves one from in front of another.
//
//////////////////////////////////////////////////////////////////////////
void CTreePainter::PaintShaped(int32 iTurn, const CPixels& cLeaves)
{
	SSwayPlace*			psPlace;
	STreeSeen			sSeen;
	const SPaint*		psPaint;
	int32				iLayer;
	int32				x;
	int32				y;

	for (iLayer = 0; iLayer < mpcPlaces->NumLayers(iTurn); iLayer++)
	{
		psPlace = mpcPlaces->Get(iTurn, iLayer);
		for (y = 0; y < psPlace->sSize.y; y++)
		{
			for (x = 0; x < psPlace->sSize.x; x++)
			{
				sSeen.sSheet.Init(iTurn * miSheetWide + psPlace->sSheet.x + x, psPlace->sSheet.y + y);
				psPaint = cLeaves.Get(psPlace->sPlace.x + x, psPlace->sPlace.y + y);
				if (mpcSheet->IsClear(sSeen.sSheet.x, sSeen.sSheet.y) || (psPaint == NULL))
				{
					continue;
				}
				ReadTone(&sSeen);
				if (sSeen.iTone >= 0)
				{
					mpcSheet->SetPaint(sSeen.sSheet.x, sSeen.sSheet.y, *psPaint);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Small leaves inside a tone, two pixels long, each with some shade under it.
//
//////////////////////////////////////////////////////////////////////////
void CTreePainter::MarkLeaves(CPixels* pcPixels, const CTreeSeen& cSeen)
{
	static const int32	aiDowns[4] = {-1, 0, 1, 1};
	CPoints				cPlaces;
	CMarks				cUsed;
	SPoint				sAt;
	SPoint				sEnd;
	SPaint				sPaint;
	float64				fMiddle;
	size				ui;
	size				uiOther;
	int32				iTone;
	int32				x;
	int32				y;
	bool				bInside;

	fMiddle = 0;
	for (y = 0; y < msSize.y; y++)
	{
		for (x = 0; x < msSize.x; x++)
		{
			if (cSeen.Get(x, y).iTone >= 0)
			{
				cPlaces.Add({x, y});
				fMiddle += x;
			}
		}
	}
	fMiddle /= PyGreater(1, (float64)cPlaces.Num());
	cUsed.Init(msSize.x, msSize.y, false, false);
	for (ui = cPlaces.Num(); ui > 0; ui--)
	{
		uiOther = mcRandom.Below((int32)ui);
		sAt = cPlaces[uiOther];
		cPlaces[uiOther] = cPlaces[ui - 1];
		iTone = cSeen.Get(sAt.x, sAt.y).iTone;
		bInside = !cUsed.Get(sAt.x, sAt.y);
		for (x = 0; x < SIDES; x++)
		{
			bInside = bInside && (cSeen.Get(sAt.x + gasAround[x].x, sAt.y + gasAround[x].y).iTone == iTone);
		}
		if (!bInside)
		{
			continue;
		}
		sEnd = {(mpsPaint->eLeaf == TL_Hanging) ? 0 : ((sAt.x >= fMiddle) != (mcRandom.Random() < .25)) ? 1 : -1, (mpsPaint->eLeaf == TL_Hanging) ? 1 : aiDowns[mcRandom.Below(4)]};
		sEnd = sAt + sEnd;
		sPaint = GetLighter(cSeen.Get(sAt.x, sAt.y));
		if (iTone == TREE_TONES - 1)
		{
			sPaint = (mcRandom.Random() < .55) ? sPaint : GetDarker(cSeen.Get(sAt.x, sAt.y));
		}
		pcPixels->Set(sAt, sPaint);
		if (cSeen.Get(sEnd.x, sEnd.y).iTone == iTone)
		{
			pcPixels->Set(sEnd, sPaint);
		}
		if ((iTone > 0) && !pcPixels->Has(sAt.x, sAt.y + 1))
		{
			pcPixels->Set(sAt.x, sAt.y + 1, GetDarker(cSeen.Get(sAt.x, sAt.y + 1)));
		}
		for (y = sAt.y - 2; y <= sAt.y + 2; y++)
		{
			for (x = sAt.x - 2; x <= sAt.x + 2; x++)
			{
				cUsed.Set(x, y, true);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The tops of the lightest leaves are brighter, and there's a dark line under them and at the bottom of each clump.
//
//////////////////////////////////////////////////////////////////////////
void CTreePainter::MarkRims(CPixels* pcPixels, const CTreeSeen& cSeen)
{
	int32	iTone;
	int32	iOver;
	int32	x;
	int32	y;

	for (y = 0; y < msSize.y; y++)
	{
		for (x = 0; x < msSize.x; x++)
		{
			iTone = cSeen.Get(x, y).iTone;
			iOver = cSeen.Get(x, y - 1).iTone;
			if ((iTone == TREE_TONES - 1) && (iOver < iTone) && (mcRandom.Random() < TIP_SHARE))
			{
				pcPixels->Set(x, y, GetTreeColour(GetLeaves(cSeen.Get(x, y).bFlower)->uiTip));
			}
			else if ((iTone > 0) && (iTone < TREE_TONES - 1) && (iOver > iTone))
			{
				pcPixels->Set(x, y, GetDarker(cSeen.Get(x, y)));
			}
			else if ((iTone > 1) && (cSeen.Get(x, y + 1).iTone == TREE_TONE_CLEAR))
			{
				pcPixels->Set(x, y, GetDarker(cSeen.Get(x, y)));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPaint CTreePainter::GetLighter(const STreeSeen& sSeen)
{
	if (sSeen.iTone == TREE_TONES - 1)
	{
		return GetTreeColour(GetLeaves(sSeen.bFlower)->uiTip);
	}
	return Blend(GetTone(sSeen.bFlower, sSeen.iTone), GetTone(sSeen.bFlower, sSeen.iTone + 1), .5);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPaint CTreePainter::GetDarker(const STreeSeen& sSeen)
{
	return Blend(GetTone(sSeen.bFlower, sSeen.iTone), GetTone(sSeen.bFlower, Greater(sSeen.iTone - 1, 0)), .5);
}

