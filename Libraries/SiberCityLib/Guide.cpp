/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "CityLayout.h"
#include "Facades.h"
#include "Guide.h"


#define CELL_BAR_RAIL		22		//Pixels up a level.
#define GUIDE_FACES			3
#define GUIDE_HEIGHT_STEPS	24		//Steps down the line of sight for each fine cell of height.
#define GUIDE_ACROSS		40		//Of these in a fine cell, x and y go down two each step.
#define GUIDE_JOINT_WIDTH	8		//Of these as well: a pixel's worth.
#define GUIDE_JOINT_PERCENT	66		//The brightness of a joint, of 100 of the piece's.
#define GUIDE_MOST_PIXELS	1000	//Of the 1600 of the tile's ground: a kind with as much is most of the tile.
#define GUIDE_WIRE_PERCENT	50		//The brightness of a fence's wire, of 100 of its rails'.
#define GUIDE_LIT_PERCENT	92		//The least brightness, of 100, of what gives light.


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
// Of 100.  What gives light is nearly as bright whichever way it faces.
//
//////////////////////////////////////////////////////////////////////////
int32 GetBrightness(uint16 uiKind, int32 iFace)
{
	return ((GetFineKind(uiKind)->uiFlags & KIND_LIT) != 0) ? Greater(gaiFacePercents[iFace], GUIDE_LIT_PERCENT) : gaiFacePercents[iFace];
}


//////////////////////////////////////////////////////////////////////////
//
// A kind's colour in a guide, of 100 of its brightness.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 GetGuideColour(uint16 uiKind, int32 iPercent)
{
	const SFineKind*	psKind;

	psKind = GetFineKind(uiKind);
	return Set32BitColour((uint32)(psKind->uiRed * iPercent / 100), (uint32)(psKind->uiGreen * iPercent / 100), (uint32)(psKind->uiBlue * iPercent / 100), (uint32)255);
}


//////////////////////////////////////////////////////////////////////////
//
// A kind's colour on the side of something that faces east or south.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 GetSideColour(uint16 uiKind, ECitySide eSide)
{
	return GetGuideColour(uiKind, GetBrightness(uiKind, (eSide == CS_East) ? 1 : 2));
}


