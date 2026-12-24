/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "CityLayout.h"
#include "Guide.h"


#define GUIDE_FACES			3
#define GUIDE_HEIGHT_STEPS	24		//Steps down the line of sight for each fine cell of height.
#define GUIDE_ACROSS		40		//Of these in a fine cell, x and y go down two each step.
#define GUIDE_JOINT_WIDTH	8		//Of these as well: a pixel's worth.
#define GUIDE_JOINT_PERCENT	66		//The brightness of a joint, of 100 of the piece's.
#define GUIDE_MOST_PIXELS	1000	//Of the 1600 of the tile's ground: a kind with as much is most of the tile.


//The brightness of a fine cell's top, and of its sides towards the lower right and the lower left, of 100.
static const int32	gaiFacePercents[GUIDE_FACES] = {100, 58, 78};


//////////////////////////////////////////////////////////////////////////
//
// Where the northern corner of a game cell's ground is on the screen at
// a height, in pixels from the city's.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetScreenPlace(int32 x, int32 y, int32 iFineHeight)
{
	SInt32Vec2	sPlace;

	sPlace.Init((x - y) * CELL_HALF_WIDTH, (x + y) * CELL_HALF_HEIGHT - iFineHeight * FINE_HEIGHT);
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 GetPictureHeight(uint8 uiSlope)
{
	return PICTURE_HEIGHT + ((uiSlope != SLOPE_FLAT) ? PICTURE_SLOPE : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// How high sloping ground is, a step being iSize, at a place out of iSize
// across it: GetGroundRise's shape, as finely as is asked.
//
//////////////////////////////////////////////////////////////////////////
int32 GetFinerRise(uint8 uiSlope, int32 iX, int32 iY, int32 iSize)
{
	int32	iNorthWest;
	int32	iNorthEast;
	int32	iSouthEast;
	int32	iSouthWest;

	iNorthWest = uiSlope & 1;
	iNorthEast = (uiSlope >> 1) & 1;
	iSouthEast = (uiSlope >> 2) & 1;
	iSouthWest = (uiSlope >> 3) & 1;
	if (iNorthWest == iSouthEast)
	{
		if (iX >= iY)
		{
			return iNorthWest * iSize + (iNorthEast - iNorthWest) * iX + (iSouthEast - iNorthEast) * iY;
		}
		return iNorthWest * iSize + (iSouthWest - iNorthWest) * iY + (iSouthEast - iSouthWest) * iX;
	}
	if (iX + iY <= iSize)
	{
		return iNorthWest * iSize + (iNorthEast - iNorthWest) * iX + (iSouthWest - iNorthWest) * iY;
	}
	return iSouthEast * iSize + (iSouthWest - iSouthEast) * (iSize - iX) + (iNorthEast - iSouthEast) * (iSize - iY);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddSeen(CArrayTemplate<SSeenKind>* pasSeen, uint16 uiKind, bool bTop, int32 x, int32 y, int32 z)
{
	SSeenKind*	psSeen;
	size		ui;

	psSeen = NULL;
	for (ui = 0; ui < pasSeen->NumElements(); ui++)
	{
		if (pasSeen->Get(ui)->uiKind == uiKind)
		{
			psSeen = pasSeen->Get(ui);
			break;
		}
	}
	if (psSeen == NULL)
	{
		psSeen = pasSeen->Add();
		psSeen->uiKind = uiKind;
		psSeen->uiPad = 0;
		psSeen->uiPixels = 0;
		psSeen->uiTops = 0;
		psSeen->sLow.Init(x, y, z);
		psSeen->sHigh.Init(x, y, z);
	}
	psSeen->uiPixels++;
	psSeen->uiTops += bTop ? 1 : 0;
	psSeen->sLow.Init(Lesser(psSeen->sLow.x, x), Lesser(psSeen->sLow.y, y), Lesser(psSeen->sLow.z, z));
	psSeen->sHigh.Init(Greater(psSeen->sHigh.x, x), Greater(psSeen->sHigh.y, y), Greater(psSeen->sHigh.z, z));
}


//////////////////////////////////////////////////////////////////////////
//
// How many steps down the line of sight until it's in another fine cell.
// Outside the pattern that's all of them to the last before it.  On a
// slope the cells' tops aren't level, so it's one.
//
//////////////////////////////////////////////////////////////////////////
int32 GetStepsInCell(int32 iX, int32 iY, int32 iHigh, uint8 uiSlope)
{
	int32	iOutside;

	iOutside = Greater(iX, iY) - PATTERN_SIZE * GUIDE_ACROSS;
	if (iOutside > 2)
	{
		return iOutside / 2;
	}
	if (uiSlope != SLOPE_FLAT)
	{
		return 1;
	}
	return 1 + Lesser(Lesser(iX % GUIDE_ACROSS, iY % GUIDE_ACROSS), iHigh % (2 * GUIDE_HEIGHT_STEPS)) / 2;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a kind goes on past a joint at the low side of a cell, one way
// along the ground.  At the pattern's edge what's beyond isn't known, and
// it's taken to if it goes on the other way.
//
//////////////////////////////////////////////////////////////////////////
bool GoesPastJoint(const SFinePattern* psPattern, uint16 uiKind, int32 x, int32 y, int32 z, int32 iAlongX, int32 iAlongY)
{
	int32	iBack;

	iBack = (x * iAlongX + y * iAlongY > 0) ? -1 : 1;
	return psPattern->auiKinds[GetFineIndex(x + iBack * iAlongX, y + iBack * iAlongY, z)] == uiKind;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a place on a fine cell's face is in a joint between two of the
// pieces its kind is laid in: slabs both ways, and a kerb, one cell wide,
// only across it.  The joints are on the city's lines, so they meet from
// one tile to the next.
//
//////////////////////////////////////////////////////////////////////////
bool IsInJoint(const SFinePattern* psPattern, uint16 uiKind, int32 iX, int32 iY, int32 z, int32 iFace)
{
	int32	iPiece;
	int32	x;
	int32	y;

	iPiece = GetFineKind(uiKind)->uiJoints * GUIDE_ACROSS;
	if (iPiece == 0)
	{
		return false;
	}
	x = iX / GUIDE_ACROSS;
	y = iY / GUIDE_ACROSS;
	return ((iFace != 1) && (iX % iPiece < GUIDE_JOINT_WIDTH) && GoesPastJoint(psPattern, uiKind, x, y, z, 1, 0)) ||
		((iFace != 2) && (iY % iPiece < GUIDE_JOINT_WIDTH) && GoesPastJoint(psPattern, uiKind, x, y, z, 0, 1));
}


//////////////////////////////////////////////////////////////////////////
//
// The pattern's guide: its fine cells each as a block of its kind's
// colour, lit from the upper left, with the joints of what's laid in
// pieces.  Every pixel's line of sight is followed down through the cells
// in whole numbers, so a picture is the same on any machine.  On a slope
// the cells are as much higher as the ground is and there's earth beneath
// them.
//
// pasSeen may be NULL; the kinds seen are added to it.  pcDepths may be too,
// and is made the picture's size.
//
//////////////////////////////////////////////////////////////////////////
void DrawGuide(CColourPicture* pcDest, const SFinePattern* psPattern, uint8 uiTurn, uint8 uiSlope, CArrayTemplate<SSeenKind>* pasSeen, CDepthPicture* pcDepths)
{
	SFinePattern		sTurned;
	const SFineKind*	psKind;
	int32				iTop;
	int32				iPixelX;
	int32				iPixelY;
	int32				iScreenX;
	int32				iScreenY;
	int32				iStep;
	int32				iX;
	int32				iY;
	int32				x;
	int32				y;
	int32				z;
	int32				iLastX;
	int32				iLastY;
	int32				iLastZ;
	int32				iHigh;
	int32				iFace;
	int32				iBright;
	uint16				uiKind;

	TurnPattern(&sTurned, psPattern, uiTurn);
	pcDest->Kill();
	pcDest->Init(PICTURE_WIDTH, GetPictureHeight(uiSlope));
	if (pcDepths != NULL)
	{
		pcDepths->Kill();
		pcDepths->Init(PICTURE_WIDTH, GetPictureHeight(uiSlope));
	}
	iTop = (GetPictureHeight(uiSlope) - PICTURE_HEIGHT) / FINE_HEIGHT + PATTERN_SIZE;
	for (iPixelY = 0; iPixelY < pcDest->GetHeight(); iPixelY++)
	{
		iScreenY = 2 * iPixelY + 1 - 2 * iTop * FINE_HEIGHT;
		for (iPixelX = 0; iPixelX < PICTURE_WIDTH; iPixelX++)
		{
			iScreenX = 2 * iPixelX + 1 - PICTURE_WIDTH;
			iLastX = PATTERN_SIZE * 2;
			iLastY = PATTERN_SIZE * 2;
			iLastZ = PATTERN_SIZE * 2;
			iStep = iTop * GUIDE_HEIGHT_STEPS;
			while (iStep > 0)
			{
				//Half way down the step, so it's never on the edge of a cell.
				iX = 2 * (2 * iScreenY + iScreenX) + 2 * iStep - 1;
				iY = 2 * (2 * iScreenY - iScreenX) + 2 * iStep - 1;
				iHigh = 2 * iStep - 1;
				x = (iX >= 0) ? iX / GUIDE_ACROSS : -1;
				y = (iY >= 0) ? iY / GUIDE_ACROSS : -1;
				if ((x < 0) || (y < 0))
				{
					break;
				}
				uiKind = FK_Air;
				z = iHigh / (2 * GUIDE_HEIGHT_STEPS);
				if ((x < PATTERN_SIZE) && (y < PATTERN_SIZE))
				{
					if (uiSlope != SLOPE_FLAT)
					{
						iHigh = iHigh * 20 - GetFinerRise(uiSlope, iX, iY, PATTERN_SIZE * GUIDE_ACROSS) * 3;
						z = (iHigh >= 0) ? iHigh / (40 * GUIDE_HEIGHT_STEPS) : -1;
					}
					if (z < 0)
					{
						uiKind = FK_Earth;
					}
					else if (z < PATTERN_SIZE)
					{
						uiKind = sTurned.auiKinds[GetFineIndex(x, y, z)];
					}
				}
				if (uiKind != FK_Air)
				{
					iFace = (z != iLastZ) ? 0 : ((x != iLastX) ? 1 : 2);
					iBright = gaiFacePercents[iFace];
					if ((z >= 0) && IsInJoint(&sTurned, uiKind, iX, iY, z, iFace))
					{
						iBright = iBright * GUIDE_JOINT_PERCENT / 100;
					}
					psKind = GetFineKind(uiKind);
					pcDest->Set(iPixelX, iPixelY, Set32BitColour((uint32)(psKind->uiRed * iBright / 100), (uint32)(psKind->uiGreen * iBright / 100), (uint32)(psKind->uiBlue * iBright / 100), (uint32)255));
					if (pasSeen != NULL)
					{
						AddSeen(pasSeen, uiKind, iFace == 0, x, y, Greater(z, 0));
					}
					if (pcDepths != NULL)
					{
						pcDepths->Set(iPixelX, iPixelY, (uint16)((iX + iY) * DEPTH_UNITS / GUIDE_ACROSS + 1));
					}
					break;
				}
				iLastX = x;
				iLastY = y;
				iLastZ = z;
				iStep -= GetStepsInCell(iX, iY, iHigh, uiSlope);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where a kind is in the tile, in the words of someone looking at it: the
// pattern's north is the tile's upper right.
//
//////////////////////////////////////////////////////////////////////////
void DescribePlace(CChars* pszDest, SSeenKind* psSeen)
{
	int32	iWide;
	int32	iDeep;
	int32	iMiddleX;
	int32	iMiddleY;

	iWide = psSeen->sHigh.x - psSeen->sLow.x + 1;
	iDeep = psSeen->sHigh.y - psSeen->sLow.y + 1;
	iMiddleX = psSeen->sHigh.x + psSeen->sLow.x - (PATTERN_SIZE - 1);	//Twice as far from the middle of the tile.
	iMiddleY = psSeen->sHigh.y + psSeen->sLow.y - (PATTERN_SIZE - 1);

	if (psSeen->sLow.z >= 5)
	{
		pszDest->Append(" high up");
	}
	else if ((psSeen->sLow.z >= 2) && (psSeen->sHigh.z - psSeen->sLow.z >= 2))
	{
		pszDest->Append(" standing");
	}

	if ((iWide >= 6) && (iDeep >= 6) && (psSeen->uiTops == 0))
	{
		pszDest->Append(" along both lower edges");
	}
	else if ((iWide >= 6) && (iDeep >= 6))
	{
		pszDest->Append((psSeen->uiPixels >= GUIDE_MOST_PIXELS) ? " over most of the tile" : " in parts of the tile");
	}
	else if (iWide >= 6)
	{
		pszDest->Append((iMiddleY < -2) ? " along the upper right edge" : ((iMiddleY > 2) ? " along the lower left edge" : " from the upper left to the lower right across the middle"));
	}
	else if (iDeep >= 6)
	{
		pszDest->Append((iMiddleX < -2) ? " along the upper left edge" : ((iMiddleX > 2) ? " along the lower right edge" : " from the upper right to the lower left across the middle"));
	}
	else if ((iMiddleX < -2) && (iMiddleY < -2))
	{
		pszDest->Append(" at the back corner");
	}
	else if ((iMiddleX > 2) && (iMiddleY > 2))
	{
		pszDest->Append(" at the front corner");
	}
	else if ((iMiddleX > 2) && (iMiddleY < -2))
	{
		pszDest->Append(" at the right corner");
	}
	else if ((iMiddleX < -2) && (iMiddleY > 2))
	{
		pszDest->Append(" at the left corner");
	}
	else if (iMiddleY < -2)
	{
		pszDest->Append(" by the upper right edge");
	}
	else if (iMiddleY > 2)
	{
		pszDest->Append(" by the lower left edge");
	}
	else if (iMiddleX < -2)
	{
		pszDest->Append(" by the upper left edge");
	}
	else if (iMiddleX > 2)
	{
		pszDest->Append(" by the lower right edge");
	}
	else
	{
		pszDest->Append(" in the middle");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The sentence PixelLab is given with a guide: each kind that can be seen
// and where, the most of it first.
//
//////////////////////////////////////////////////////////////////////////
void DescribeSeen(CChars* pszDest, CArrayTemplate<SSeenKind>* pasSeen, uint8 uiSlope)
{
	SSeenKind*	psSeen;
	SSeenKind*	psMost;
	uint32		uiLess;
	uint16		uiLast;
	size		ui;
	size		uiDone;

	pszDest->Append("isometric pixel art game tile, city of the 1970s' future, lit from the upper left");
	pszDest->Append((uiSlope != SLOPE_FLAT) ? ", on sloping ground: " : ": ");
	uiLess = 0xffffffff;
	uiLast = 0;
	for (uiDone = 0; uiDone < pasSeen->NumElements(); uiDone++)
	{
		//The next in order of how much is seen, and of kind where that's the same.
		psMost = NULL;
		for (ui = 0; ui < pasSeen->NumElements(); ui++)
		{
			psSeen = pasSeen->Get(ui);
			if ((psSeen->uiPixels < uiLess) || ((psSeen->uiPixels == uiLess) && (psSeen->uiKind > uiLast)))
			{
				if ((psMost == NULL) || (psSeen->uiPixels > psMost->uiPixels) || ((psSeen->uiPixels == psMost->uiPixels) && (psSeen->uiKind < psMost->uiKind)))
				{
					psMost = psSeen;
				}
			}
		}
		pszDest->Append((uiDone == 0) ? "" : ", ")->Append(GetFineKind(psMost->uiKind)->szWords);
		DescribePlace(pszDest, psMost);
		uiLess = psMost->uiPixels;
		uiLast = psMost->uiKind;
	}
}

