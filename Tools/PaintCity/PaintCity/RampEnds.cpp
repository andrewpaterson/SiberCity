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
#include <string.h>
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/Facades.h"
#include "SiberCityLib/LinePlanner.h"
#include "SiberCityLib/PictureStore.h"
#include "Commands.h"
#include "RampEnds.h"
#include "Sheet.h"


#define RAMP_CITIES		2			//As many as have a motorway each way.
#define RAMP_FINE		.01			//Of a fine cell: how far down it's looked for each time.
#define RAMP_EDGE		.03			//Under a top that this is less than, it's that top that's seen.
#define RAMP_BARRIER	4.0
#define RAMP_LINE		3.0			//How far in from the outside of the barrier the yellow line is to.


//A game cell of an end, on one of its levels.
struct SRampCell
{
	size		uiPicture;
	int32		iUnder;			//0 the road, 1 what's under it.
	int32		iOut;			//Game cells from the motorway: -1 is the motorway's own.
	float64		fPast;			//As GetMergePast is where its fine cells start.
	bool		bAlongX;
	bool		bBack;			//It narrows the other way.
	bool		bMirror;		//It's on the far side of the motorway.
	bool		bSloped;		//Some of the slope's in it, once it's been drawn.
};


//What a line of sight comes to in a tile.
struct SRampHit
{
	uint16		uiKind;
	bool		bTop;
	float64		x;		//Fine cells in the tile.
	float64		y;
	float64		z;
};


//The ends in some cities.
class CRampEnds
{
protected:
	CCity						mcCity;
	CPictureList				mcList;
	CPictureStore				mcStore;
	CFacades					mcFacades;
	CArrayTemplate<SRampCell>	masCells;
	size						muiRoad;		//A picture that's all road, and one that's all what's under it.
	size						muiUnder;

public:
	bool		Init(int32 iSeed);
	void		Kill(void);