//How a pixel of a fence is.
enum EFencePixel
{
	FP_Hole,
	FP_Wire,
	FP_Rail,
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsFence(uint16 uiKind)
{
	return (uiKind == FK_ChainLinkFence) || (uiKind == FK_SubstationFence) || (uiKind == FK_Railing) || (uiKind == FK_CellBars);
}


//////////////////////////////////////////////////////////////////////////
//
// A fence is thinner than its fine cells: rails, posts and wire on the
// side of them that it goes along, with what's behind seen through it.
//
//////////////////////////////////////////////////////////////////////////
EFencePixel GetFencePixel(const SFinePattern* psPattern, uint16 uiKind, int32 iFace, int32 iX, int32 iY, int32 iHigh)
{
	int32	iAcross;
	int32	iUp;
	size	uiBeside;
	int32	x;
	int32	y;
	int32	z;

	x = iX / GUIDE_ACROSS;
	y = iY / GUIDE_ACROSS;
	z = iHigh / (2 * GUIDE_HEIGHT_STEPS);
	if (iFace == 0)
	{
		return FP_Hole;
	}
	uiBeside = (iFace == 1) ? GetFineIndex(x, (y > 0) ? y - 1 : 1, z) : GetFineIndex((x > 0) ? x - 1 : 1, y, z);
	if (psPattern->auiKinds[uiBeside] != uiKind)
	{
		return FP_Hole;
	}

	iAcross = ((iFace == 1) ? PATTERN_SIZE * GUIDE_ACROSS - 1 - iY : iX) * CELL_HALF_WIDTH / (PATTERN_SIZE * GUIDE_ACROSS);
	iUp = iHigh * FINE_HEIGHT / (2 * GUIDE_HEIGHT_STEPS);
	if (uiKind == FK_CellBars)
	{
		//Two rails across bars that are nearer to each other than a hand.
		return ((iUp == CELL_BAR_RAIL) || (iUp == CELL_BAR_RAIL + 1) || (iAcross % 4 == 0)) ? FP_Rail : ((iAcross % 4 == 1) ? FP_Wire : FP_Hole);
	}
	if ((iAcross % (CELL_HALF_WIDTH / 2) == 0) || ((iUp % FINE_HEIGHT == FINE_HEIGHT - 1) && ((z == PATTERN_SIZE - 1) || (psPattern->auiKinds[GetFineIndex(x, y, z + 1)] != uiKind))))
	{
		return FP_Rail;
	}
	if (uiKind == FK_Railing)
	{
		return (iAcross % 4 == 0) ? FP_Wire : FP_Hole;
	}
	return (((iAcross + iUp) % 4 == 0) || ((iAcross - iUp + PATTERN_SIZE * FINE_HEIGHT) % 4 == 0)) ? FP_Wire : FP_Hole;
}


//The painted sides of a pattern, by the guide's faces.  NULL for one that's not painted, and for its top.
struct SGuideWalls
{
	const SFacade*	apsFacades[GUIDE_FACES];
	const SFacade*	psWall;		//That was last looked for by its kind alone,
	uint16			uiWall;		//and the kind, or air.
	bool			bUpper;		//It's the upper level of a storey, so it has no floor.
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void FindGuideWalls(SGuideWalls* psDest, const SFinePattern* psPattern, CFacades* pcFacades)
{
	uint16	auiKinds[PATTERN_SIZE * PATTERN_SIZE];

	memset(psDest, 0, sizeof(SGuideWalls));
	psDest->uiWall = FK_Air;
	psDest->bUpper = psPattern->auiKinds[GetFineIndex(PATTERN_SIZE / 2, PATTERN_SIZE / 2, 0)] != FK_FloorSlab;
	if ((pcFacades != NULL) && (pcFacades->NumFacades() != 0))
	{
		GetFacadeKinds(psPattern, CS_East, auiKinds);
		psDest->apsFacades[1] = pcFacades->Find(auiKinds);
		GetFacadeKinds(psPattern, CS_South, auiKinds);
		psDest->apsFacades[2] = pcFacades->Find(auiKinds);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A painted colour on one of a kind's sides, darker on the side away from
// the light.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 GetShadedColour(ARGB32 sColour, uint16 uiKind, int32 iFace)
{
	int32	iPercent;

	iPercent = GetBrightness(uiKind, iFace) * 100 / GetBrightness(uiKind, 2);
	return Set32BitColour((uint32)((sColour & 0xff) * iPercent / 100), (uint32)(((sColour >> 8) & 0xff) * iPercent / 100), (uint32)(((sColour >> 16) & 0xff) * iPercent / 100), (uint32)255);
}


//////////////////////////////////////////////////////////////////////////
//
// What the inside of an outside wall is lined with, or the kind itself if
// it's no building's wall.
//
//////////////////////////////////////////////////////////////////////////
uint16 GetLiningKind(uint16 uiKind)
{
	size	ui;

	for (ui = 0; ui < NumBuildingStyles(); ui++)
	{
		if (gasBuildingStyles[ui].uiWall == uiKind)
		{
			return gasBuildingStyles[ui].uiLining;
		}
	}
	return uiKind;
}


//////////////////////////////////////////////////////////////////////////
//
// The painted colour of a place on the side of a wall that faces the room
// it's round.  An outside wall is lined, if it goes up to the top of its
// level as a storey's does.  It's night outside its windows, whether
// they're lit or not.
//
//////////////////////////////////////////////////////////////////////////
bool GetInsideColour(SGuideWalls* psWalls, CFacades* pcFacades, const SFinePattern* psPattern, uint16 uiKind, int32 iFace, int32 iAcross, int32 iDown, int32 x, int32 y, ARGB32* psDest)
{
	uint16	uiInside;

	if (IsLitGlass(uiKind))
	{
		*psDest = GetGuideColour(FK_GlassPane, GetBrightness(FK_GlassPane, iFace));
		return true;
	}
	uiInside = (uiKind == FK_DoorFrame) ? (uint16)FK_InsideDoor : uiKind;
	if (((GetFineKind(uiKind)->uiFlags & KIND_INSIDE) == 0) && (psPattern->auiKinds[GetFineIndex(x, y, PATTERN_SIZE - 1)] != FK_Air))
	{
		uiInside = GetLiningKind(uiKind);
	}
	if (!pcFacades->GetInside(uiInside, psWalls->bUpper, iAcross, iDown, psDest))
	{
		return false;
	}
	*psDest = GetShadedColour(*psDest, uiInside, iFace);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The painted colour of a place on the outside of a pattern or on top of
// anything in it, darker on the side away from the light.  False if it
// isn't painted.
//
//////////////////////////////////////////////////////////////////////////
bool GetPaintedColour(SGuideWalls* psWalls, CFacades* pcFacades, const SFinePattern* psPattern, uint16 uiKind, int32 iFace, int32 iX, int32 iY, int32 iHigh, int32 x, int32 y, int32 z, ARGB32* psDest)
{
	const SFacade*	psFacade;
	int32			iAcross;
	int32			iDown;

	if ((pcFacades == NULL) || (z < 0))
	{
		return false;
	}
	if (iFace == 0)
	{
		iAcross = ((iX - iY) / 4 + PICTURE_WIDTH - 1) / 2;
		iDown = (iX + iY) * GROUND_HEIGHT / (2 * PATTERN_SIZE * GUIDE_ACROSS);
		return pcFacades->GetGround(uiKind, Lesser(Greater(iAcross, 0), GROUND_WIDTH - 1), Lesser(Greater(iDown, 0), GROUND_HEIGHT - 1), psDest);
	}
	iAcross = ((iFace == 1) ? PATTERN_SIZE * GUIDE_ACROSS - 1 - iY : iX) * FACADE_WIDTH / (PATTERN_SIZE * GUIDE_ACROSS);
	iDown = FACADE_HEIGHT - 1 - iHigh * FACADE_HEIGHT / (PATTERN_SIZE * 2 * GUIDE_HEIGHT_STEPS);
	if ((iAcross < 0) || (iAcross >= FACADE_WIDTH) || (iDown < 0) || (iDown >= FACADE_HEIGHT))
	{
		return false;
	}
	if (((iFace == 1) ? x : y) == 0)
	{
		return GetInsideColour(psWalls, pcFacades, psPattern, uiKind, iFace, iAcross, iDown, x, y, psDest);
	}
	if (((iFace == 1) ? x : y) != PATTERN_SIZE - 1)
	{
		return false;
	}
	psFacade = psWalls->apsFacades[iFace];
	if (psFacade == NULL)
	{
		if (uiKind != psWalls->uiWall)
		{
			psWalls->psWall = pcFacades->FindWall(uiKind);
			psWalls->uiWall = uiKind;
		}
		psFacade = psWalls->psWall;
	}
	if (psFacade == NULL)
	{
		return false;
	}
	*psDest = GetShadedColour(pcFacades->GetWallColour(psFacade, iAcross, iDown), uiKind, iFace);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the pattern's levels of fine cells there are up to the
// highest with anything in it.
//
//////////////////////////////////////////////////////////////////////////
int32 GetLevelsUsed(const SFinePattern* psPattern)
{
	int32	x;
	int32	y;
	int32	z;

	for (z = PATTERN_SIZE - 1; z >= 0; z--)
	{
		for (y = 0; y < PATTERN_SIZE; y++)
		{
			for (x = 0; x < PATTERN_SIZE; x++)
			{
				if (psPattern->auiKinds[GetFineIndex(x, y, z)] != FK_Air)
				{
					return z + 1;
				}
			}
		}
	}
	return 0;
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
// and is made the picture's size.  If pcFacades isn't, its painted walls
// and ground are used: the walls that psWalls has, already turned, if the
// pattern is only some of that.
//
//////////////////////////////////////////////////////////////////////////
void DrawGuide(CColourPicture* pcDest, const SFinePattern* psPattern, uint8 uiTurn, uint8 uiSlope, CArrayTemplate<SSeenKind>* pasSeen, CDepthPicture* pcDepths, CFacades* pcFacades, const SFinePattern* psWalls)
{
	SFinePattern		sTurned;
	SGuideWalls			sWalls;
	int32				iTop;
	int32				iSteps;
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
	ARGB32				sColour;
	EFencePixel			eFence;
	uint16				uiKind;

	TurnPattern(&sTurned, psPattern, uiTurn);
	FindGuideWalls(&sWalls, (psWalls != NULL) ? psWalls : &sTurned, pcFacades);
	pcDest->Kill();
	pcDest->Init(PICTURE_WIDTH, GetPictureHeight(uiSlope));
	if (pcDepths != NULL)
	{
		pcDepths->Kill();
		pcDepths->Init(PICTURE_WIDTH, GetPictureHeight(uiSlope));
	}
	iTop = (GetPictureHeight(uiSlope) - PICTURE_HEIGHT) / FINE_HEIGHT + PATTERN_SIZE;
	iSteps = ((uiSlope == SLOPE_FLAT) ? GetLevelsUsed(&sTurned) : iTop) * GUIDE_HEIGHT_STEPS;	//There's only air above.
	for (iPixelY = 0; iPixelY < pcDest->GetHeight(); iPixelY++)
	{
		iScreenY = 2 * iPixelY + 1 - 2 * iTop * FINE_HEIGHT;
		for (iPixelX = 0; iPixelX < PICTURE_WIDTH; iPixelX++)
		{
			iScreenX = 2 * iPixelX + 1 - PICTURE_WIDTH;
			iLastX = PATTERN_SIZE * 2;
			iLastY = PATTERN_SIZE * 2;
			iLastZ = PATTERN_SIZE * 2;
			iStep = iSteps;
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
						iHigh = iHigh / 20;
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
				iFace = (z != iLastZ) ? 0 : ((x != iLastX) ? 1 : 2);
				if ((uiSlope != SLOPE_FLAT) && ((iLastX >= PATTERN_SIZE) || (iLastY >= PATTERN_SIZE)) && (z < PATTERN_SIZE))
				{
					iFace = (x != iLastX) ? 1 : 2;		//Outside it the heights are those of level ground, so they say nothing.
				}
				eFence = FP_Hole;
				if ((z >= 0) && IsFence(uiKind))
				{
					eFence = GetFencePixel(&sTurned, uiKind, iFace, iX, iY, iHigh);
					uiKind = (eFence == FP_Hole) ? FK_Air : uiKind;
				}
				if (uiKind != FK_Air)
				{
					if (eFence != FP_Hole)
					{
						sColour = GetGuideColour(uiKind, (eFence == FP_Rail) ? 100 : GUIDE_WIRE_PERCENT);
					}
					else if (!GetPaintedColour(&sWalls, pcFacades, (psWalls != NULL) ? psWalls : &sTurned, uiKind, iFace, iX, iY, iHigh, x, y, z, &sColour))
					{
						iBright = GetBrightness(uiKind, iFace);
						if ((z >= 0) && IsInJoint(&sTurned, uiKind, iX, iY, z, iFace))
						{
							iBright = iBright * GUIDE_JOINT_PERCENT / 100;
						}
						sColour = GetGuideColour(uiKind, iBright);
					}
					pcDest->Set(iPixelX, iPixelY, sColour);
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