	size		NumCells(void);
	SRampCell*	Get(size uiCell);
	uint64		GetHash(SRampCell* psCell);
	bool		IsShared(SRampCell* psCell);
	void		Draw(CSheet* pcDest, SRampCell* psCell);

protected:
	void		FindCells(SLayoutLine* psLine);
	void		AddCell(SLayoutLine* psLine, int32 iAlong, int32 iOut, bool bMirror, int32 iUnder);
	bool		FindHit(SRampHit* psHit, SRampCell* psCell, int32 x, int32 y);
	ARGB32		GetSide(SRampHit* psHit, ECitySide eSide);
	uint16		GetKind(SRampCell* psCell, float64 x, float64 y, float64 z);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CRampEnds::Init(int32 iSeed)
{
	size	ui;

	mcCity.Init();
	MakeCity(&mcCity, iSeed);
	mcList.Init();
	mcList.Gather(mcCity.GetGrid());
	mcStore.Init(mcCity.GetGrid(), &mcList, "Pictures");
	mcFacades.Init("Pictures");
	masCells.Init();
	muiRoad = 0;
	muiUnder = 0;
	for (ui = 0; ui < mcCity.GetLayout()->GetLines()->NumElements(); ui++)
	{
		if (mcCity.GetLayout()->GetLines()->Get(ui)->eKind == LK_Motorway)
		{
			FindCells(mcCity.GetLayout()->GetLines()->Get(ui));
		}
	}
	if (masCells.NumElements() == 0)
	{
		printf("City %d has no lanes that narrow.\n", iSeed);
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRampEnds::Kill(void)
{
	masCells.Kill();
	mcFacades.Kill();
	mcStore.Kill();
	mcList.Kill();
	mcCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CRampEnds::NumCells(void) { return masCells.NumElements(); }
SRampCell* CRampEnds::Get(size uiCell) { return masCells.Get(uiCell); }
uint64 CRampEnds::GetHash(SRampCell* psCell) { return mcList.Get(psCell->uiPicture)->uiHash; }


//////////////////////////////////////////////////////////////////////////
//
// Whether its pattern is anywhere but in these ends, so that it can't have a
// picture of one of them.
//
//////////////////////////////////////////////////////////////////////////
bool CRampEnds::IsShared(SRampCell* psCell)
{
	size	ui;
	uint32	uiUses;

	uiUses = 0;
	for (ui = 0; ui < NumCells(); ui++)
	{
		uiUses += (Get(ui)->uiPicture == psCell->uiPicture) ? 1 : 0;
	}
	return uiUses != mcList.Get(psCell->uiPicture)->uiUses;
}


//////////////////////////////////////////////////////////////////////////
//
// The motorway's own edge too, as the slope comes in to it.
//
//////////////////////////////////////////////////////////////////////////
void CRampEnds::FindCells(SLayoutLine* psLine)
{
	int32	iLength;
	int32	iAlong;
	int32	iUnder;
	int32	i;

	iLength = GetLength(&psLine->cRect, psLine->bAlongX);
	for (iAlong = 0; iAlong < iLength; iAlong++)
	{
		for (iUnder = 0; iUnder < 2; iUnder++)
		{
			for (i = -1; i < SLIP_WIDTH; i++)
			{
				AddCell(psLine, iAlong, i, false, iUnder);
				AddCell(psLine, iAlong, i, true, iUnder);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRampEnds::AddCell(SLayoutLine* psLine, int32 iAlong, int32 iOut, bool bMirror, int32 iUnder)
{
	STurnedPattern	sPattern;
	SCityPicture*	psPicture;
	SRampCell		sAdded;
	SInt32Vec2		sCell;
	SInt32Vec2		sBeside;
	int32			iWidth;
	int32			iMargin;
	int32			iFirst;
	int32			iLast;
	int32			iLevel;

	iWidth = GetDeckWidth(LK_Motorway);
	iMargin = gasLineKinds[LK_Motorway].iMargin;
	sCell = GetCellAlong(&psLine->cRect, psLine->bAlongX, iAlong, iMargin + (bMirror ? iWidth + iOut : -1 - iOut));
	sBeside = GetCellAlong(&psLine->cRect, psLine->bAlongX, iAlong, iMargin + (bMirror ? iWidth + Greater(iOut, 0) : -1 - Greater(iOut, 0)));
	iFirst = GetMergePast(mcCity.GetLayout(), sBeside, psLine->bAlongX, 0);
	iLast = GetMergePast(mcCity.GetLayout(), sBeside, psLine->bAlongX, PATTERN_SIZE - 1);
	iLevel = (GetLineHeight(LK_Motorway) - mcCity.GetGrid()->GetBase(sCell.x, sCell.y)) / PATTERN_SIZE - iUnder;
	sPattern = mcCity.GetGrid()->GetPattern(sCell.x, sCell.y, iLevel);
	psPicture = mcList.Find(sPattern.uiPattern, sPattern.uiTurn, mcCity.GetGrid()->GetPictureSlope(sCell.x, sCell.y, sPattern));
	if (psPicture == NULL)
	{
		return;
	}
	if ((iFirst == 0) && (iLast == 0) && (iOut == 0))
	{
		muiRoad = (iUnder == 0) ? mcStore.GetIndex(psPicture) : muiRoad;	//Where it's whole its inner half has nothing on it.
		muiUnder = (iUnder == 1) ? mcStore.GetIndex(psPicture) : muiUnder;
	}
	if (iFirst == iLast)
	{
		return;
	}

	memset(&sAdded, 0, sizeof(SRampCell));
	sAdded.uiPicture = mcStore.GetIndex(psPicture);
	sAdded.iUnder = iUnder;
	sAdded.iOut = iOut;
	sAdded.bAlongX = psLine->bAlongX;
	sAdded.bBack = iLast < iFirst;
	sAdded.bMirror = bMirror;
	sAdded.fPast = sAdded.bBack ? iFirst + 1 : iFirst;
	masCells.Add(&sAdded);
}


//////////////////////////////////////////////////////////////////////////
//
// What's at a place in a game cell, where its fine cells would be if they
// were as small as could be.
//
//////////////////////////////////////////////////////////////////////////
uint16 CRampEnds::GetKind(SRampCell* psCell, float64 x, float64 y, float64 z)
{
	float64	fAlong;
	float64	fAcross;
	float64	fOut;
	float64	fIn;		//From the outside of the barrier.

	fAlong = psCell->bAlongX ? x : y;
	fAcross = psCell->bAlongX ? y : x;
	fOut = psCell->iOut * PATTERN_SIZE + (psCell->bMirror ? fAcross : PATTERN_SIZE - fAcross);
	fIn = SLIP_WIDTH * PATTERN_SIZE - (psCell->fPast + (psCell->bBack ? -fAlong : fAlong)) * SLIP_WIDTH / SLIP_TAPER - fOut;
	if (fIn < 0)
	{
		return FK_Air;
	}
	if (psCell->iUnder == 0)
	{
		if ((fIn < 1) && (z < RAMP_BARRIER))
		{
			return FK_ConcreteBarrier;
		}
		return (z >= 1) ? FK_Air : (((fIn >= RAMP_LINE - 1) && (fIn < RAMP_LINE)) ? FK_YellowRoadLine : FK_Asphalt);
	}
	if (fIn < 1)
	{
		return (z < 2) ? FK_Air : (((z >= 4) && (z < 5)) ? FK_Conduit : FK_ConcreteColumn);
	}
	return (z < 3) ? FK_Air : FK_Concrete;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CRampEnds::FindHit(SRampHit* psHit, SRampCell* psCell, int32 x, int32 y)
{
	float64	fApart;		//x less y, and the two together.
	float64	fBoth;
	float64	xAt;
	float64	yAt;
	float64	z;

	fApart = (x + .5 - CELL_HALF_WIDTH) * PATTERN_SIZE / CELL_HALF_WIDTH;
	for (z = PATTERN_SIZE - RAMP_FINE / 2; z > 0; z -= RAMP_FINE)
	{
		fBoth = (y + .5 - LEVEL_HEIGHT + z * FINE_HEIGHT) * PATTERN_SIZE / CELL_HALF_HEIGHT;
		xAt = (fBoth + fApart) / 2;
		yAt = (fBoth - fApart) / 2;
		if ((xAt < 0) || (yAt < 0) || (xAt >= PATTERN_SIZE) || (yAt >= PATTERN_SIZE))
		{
			continue;
		}
		psHit->uiKind = GetKind(psCell, xAt, yAt, z);
		psHit->x = xAt;
		psHit->y = yAt;
		psHit->z = z;
		if (psHit->uiKind != FK_Air)
		{
			psHit->bTop = (z + RAMP_EDGE >= PATTERN_SIZE) ? (z + RAMP_FINE >= PATTERN_SIZE) : (GetKind(psCell, xAt, yAt, z + RAMP_EDGE) == FK_Air);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// As its kind is painted, as dark as that side of it is.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 CRampEnds::GetSide(SRampHit* psHit, ECitySide eSide)
{
	const SFacade*	psPlain;
	int32			iAcross;
	int32			iDown;

	psPlain = mcFacades.FindPlain(psHit->uiKind);
	if (psPlain == NULL)
	{
		return GetSideColour(psHit->uiKind, eSide);
	}
	iAcross = (int32)(((eSide == CS_South) ? psHit->x : PATTERN_SIZE - psHit->y) * FACADE_WIDTH / PATTERN_SIZE);
	iDown = FACADE_HEIGHT - 1 - (int32)(psHit->z * FINE_HEIGHT);
	return ScaleColour(psPlain->aasPixels[0][Lesser(iDown, FACADE_HEIGHT - 1) * FACADE_WIDTH + Lesser(iAcross, FACADE_WIDTH - 1)], Get8BitGreenColour(GetSideColour(psHit->uiKind, eSide)), Get8BitGreenColour(GetSideColour(psHit->uiKind, CS_South)));
}


//////////////////////////////////////////////////////////////////////////
//
// A tile of it as a slope.  A road and what's under it are as they are
// where they're whole.
//
//////////////////////////////////////////////////////////////////////////
void CRampEnds::Draw(CSheet* pcDest, SRampCell* psCell)
{
	SRampHit	sHit;
	int32		x;
	int32		y;

	pcDest->Init(PICTURE_WIDTH, PICTURE_HEIGHT);
	for (y = 0; y < PICTURE_HEIGHT; y++)
	{
		for (x = 0; x < PICTURE_WIDTH; x++)
		{
			if (!FindHit(&sHit, psCell, x, y))
			{
				continue;
			}
			psCell->bSloped = psCell->bSloped || ((sHit.uiKind != FK_Asphalt) && (sHit.uiKind != FK_Concrete));
			if (sHit.bTop && ((sHit.uiKind == FK_Asphalt) || (sHit.uiKind == FK_Concrete)))
			{
				pcDest->Set(x, y, mcStore.GetColours((sHit.uiKind == FK_Asphalt) ? muiRoad : muiUnder)->Get(x, y));
			}
			else
			{
				pcDest->Set(x, y, sHit.bTop ? GetGuideColour(sHit.uiKind, 100) : GetSide(&sHit, psCell->bAlongX ? CS_South : CS_East));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A tile of an end into its file.  False if it can't be written.
//
//////////////////////////////////////////////////////////////////////////
static bool SaveRampTile(CSheet* pcTile, uint64 uiHash)
{
	CChars	szFile;
	bool	bResult;

	szFile.Init(PICTURES_FOLDER "Finished/");
	szFile.AppendHexLower(uiHash, 16);
	szFile.Append(".png");
	bResult = pcTile->SaveChanged(szFile.Text());
	szFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The ends' patterns, which are the same in every city.
//
//////////////////////////////////////////////////////////////////////////
static bool FinishRamps(int iArguments, char** aszArguments)
{
	CRampEnds						cEnds;
	CSheet							cTile;
	CHashMapTemplate<uint64, bool>	cDone;
	SRampCell*						psCell;
	uint64							uiHash;
	int32							iSeed;
	size							ui;
	bool							bResult;
	bool							bSloped;

	(void)iArguments;
	(void)aszArguments;
	cDone.Init();
	bResult = true;
	for (iSeed = 1; bResult && (iSeed <= RAMP_CITIES); iSeed++)
	{
		bResult = cEnds.Init(iSeed);
		for (ui = 0; bResult && (ui < cEnds.NumCells()); ui++)
		{
			psCell = cEnds.Get(ui);
			uiHash = cEnds.GetHash(psCell);
			if (cDone.Get(&uiHash) != NULL)
			{
				continue;
			}
			cEnds.Draw(&cTile, psCell);
			bSloped = psCell->bSloped && !cEnds.IsShared(psCell);
			bResult = !bSloped || SaveRampTile(&cTile, uiHash);
			cDone.Put(&uiHash, &bSloped);
			cTile.Kill();
		}
		cEnds.Kill();
	}
	cDone.Kill();
	return bResult;
}


static const SCommand	gasRampCommands[] =
{
	{"finish",	0,	FinishRamps,	"",	"where the lane that each ends in narrows, as a slope, which its fine cells go down in steps"},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool RunRampCommand(int iArguments, char** aszArguments)
{
	return RunCommand(gasRampCommands, sizeof(gasRampCommands) / sizeof(SCommand), "ramps ", iArguments, aszArguments);
}

