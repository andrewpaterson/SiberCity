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
#include "BaseLib/Atomic.h"
#include "BaseLib/SpinLock.h"
#include "CityNumbers.h"
#include "Facades.h"
#include "Guide.h"
#include "RoomParts.h"


#define LIFT_GLASS_BEAM		2		//Pixels.
#define LIFT_GLASS_GLINT	37		//And from one to the next.
#define CELL_BAR_RAIL		22		//Pixels up a level.
#define GUIDE_HEIGHT_STEPS	24		//Steps down the line of sight for each fine cell of height.
#define GUIDE_ACROSS		40		//Of these in a fine cell, x and y go down two each step.
#define GUIDE_JOINT_WIDTH	8		//Of these as well: a pixel's worth.
#define GUIDE_JOINT_PERCENT	66		//The brightness of a joint, of 100 of the piece's.
#define GUIDE_MOST_PIXELS	1000	//Of the 1600 of the tile's ground: a kind with as much is most of the tile.
#define CUT_EDGE			9		//GUIDE_ACROSS: how wide the pale edge of a wall that's cut off is.
#define CUT_COLOUR			GetColour(0x0e1519)
#define CUT_EDGE_COLOUR		GetColour(0x7f9894)
#define GLASS_REVEAL		10		//GUIDE_ACROSS: how thick a wall is seen to be round its windows.
#define GUIDE_WIRE_PERCENT	50		//The brightness of a fence's wire, of 100 of its rails'.
#define GUIDE_LIT_PERCENT	92		//The least brightness, of 100, of what gives light.
#define GUIDE_RAMP_PERCENT	84		//The brightness of a dropped kerb's slope, of 100 of what's level.
#define GUIDE_RISE_PARTS	20		//A step of the ground is a fine cell up over the whole tile across: 2 * GUIDE_HEIGHT_STEPS for
#define GUIDE_RISE			3		//PATTERN_SIZE * GUIDE_ACROSS is this many of those parts.
#define PLACE_LONG			6		//Of the tile's 8 fine cells: what's as long goes along it.
#define PLACE_OFF			2		//Twice as many fine cells from the tile's middle as this is to one side of it.
#define PLACE_HIGH			5		//The lowest fine cell of what's high up,
#define PLACE_UP			2		//and of what stands on something, which is as high as well.


//Which of a fine cell's faces is seen.
enum EGuideFace
{
	GF_Top,
	GF_East,	//Towards the lower right.
	GF_South,	//Towards the lower left.

	GF_Max
};


//Pixels over the slope that a flight's steps are on.
#define BANISTER_RAIL		19
#define BANISTER_RAIL_HIGH	4


//Of 100.
static const int32	gaiFacePercents[GF_Max] = {100, 58, 78};


//How a pixel of a fence is.
enum EFencePixel
{
	FP_Hole,
	FP_Wire,
	FP_Rail,
};


//Where a pixel's line of sight is, or stops.
struct SGuideHit
{
	uint16		uiKind;		//Air until it stops.
	EGuideFace	eFace;
	EFencePixel	eFence;		//A hole for what isn't a fence.
	int32		iX;			//GUIDE_ACROSS to a fine cell.
	int32		iY;
	int32		iHigh;		//2 * GUIDE_HEIGHT_STEPS to a fine cell.
	int32		x;			//The fine cell.
	int32		y;
	int32		z;			//Less than 0 in the earth under a slope.
	bool		bReveal;	//It's the side of the hole that a window's in.
};


//The panes that a line of sight has gone through, the nearest first.
struct SSightGlass
{
	int32		iPanes;
	SGlassPixel	asPanes[CS_Max];
};


#define SIGHT_FACE_SHIFT	9		//Above which of a pattern's fine cells it is,
#define SIGHT_FACE_MASK		3
#define SIGHT_CELL_MASK		0x1ff
#define SIGHT_BRIM			0x800	//It's the first in the pattern, less than a pixel under the cell's top.
#define SIGHT_EARTH			0x1000	//It's in the earth under a slope, and in no cell.
#define SIGHT_SLOPES		64		//Every slope that there is, and those of what leans.


//A fine cell that a line of sight goes into.
struct SSightCell
{
	uint16	uiCell;		//And the face that it goes in by.
	uint8	uiStep;		//How many steps up it is there.
};


//The fine cells that each pixel's line of sight goes through in one slope's pictures, from the top down.  They're the same
//whatever's in them, so they're found once.
struct SSightLines
{
	CArrayTemplate<SSightCell>	asCells;
	CArrayTemplate<uint32>		auiPixels;		//The first of each pixel's, and then how many there are.
};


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
// Where the north west and lowest corner of a fine cell is on the screen, from the city's.  Half a pixel is the one above.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetFineScreenPlace(SInt32Vec3 sFine)
{
	SInt32Vec2	sPlace;

	sPlace.Init((sFine.x - sFine.y) * CELL_HALF_WIDTH / PATTERN_SIZE, ((sFine.x + sFine.y) * CELL_HALF_HEIGHT >> PATTERN_SHIFT) - sFine.z * FINE_HEIGHT);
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
static int32 GetFinerRise(uint8 uiSlope, int32 iX, int32 iY, int32 iSize)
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
static void AddSeen(CArrayTemplate<SSeenKind>* pasSeen, uint16 uiKind, bool bTop, int32 x, int32 y, int32 z)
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
// Whether a line of sight is over the pattern's ground there.
//
//////////////////////////////////////////////////////////////////////////
static bool IsInTile(const SGuideHit* psHit) { return (psHit->x < PATTERN_SIZE) && (psHit->y < PATTERN_SIZE); }


//////////////////////////////////////////////////////////////////////////
//
// Whether a kind goes on past a joint at the low side of a cell, one way
// along the ground.  At the pattern's edge what's beyond isn't known, and
// it's taken to if it goes on the other way.
//
//////////////////////////////////////////////////////////////////////////
static bool GoesPastJoint(const SFinePattern* psPattern, uint16 uiKind, int32 x, int32 y, int32 z, int32 iAlongX, int32 iAlongY)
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
static bool IsInJoint(const SFinePattern* psPattern, const SGuideHit* psHit)
{
	int32	iPiece;

	iPiece = GetFineKind(psHit->uiKind)->uiJoints * GUIDE_ACROSS;
	if ((iPiece == 0) || (psHit->z < 0))
	{
		return false;
	}
	return ((psHit->eFace != GF_East) && (psHit->iX % iPiece < GUIDE_JOINT_WIDTH) && GoesPastJoint(psPattern, psHit->uiKind, psHit->x, psHit->y, psHit->z, 1, 0)) ||
		((psHit->eFace != GF_South) && (psHit->iY % iPiece < GUIDE_JOINT_WIDTH) && GoesPastJoint(psPattern, psHit->uiKind, psHit->x, psHit->y, psHit->z, 0, 1));
}


//////////////////////////////////////////////////////////////////////////
//
// Of 100.  What gives light is nearly as bright whichever way it faces.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetBrightness(uint16 uiKind, EGuideFace eFace)
{
	return ((GetFineKind(uiKind)->uiFlags & KIND_LIT) != 0) ? Greater(gaiFacePercents[eFace], GUIDE_LIT_PERCENT) : gaiFacePercents[eFace];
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
	return ScaleColour(Set32BitColour(psKind->uiRed, psKind->uiGreen, psKind->uiBlue), iPercent, 100);
}


//////////////////////////////////////////////////////////////////////////
//
// A kind's colour on the side of something that faces east or south.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 GetSideColour(uint16 uiKind, ECitySide eSide)
{
	return GetGuideColour(uiKind, GetBrightness(uiKind, (eSide == CS_East) ? GF_East : GF_South));
}


//////////////////////////////////////////////////////////////////////////
//
// As CDepthPicture has it.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetHitDepth(const SGuideHit* psHit) { return (psHit->iX + psHit->iY) * DEPTH_UNITS / GUIDE_ACROSS + 1; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsRailing(uint16 uiKind) { return (uiKind == FK_Railing) || (uiKind == FK_LandingRailing); }
static bool IsFence(uint16 uiKind)
{
	return (uiKind == FK_ChainLinkFence) || (uiKind == FK_SubstationFence) || IsRailing(uiKind) || (uiKind == FK_Banister) || (uiKind == FK_CellBars) || (uiKind == FK_LiftGlass);
}


//////////////////////////////////////////////////////////////////////////
//
// How far to the right a place on one of the sides is, out of iWidth across the tile.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetAcross(const SGuideHit* psHit, int32 iWidth)
{
	return ((psHit->eFace == GF_East) ? PATTERN_SIZE * GUIDE_ACROSS - 1 - psHit->iY : psHit->iX) * iWidth / (PATTERN_SIZE * GUIDE_ACROSS);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a railing's fine cell and those over and under it have no more of the railing in their pattern to any side, though they're in a
// corner of it: the railings that they join are both in the next patterns.
//
//////////////////////////////////////////////////////////////////////////
static bool IsFenceCorner(const SFinePattern* psPattern, const SGuideHit* psHit)
{
	int32	z;

	if (!IsRailing(psHit->uiKind) || ((psHit->x != 0) && (psHit->x != PATTERN_SIZE - 1)) || ((psHit->y != 0) && (psHit->y != PATTERN_SIZE - 1)))
	{
		return false;
	}
	for (z = 0; z < PATTERN_SIZE; z++)
	{
		if ((psPattern->auiKinds[GetFineIndex((psHit->x == 0) ? 1 : psHit->x - 1, psHit->y, z)] == psHit->uiKind) || (psPattern->auiKinds[GetFineIndex(psHit->x, (psHit->y == 0) ? 1 : psHit->y - 1, z)] == psHit->uiKind))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The banister of a flight, which goes up to the west or the north by a fine
// cell for each along it, and so in line from one pattern to the next: a
// rail that slopes with it, on a post to every step.
//
//////////////////////////////////////////////////////////////////////////
static EFencePixel GetBanisterPixel(const SFinePattern* psPattern, const SGuideHit* psHit)
{
	int32	iAcross;
	int32	iAlong;
	int32	iOver;
	int32	z;
	bool	bAlong;

	bAlong = false;
	for (z = 0; z < PATTERN_SIZE; z++)
	{
		bAlong = bAlong || (psPattern->auiKinds[(psHit->eFace == GF_East) ? GetFineIndex(psHit->x, (psHit->y > 0) ? psHit->y - 1 : 1, z) : GetFineIndex((psHit->x > 0) ? psHit->x - 1 : 1, psHit->y, z)] == psHit->uiKind);
	}
	if (!bAlong)
	{
		return FP_Hole;
	}
	iAcross = GetAcross(psHit, CELL_HALF_WIDTH);
	iAlong = (psHit->eFace == GF_East) ? iAcross : (CELL_HALF_WIDTH - 1 - iAcross);
	iOver = psHit->iHigh * FINE_HEIGHT / (2 * GUIDE_HEIGHT_STEPS) - PROP_FOOT * FINE_HEIGHT - iAlong * FINE_HEIGHT * PATTERN_SIZE / CELL_HALF_WIDTH;
	iOver = (iOver + 2 * PATTERN_SIZE * FINE_HEIGHT) % (PATTERN_SIZE * FINE_HEIGHT);
	if (iOver >= PATTERN_SIZE * FINE_HEIGHT - FINE_HEIGHT)
	{
		iOver -= PATTERN_SIZE * FINE_HEIGHT;	//Under the slope, by a step's edge.
	}
	if ((iOver >= BANISTER_RAIL) && (iOver < BANISTER_RAIL + BANISTER_RAIL_HIGH))
	{
		return FP_Rail;
	}
	return ((iOver < BANISTER_RAIL) && (iAlong % (CELL_HALF_WIDTH / PATTERN_SIZE) == 2)) ? FP_Wire : FP_Hole;
}


//////////////////////////////////////////////////////////////////////////
//
// A fence is thinner than its fine cells: rails, posts and wire on the
// side of them that it goes along, with what's behind seen through it.
//
//////////////////////////////////////////////////////////////////////////
static EFencePixel GetFencePixel(const SFinePattern* psPattern, const SGuideHit* psHit)
{
	int32	iAcross;
	int32	iUp;
	size	uiBeside;

	if (psHit->eFace == GF_Top)
	{
		return FP_Hole;
	}
	if (psHit->uiKind == FK_Banister)
	{
		return GetBanisterPixel(psPattern, psHit);
	}
	uiBeside = (psHit->eFace == GF_East) ? GetFineIndex(psHit->x, (psHit->y > 0) ? psHit->y - 1 : 1, psHit->z) : GetFineIndex((psHit->x > 0) ? psHit->x - 1 : 1, psHit->y, psHit->z);
	if ((psPattern->auiKinds[uiBeside] != psHit->uiKind) && !IsFenceCorner(psPattern, psHit))
	{
		return FP_Hole;
	}

	iAcross = GetAcross(psHit, CELL_HALF_WIDTH);
	iUp = psHit->iHigh * FINE_HEIGHT / (2 * GUIDE_HEIGHT_STEPS);
	if (psHit->uiKind == FK_CellBars)
	{
		//Two rails across bars that are nearer to each other than a hand.
		return ((iUp == CELL_BAR_RAIL) || (iUp == CELL_BAR_RAIL + 1) || (iAcross % 4 == 0)) ? FP_Rail : ((iAcross % 4 == 1) ? FP_Wire : FP_Hole);
	}
	if (psHit->uiKind == FK_LiftGlass)
	{
		//Clear, but for its frame and what glints in it.
		return ((iAcross == 0) || (iAcross == CELL_HALF_WIDTH - 1) || (iUp < LIFT_GLASS_BEAM)) ? FP_Rail : (((iAcross + iUp) % LIFT_GLASS_GLINT == 0) ? FP_Wire : FP_Hole);
	}
	if ((iAcross % (CELL_HALF_WIDTH / 2) == 0) || ((iUp % FINE_HEIGHT == FINE_HEIGHT - 1) && ((psHit->z == PATTERN_SIZE - 1) || (psPattern->auiKinds[GetFineIndex(psHit->x, psHit->y, psHit->z + 1)] != psHit->uiKind))))
	{
		return FP_Rail;
	}
	if (IsRailing(psHit->uiKind))
	{
		return (iAcross % 4 == 0) ? FP_Wire : FP_Hole;
	}
	return (((iAcross + iUp) % 4 == 0) || ((iAcross - iUp + PATTERN_SIZE * FINE_HEIGHT) % 4 == 0)) ? FP_Wire : FP_Hole;
}


//The painted sides of a pattern, by the guide's faces.  NULL for one that's not painted, and for its top.
struct SGuideWalls
{
	const SFacade*		apsFacades[GF_Max];
	const SFacade*		apsFar[GF_Max];			//Those of the walls that the same face of is seen from inside, as they are from outside,
	uint16				auiLinings[GF_Max];		//and what they're lined with, or air.
	SGlazing			asGlazing[CS_Max];		//Where they're seen through, those on the far sides from inside, if they are.
	bool				abSolid[CS_Max];		//They're an outside wall that isn't anywhere.
	const SFacadeLook*	psLook;		//How they are.
	const SFacade*		psWall;		//That was last looked for by its kind alone,
	uint16				uiWall;		//and the kind, or air.
	bool				bUpper;		//It's the upper level of a storey, so it has no floor.
	SPaintedFrom		sPainted;	//What the last pixel was, if it was painted.
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SPaintedFrom::Init(void)
{
	psWall = NULL;
	uiInside = FK_Air;
	bGround = false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of a glazed tooth's sides is closed, under its top.
//
//////////////////////////////////////////////////////////////////////////
static bool IsRoofEnd(const SFinePattern* psPattern, ECitySide eSide)
{
	int32	x;
	int32	y;

	GetSidePlace(eSide, PATTERN_SIZE / 2, 0, &x, &y);
	return psPattern->auiKinds[GetFineIndex(x, y, ROOF_GLASS_Z)] != FK_Air;
}


//////////////////////////////////////////////////////////////////////////
//
// What the inside of an outside wall is lined with, or the kind itself if
// it's no building's wall.
//
//////////////////////////////////////////////////////////////////////////
static uint16 GetLiningKind(uint16 uiKind)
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
// What a wall's lined with, from a side's fine cells as GetFacadeKinds has them, or air if there's no wall among them.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindLining(const uint16* puiKinds)
{
	uint16	uiLining;
	int32	i;

	for (i = 0; i < PATTERN_SIZE * PATTERN_SIZE; i++)
	{
		uiLining = GetLiningKind(puiKinds[i]);
		if (uiLining != puiKinds[i])
		{
			return uiLining;
		}
	}
	return FK_Air;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void FindGuideWalls(SGuideWalls* psDest, const SFinePattern* psPattern, CFacades* pcFacades, const SFacadeLook* psLook)
{
	uint16			auiKinds[PATTERN_SIZE * PATTERN_SIZE];
	bool			bRoof;
	int32			iSide;

	bRoof = false;
	memset(psDest, 0, sizeof(SGuideWalls));
	psDest->sPainted.Init();
	psDest->psLook = psLook;
	psDest->uiWall = FK_Air;
	psDest->bUpper = psPattern->auiKinds[GetFineIndex(PATTERN_SIZE / 2, PATTERN_SIZE / 2, 0)] != FK_FloorSlab;
	if ((pcFacades != NULL) && (pcFacades->NumFacades() != 0))
	{
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			GetFacadeKinds(psPattern, (ECitySide)iSide, auiKinds);
			psDest->abSolid[iSide] = !pcFacades->GetGlazing(&psDest->asGlazing[iSide], auiKinds) && HasOutsideWall(psPattern, (ECitySide)iSide);
			bRoof = bRoof || (psDest->asGlazing[iSide].eGlazing == GZ_Roof);
			if (IsSeenSide(iSide))
			{
				psDest->apsFacades[(iSide == CS_East) ? GF_East : GF_South] = pcFacades->Find(auiKinds);
			}
			else
			{
				psDest->apsFar[(iSide == CS_West) ? GF_East : GF_South] = pcFacades->Find(auiKinds);
				psDest->auiLinings[(iSide == CS_West) ? GF_East : GF_South] = FindLining(auiKinds);
			}
		}
		for (iSide = 0; bRoof && (iSide < CS_Max); iSide++)
		{
			//A tooth that goes on into the next cell has the edge of its top there, and no end.
			psDest->abSolid[iSide] = psDest->abSolid[iSide] && IsRoofEnd(psPattern, (ECitySide)iSide);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A painted colour on one of a kind's sides, darker on the side away from
// the light.
//
//////////////////////////////////////////////////////////////////////////
static ARGB32 GetShadedColour(ARGB32 sColour, uint16 uiKind, EGuideFace eFace)
{
	return ScaleColour(sColour, GetBrightness(uiKind, eFace) * 100 / GetBrightness(uiKind, GF_South), 100);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's in the upper half of its storey's picture.  A lift's shaft has no floor to go by, but its door starts over the lower one's.
//
//////////////////////////////////////////////////////////////////////////
static bool IsUpperHalf(const SGuideWalls* psWalls, const SFinePattern* psPattern, const SGuideHit* psHit)
{
	switch (psHit->uiKind)
	{
	case FK_LiftCallPanel:	return false;
	case FK_LiftDoor:		return psPattern->auiKinds[GetFineIndex(psHit->x, psHit->y, 0)] == FK_LiftDoor;
	default:				return psWalls->bUpper;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's fixed to the outside of a wall, though it's in the wall's fine cells: from inside there's only the wall.
//
//////////////////////////////////////////////////////////////////////////
static bool IsOnlyOutside(uint16 uiKind)
{
	return (uiKind == FK_FluorescentTube) || (uiKind == FK_SteamPipe) || (uiKind == FK_CableBundle) || (uiKind == FK_JunctionBox) || (uiKind == FK_KeypadLock);
}


//////////////////////////////////////////////////////////////////////////
//
// The painted colour of a place on the side of a wall that faces the room
// it's round.  An outside wall is lined, if it goes up to the top of its
// level as a storey's does, and a door, a shutter or a fan in it is as it is from outside.  Glass that isn't of a wall that's seen through
// is as it is with no light behind it.
//
//////////////////////////////////////////////////////////////////////////
static bool GetInsideColour(SGuideWalls* psWalls, CFacades* pcFacades, const SFinePattern* psPattern, const SGuideHit* psHit, int32 iAcross, int32 iDown, ARGB32* psDest)
{
	uint16	uiInside;

	if (IsLitGlass(psHit->uiKind))
	{
		*psDest = GetGuideColour(FK_GlassPane, GetBrightness(FK_GlassPane, psHit->eFace));
		return true;
	}
	uiInside = (psHit->uiKind == FK_DoorFrame) ? (uint16)FK_InsideDoor : psHit->uiKind;
	if (((GetFineKind(psHit->uiKind)->uiFlags & KIND_INSIDE) == 0) && (psPattern->auiKinds[GetFineIndex(psHit->x, psHit->y, PATTERN_SIZE - 1)] != FK_Air))
	{
		uiInside = GetLiningKind(psHit->uiKind);
	}
	if (IsOnlyOutside(psHit->uiKind) && (psWalls->auiLinings[psHit->eFace] != FK_Air))
	{
		uiInside = psWalls->auiLinings[psHit->eFace];
	}
	if (pcFacades->GetInside(uiInside, IsUpperHalf(psWalls, psPattern, psHit), iAcross, iDown, psDest))
	{
		psWalls->sPainted.uiInside = uiInside;
		*psDest = GetShadedColour(*psDest, uiInside, psHit->eFace);
		return true;
	}
	if (psWalls->apsFar[psHit->eFace] != NULL)
	{
		psWalls->sPainted.psWall = psWalls->apsFar[psHit->eFace];
		*psDest = GetShadedColour(pcFacades->GetWallColour(psWalls->apsFar[psHit->eFace], FACADE_WIDTH - 1 - iAcross, iDown, psWalls->psLook), psHit->uiKind, psHit->eFace);
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How far to move a place on a shack's stepped roof along the line of sight to where it'd be on an even slope, so that its ribs are drawn straight.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetShackSlopeMove(const SFinePattern* psPattern, const SGuideHit* psHit)
{
	int32	aiTops[2];		//Over its two steps, from the north or the west.
	int32	iDown;			//1 if it goes up to the south or the east, or else -1.
	int32	iAlong;
	int32	iOver;
	int32	i;
	int32	z;

	for (i = 0; i < 2; i++)
	{
		aiTops[i] = 0;
		for (z = 0; z < PATTERN_SIZE; z++)
		{
			if (psPattern->auiKinds[(psHit->uiKind == FK_ShackRoofAcross) ? GetFineIndex(i * SHACK_ROOF_RUN, 0, z) : GetFineIndex(0, i * SHACK_ROOF_RUN, z)] == psHit->uiKind)
			{
				aiTops[i] = z + 1;
			}
		}
	}
	iDown = (aiTops[1] > aiTops[0]) ? 1 : -1;
	iAlong = ((psHit->uiKind == FK_ShackRoofAcross) ? psHit->iX : psHit->iY) - SHACK_ROOF_RUN * GUIDE_ACROSS / 2;		//From the middle of the first.
	iOver = psHit->iHigh - 2 * GUIDE_HEIGHT_STEPS * (aiTops[0] * SHACK_ROOF_RUN * GUIDE_ACROSS + iDown * iAlong) / (SHACK_ROOF_RUN * GUIDE_ACROSS);
	return -iOver * SHACK_ROOF_RUN * GUIDE_ACROSS / (SHACK_ROOF_RUN * GUIDE_ACROSS - iDown * 2 * GUIDE_HEIGHT_STEPS);
}


//////////////////////////////////////////////////////////////////////////
//
// The painted colour of a place on the outside of a pattern or on top of
// anything in it, darker on the side away from the light.  The sides of a
// shack's steps are some of its sloping sheets.  False if it isn't painted.
//
//////////////////////////////////////////////////////////////////////////
static bool GetPaintedColour(SGuideWalls* psWalls, CFacades* pcFacades, const SFinePattern* psPattern, const SGuideHit* psHit, ARGB32* psDest)
{
	const SFacade*	psFacade;
	int32			iAcross;
	int32			iDown;
	int32			iIn;		//Fine cells in from the side away from who's looking.
	int32			iX;
	int32			iY;

	if ((pcFacades == NULL) || (psHit->z < 0))
	{
		return false;
	}
	if ((psHit->eFace == GF_Top) || IsShackRoof(psHit->uiKind))
	{
		iX = psHit->iX;
		iY = psHit->iY;
		if (IsShackRoof(psHit->uiKind))
		{
			iX += GetShackSlopeMove(psPattern, psHit);
			iY += iX - psHit->iX;
		}
		if (IsIndoorTread(psHit->uiKind) && (psPattern->auiKinds[GetFineIndex(PATTERN_SIZE / 2, psHit->y, psHit->z)] != psHit->uiKind))
		{
			iX = psHit->iY;		//It's painted as a step that goes along x, and this one goes along y.
			iY = psHit->iX;
		}
		iAcross = ((iX - iY) / 4 + PICTURE_WIDTH - 1) / 2;
		iDown = (iX + iY) * GROUND_HEIGHT / (2 * PATTERN_SIZE * GUIDE_ACROSS);
		psWalls->sPainted.bGround = pcFacades->GetGround(psHit->uiKind, Lesser(Greater(iAcross, 0), GROUND_WIDTH - 1), Lesser(Greater(iDown, 0), GROUND_HEIGHT - 1), psWalls->psLook, psDest);
		return psWalls->sPainted.bGround;
	}
	iAcross = GetAcross(psHit, FACADE_WIDTH);
	iDown = FACADE_HEIGHT - 1 - psHit->iHigh * FACADE_HEIGHT / (PATTERN_SIZE * 2 * GUIDE_HEIGHT_STEPS);
	if ((iAcross < 0) || (iAcross >= FACADE_WIDTH) || (iDown < 0) || (iDown >= FACADE_HEIGHT))
	{
		return false;
	}
	iIn = (psHit->eFace == GF_East) ? psHit->x : psHit->y;
	if ((iIn == 0) && GetInsideColour(psWalls, pcFacades, psPattern, psHit, iAcross, iDown, psDest))
	{
		return true;
	}
	if (iIn != PATTERN_SIZE - 1)
	{
		psFacade = pcFacades->FindPlain(psHit->uiKind);
	}
	else
	{
		psFacade = psWalls->apsFacades[psHit->eFace];
	}
	if ((psFacade == NULL) && (iIn == PATTERN_SIZE - 1))
	{
		if (psHit->uiKind != psWalls->uiWall)
		{
			psWalls->psWall = pcFacades->FindWall(psHit->uiKind);
			psWalls->uiWall = psHit->uiKind;
		}
		psFacade = psWalls->psWall;
	}
	if (psFacade == NULL)
	{
		if ((iIn != PATTERN_SIZE - 1) || !pcFacades->GetInside(psHit->uiKind, IsUpperHalf(psWalls, psPattern, psHit), iAcross, iDown, psDest))
		{
			return false;
		}
		psWalls->sPainted.uiInside = psHit->uiKind;
		*psDest = GetShadedColour(*psDest, psHit->uiKind, psHit->eFace);		//A lift's door, or the end of a wall between rooms.
		return true;
	}
	psWalls->sPainted.psWall = psFacade;
	*psDest = GetShadedColour(pcFacades->GetWallColour(psFacade, iAcross, iDown, psWalls->psLook), psHit->uiKind, psHit->eFace);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Half way down a step, so it's never on the edge of a cell.  False if it's past the pattern.  The pixel's place is in half
// pixels from the tile's northern corner, at the ground.
//
//////////////////////////////////////////////////////////////////////////
static bool SetHitStep(SGuideHit* psHit, uint8 uiSlope, int32 iScreenX, int32 iScreenY, int32 iStep)
{
	psHit->iX = 2 * (2 * iScreenY + iScreenX) + 2 * iStep - 1;
	psHit->iY = 2 * (2 * iScreenY - iScreenX) + 2 * iStep - 1;
	psHit->iHigh = 2 * iStep - 1;
	if ((psHit->iX < 0) || (psHit->iY < 0))
	{
		return false;
	}
	psHit->x = psHit->iX / GUIDE_ACROSS;
	psHit->y = psHit->iY / GUIDE_ACROSS;
	psHit->z = psHit->iHigh / (2 * GUIDE_HEIGHT_STEPS);
	if ((uiSlope != SLOPE_FLAT) && IsInTile(psHit))
	{
		psHit->iHigh = psHit->iHigh * GUIDE_RISE_PARTS - GetFinerRise(uiSlope, psHit->iX, psHit->iY, PATTERN_SIZE * GUIDE_ACROSS) * GUIDE_RISE;
		psHit->z = (psHit->iHigh >= 0) ? psHit->iHigh / (2 * GUIDE_HEIGHT_STEPS * GUIDE_RISE_PARTS) : -1;
		psHit->iHigh = psHit->iHigh / GUIDE_RISE_PARTS;
		if ((psHit->z < 0) && ((uiSlope & LEAN_DOWN) != 0))
		{
			psHit->z = 0;
			psHit->iHigh = 0;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The cells of one pixel's line of sight: each once, however many steps it's in it for.
//
//////////////////////////////////////////////////////////////////////////
static void AddSightLine(CArrayTemplate<SSightCell>* pasCells, uint8 uiSlope, int32 iScreenX, int32 iScreenY, int32 iSteps)
{
	SSightCell	sCell;
	SGuideHit	sHit;
	SGuideHit	sLast;
	EGuideFace	eFace;
	bool		bFirst;		//It wasn't over the tile before this.
	bool		bBrim;
	int32		iStep;

	sLast.x = PATTERN_SIZE * 2;
	sLast.y = PATTERN_SIZE * 2;
	sLast.z = PATTERN_SIZE * 2;
	for (iStep = iSteps; (iStep > 0) && SetHitStep(&sHit, uiSlope, iScreenX, iScreenY, iStep); iStep--)
	{
		if (IsInTile(&sHit) && (sHit.z < PATTERN_SIZE) && ((sHit.x != sLast.x) || (sHit.y != sLast.y) || (sHit.z != sLast.z)))
		{
			//Outside it the heights are those of level ground, so on a slope they say nothing.
			bFirst = (uiSlope != SLOPE_FLAT) && !IsInTile(&sLast);
			eFace = ((sHit.z != sLast.z) && !bFirst) ? GF_Top : ((sHit.x != sLast.x) ? GF_East : GF_South);
			bBrim = bFirst && (sHit.iHigh % (2 * GUIDE_HEIGHT_STEPS) >= 2 * GUIDE_HEIGHT_STEPS - 2 * GUIDE_HEIGHT_STEPS / FINE_HEIGHT);
			sCell.uiCell = (uint16)(((sHit.z < 0) ? SIGHT_EARTH : (GetFineIndex(sHit.x, sHit.y, sHit.z) | (bBrim ? SIGHT_BRIM : 0))) | ((size)eFace << SIGHT_FACE_SHIFT));
			sCell.uiStep = (uint8)iStep;
			if ((sHit.z >= 0) || ((uiSlope & LEAN_OVER) == 0))
			{
				pasCells->Add(&sCell);
			}
		}
		sLast = sHit;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the fine cells' heights a slope's pictures are drawn down from.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetGuideTop(uint8 uiSlope) { return (GetPictureHeight(uiSlope) - PICTURE_HEIGHT) / FINE_HEIGHT + PATTERN_SIZE; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 GetSightPlace(uint8 uiSlope, int32 x, int32 y) { return SInt32Vec2(2 * x + 1 - PICTURE_WIDTH, 2 * y + 1 - 2 * GetGuideTop(uiSlope) * FINE_HEIGHT); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSightLines(SSightLines* psDest, uint8 uiSlope)
{
	SInt32Vec2	sPlace;
	int32		x;
	int32		y;

	psDest->asCells.Init();
	psDest->auiPixels.Init();
	for (y = 0; y < GetPictureHeight(uiSlope); y++)
	{
		for (x = 0; x < PICTURE_WIDTH; x++)
		{
			*psDest->auiPixels.Add() = (uint32)psDest->asCells.NumElements();
			sPlace = GetSightPlace(uiSlope, x, y);
			AddSightLine(&psDest->asCells, uiSlope, sPlace.x, sPlace.y, GetGuideTop(uiSlope) * GUIDE_HEIGHT_STEPS);
		}
	}
	*psDest->auiPixels.Add() = (uint32)psDest->asCells.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// A slope's, made by the first thread that asks for them and kept until the program ends.
//
//////////////////////////////////////////////////////////////////////////
static const SSightLines* GetSightLines(uint8 uiSlope)
{
	static SSightLines	asLines[SIGHT_SLOPES];
	static int32		aiMade[SIGHT_SLOPES];
	static CSpinLock	cLock;

	if (AtomicLoad(&aiMade[uiSlope]) == 0)
	{
		cLock.Lock();
		if (AtomicLoad(&aiMade[uiSlope]) == 0)
		{
			MakeSightLines(&asLines[uiSlope], uiSlope);
			AtomicStore(&aiMade[uiSlope], 1);
		}
		cLock.Unlock();
	}
	return &asLines[uiSlope];
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a line of sight ends in a dropped kerb's cell, which is only filled up to its slope: what's gone over that comes down on it,
// there or in the next.
//
//////////////////////////////////////////////////////////////////////////
static bool IsHitInRamp(SGuideHit* psHit, const SFinePattern* psPattern, uint8 uiSlope, const SSightCell* psCell, SInt32Vec2 sPlace, bool* pbOverRamp)
{
	int32	iStep;
	size	uiCell;

	uiCell = psCell->uiCell & SIGHT_CELL_MASK;
	for (iStep = psCell->uiStep; (iStep > 0) && SetHitStep(psHit, uiSlope, sPlace.x, sPlace.y, iStep); iStep--)
	{
		if ((psHit->z < 0) || !IsInTile(psHit) || (GetFineIndex(psHit->x, psHit->y, psHit->z) != uiCell))
		{
			return false;
		}
		if (psHit->iHigh % (2 * GUIDE_HEIGHT_STEPS) < GetRampRise(psPattern, 0, psHit->iX, psHit->iY, psHit->z, GUIDE_ACROSS, 2 * GUIDE_HEIGHT_STEPS))
		{
			psHit->eFace = *pbOverRamp ? GF_Top : psHit->eFace;
			return true;
		}
		*pbOverRamp = true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How far a place is into one of a pattern's walls, in GUIDE_ACROSS, from its outside, or its inside if it's on a far side, as that's what's seen of it.
// Which pixel of the wall it's behind is as it's seen from outside.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetIntoWall(const SGuideHit* psHit, ECitySide eSide, int32* piAcross, int32* piDown)
{
	int32	iPast;
	int32	iAlong;
	int32	iIn;

	iPast = PATTERN_SIZE * GUIDE_ACROSS - 1;
	iAlong = ((eSide == CS_East) || (eSide == CS_West)) ? psHit->iY : psHit->iX;
	iIn = ((eSide == CS_East) || (eSide == CS_West)) ? psHit->iX : psHit->iY;
	*piAcross = (((eSide == CS_East) || (eSide == CS_North)) ? (iPast - iAlong) : iAlong) * FACADE_WIDTH / (iPast + 1);
	*piDown = FACADE_HEIGHT - 1 - psHit->iHigh * FACADE_HEIGHT / (PATTERN_SIZE * 2 * GUIDE_HEIGHT_STEPS);
	return !IsSeenSide(eSide) ? (GUIDE_ACROSS - 1 - iIn) : (iPast - iIn);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsInWall(const SGuideHit* psHit, ECitySide eSide)
{
	return (((eSide == CS_East) || (eSide == CS_West)) ? psHit->x : psHit->y) == (!IsSeenSide(eSide) ? 0 : (PATTERN_SIZE - 1));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void AddPane(SSightGlass* psGlass, const SGuideHit* psHit, ECitySide eSide, const SGlazing* psGlazing, int32 iAcross, int32 iDown)
{
	SGlassPixel*	psPane;

	if ((psGlass != NULL) && (psGlass->iPanes < CS_Max))
	{
		psPane = &psGlass->asPanes[psGlass->iPanes];
		psPane->uiSide = (uint8)eSide;
		psPane->uiAcross = (uint8)iAcross;
		psPane->uiDown = (uint8)(iDown + psGlazing->uiFirst);
		psPane->uiDepth = (uint16)GetHitDepth(psHit);
		psGlass->iPanes++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a line of sight ends in a cell of a wall that has windows, once it has gone into it: it goes in through the glass, and
// then there's nothing in the wall but the sides of the hole, which are thinner than its cells.  What it goes through is added
// to psGlass.  From inside, a wall was painted with its glass where its cells are.
//
//////////////////////////////////////////////////////////////////////////
static bool IsHitInWindow(SGuideHit* psHit, const SGuideWalls* psWalls, uint8 uiSlope, const SSightCell* psCell, SInt32Vec2 sPlace, SSightGlass* psGlass)
{
	const SGlazing*	psGlazing;
	EGuideFace		eInto;
	size			uiCell;
	int32			iAcross;
	int32			iDown;
	int32			iInto;
	int32			iStep;
	int32			iSide;
	bool			bGlass;

	uiCell = psCell->uiCell & SIGHT_CELL_MASK;
	eInto = psHit->eFace;
	for (iStep = psCell->uiStep; (iStep > 0) && SetHitStep(psHit, uiSlope, sPlace.x, sPlace.y, iStep); iStep--)
	{
		if ((psHit->z < 0) || (GetFineIndex(psHit->x, psHit->y, psHit->z) != uiCell))
		{
			return false;
		}
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			psGlazing = &psWalls->asGlazing[iSide];
			if ((psGlazing->uiBoxes == 0) || !IsInWall(psHit, (ECitySide)iSide))
			{
				continue;
			}
			iInto = GetIntoWall(psHit, (ECitySide)iSide, &iAcross, &iDown);
			bGlass = !IsSeenSide(iSide) ? (GetFineKind(psHit->uiKind)->eClass == FC_Glass) : psGlazing->IsGlass(iAcross, iDown);
			if ((iStep == psCell->uiStep) && (eInto == (((iSide == CS_East) || (iSide == CS_West)) ? GF_East : GF_South)))
			{
				if (!bGlass)
				{
					return true;
				}
				AddPane(psGlass, psHit, (ECitySide)iSide, psGlazing, iAcross, iDown);
			}
			else if (!bGlass && (iInto < GLASS_REVEAL))
			{
				psHit->bReveal = true;
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a cell is some of a wall that has windows, and not of one that hasn't as well, and what goes into it isn't on the top of one that's been
// cut off.
//
//////////////////////////////////////////////////////////////////////////
static bool IsInWindowWall(const SGuideHit* psHit, const SGuideWalls* psWalls, const SFinePattern* psPattern, ERoomPart ePart)
{
	bool	bWindows;
	int32	iSide;

	bWindows = false;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if (IsInWall(psHit, (ECitySide)iSide))
		{
			if (psWalls->abSolid[iSide])
			{
				return false;
			}
			bWindows = bWindows || (psWalls->asGlazing[iSide].uiBoxes != 0);
		}
	}
	if (!bWindows)
	{
		return false;
	}
	if (psHit->eFace != GF_Top)
	{
		return true;
	}
	return (psHit->z == PATTERN_SIZE - 1) ? !IsFarPart(ePart) : (psPattern->auiKinds[GetFineIndex(psHit->x, psHit->y, psHit->z + 1)] != FK_Air);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a line of sight ends in a cell that it goes into, and as what.  A hole in a fence is as if nothing was there: on a
// slope it's looked for at each step in the cell, as its tops aren't level.
//
//////////////////////////////////////////////////////////////////////////
static bool IsHitInCell(SGuideHit* psHit, const SFinePattern* psPattern, const SGuideWalls* psWalls, ERoomPart ePart, uint8 uiSlope, const SSightCell* psCell, SInt32Vec2 sPlace, bool* pbOverRamp, SSightGlass* psGlass)
{
	int32	iStep;
	size	uiCell;

	uiCell = psCell->uiCell & SIGHT_CELL_MASK;
	psHit->uiKind = ((psCell->uiCell & SIGHT_EARTH) != 0) ? (uint16)FK_Earth : psPattern->auiKinds[uiCell];
	if (psHit->uiKind == FK_Air)
	{
		*pbOverRamp = false;
		return false;
	}
	SetHitStep(psHit, uiSlope, sPlace.x, sPlace.y, psCell->uiStep);
	psHit->eFence = FP_Hole;
	psHit->bReveal = false;
	psHit->eFace = (EGuideFace)((psCell->uiCell >> SIGHT_FACE_SHIFT) & SIGHT_FACE_MASK);
	if (((psCell->uiCell & SIGHT_BRIM) != 0) && ((psHit->z == PATTERN_SIZE - 1) ? (GetFineKind(psHit->uiKind)->eClass == FC_Road) : (psPattern->auiKinds[GetFineIndex(psHit->x, psHit->y, psHit->z + 1)] == FK_Air)))
	{
		psHit->eFace = GF_Top;		//Less than a pixel of its side, that would be a dotted line between it and the next.
	}
	if (psHit->uiKind == FK_DroppedKerb)
	{
		return IsHitInRamp(psHit, psPattern, uiSlope, psCell, sPlace, pbOverRamp);
	}
	*pbOverRamp = false;
	if ((psHit->z >= 0) && IsInWindowWall(psHit, psWalls, psPattern, ePart))
	{
		return IsHitInWindow(psHit, psWalls, uiSlope, psCell, sPlace, psGlass);
	}
	if ((psHit->z < 0) || !IsFence(psHit->uiKind))
	{
		return true;
	}
	psHit->eFence = GetFencePixel(psPattern, psHit);
	for (iStep = psCell->uiStep - 1; (uiSlope != SLOPE_FLAT) && (psHit->eFence == FP_Hole) && (iStep > 0); iStep--)
	{
		if (!SetHitStep(psHit, uiSlope, sPlace.x, sPlace.y, iStep) || (psHit->z < 0) || (GetFineIndex(psHit->x, psHit->y, psHit->z) != uiCell))
		{
			return false;
		}
		psHit->eFace = GF_South;
		psHit->eFence = GetFencePixel(psPattern, psHit);
	}
	return psHit->eFence != FP_Hole;
}


//////////////////////////////////////////////////////////////////////////
//
// The first thing that a pixel shows that isn't air, glass or a hole in a fence.  False if there's none.  psGlass is what glass it's seen
// through, and may be NULL.
//
//////////////////////////////////////////////////////////////////////////
static bool FindGuideHit(SGuideHit* psHit, const SFinePattern* psPattern, const SGuideWalls* psWalls, ERoomPart ePart, uint8 uiSlope, int32 x, int32 y, SSightGlass* psGlass)
{
	const SSightCell*	psCell;
	const SSightCell*	psEnd;
	const SSightLines*	psLines;
	const uint32*		puiPixel;
	SInt32Vec2			sPlace;
	bool				bOverRamp;

	bOverRamp = false;
	psLines = GetSightLines(uiSlope);
	sPlace = GetSightPlace(uiSlope, x, y);
	puiPixel = psLines->auiPixels.GetData() + (size)y * PICTURE_WIDTH + x;
	psEnd = psLines->asCells.GetData() + puiPixel[1];
	for (psCell = psLines->asCells.GetData() + puiPixel[0]; psCell < psEnd; psCell++)
	{
		if (IsHitInCell(psHit, psPattern, psWalls, ePart, uiSlope, psCell, sPlace, &bOverRamp, psGlass))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a wall's been cut off there: it goes on up in the whole of the pattern and not in the part that's drawn, or that's the far
// walls and it's their top.
//
//////////////////////////////////////////////////////////////////////////
static bool IsCutOff(const SFinePattern* psPattern, const SFinePattern* psWhole, ERoomPart ePart, int32 x, int32 y, int32 z)
{
	if ((x < 0) || (y < 0) || (x >= PATTERN_SIZE) || (y >= PATTERN_SIZE) || (psPattern->auiKinds[GetFineIndex(x, y, z)] == FK_Air) || IsIndoorStair(psPattern->auiKinds[GetFineIndex(x, y, z)]))
	{
		return false;
	}
	if (z == PATTERN_SIZE - 1)
	{
		return IsFarPart(ePart);
	}
	return (psWhole->auiKinds[GetFineIndex(x, y, z + 1)] != FK_Air) && (psPattern->auiKinds[GetFineIndex(x, y, z + 1)] == FK_Air);
}


//////////////////////////////////////////////////////////////////////////
//
// The top of a wall that's been cut off: the same whatever it's made of, dark with a pale edge.
//
//////////////////////////////////////////////////////////////////////////
static bool GetCutColour(const SGuideHit* psHit, const SFinePattern* psPattern, const SFinePattern* psWhole, ERoomPart ePart, ARGB32* psDest)
{
	static const int32	aaiSides[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
	int32				aiFrom[4];
	int32				i;
	int32				x;
	int32				y;
	bool				bEdge;

	if (((ePart != RP_Cut) && !IsFarPart(ePart)) || (psHit->eFace != GF_Top) || (psHit->z < 0) || !IsCutOff(psPattern, psWhole, ePart, psHit->x, psHit->y, psHit->z))
	{
		return false;
	}
	aiFrom[0] = psHit->iX % GUIDE_ACROSS;
	aiFrom[1] = GUIDE_ACROSS - 1 - aiFrom[0];
	aiFrom[2] = psHit->iY % GUIDE_ACROSS;
	aiFrom[3] = GUIDE_ACROSS - 1 - aiFrom[2];
	bEdge = false;
	for (i = 0; i < 4; i++)
	{
		x = psHit->x + aaiSides[i][0];
		y = psHit->y + aaiSides[i][1];
		if ((aiFrom[i] >= CUT_EDGE) || IsCutOff(psPattern, psWhole, ePart, x, y, psHit->z))
		{
			continue;
		}
		if ((x < 0) || (y < 0) || (x >= PATTERN_SIZE) || (y >= PATTERN_SIZE))
		{
			//Past the tile's edge the wall goes on, unless it runs along that edge.
			bEdge = bEdge || IsCutOff(psPattern, psWhole, ePart, psHit->x + aaiSides[i][1], psHit->y + aaiSides[i][0], psHit->z) || IsCutOff(psPattern, psWhole, ePart, psHit->x - aaiSides[i][1], psHit->y - aaiSides[i][0], psHit->z);
			continue;
		}
		bEdge = true;
	}
	*psDest = bEdge ? CUT_EDGE_COLOUR : CUT_COLOUR;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The colour of what's seen: a fence's own, what's painted, or its kind's and its joints'.  psPainted is what the painted
// colours go by, which is more than psPattern if that's only some of it.
//
//////////////////////////////////////////////////////////////////////////
static ARGB32 GetHitColour(const SGuideHit* psHit, const SFinePattern* psPattern, const SFinePattern* psPainted, SGuideWalls* psWalls, CFacades* pcFacades)
{
	ARGB32	sColour;
	int32	iBright;

	if (psHit->bReveal)
	{
		return GetGuideColour(FK_WindowFrame, GetBrightness(FK_WindowFrame, psHit->eFace));
	}
	if (psHit->eFence != FP_Hole)
	{
		return GetGuideColour(psHit->uiKind, (psHit->eFence == FP_Rail) ? 100 : GUIDE_WIRE_PERCENT);
	}
	if (GetPaintedColour(psWalls, pcFacades, psPainted, psHit, &sColour))
	{
		return sColour;
	}
	iBright = GetBrightness(psHit->uiKind, psHit->eFace) * ((psHit->uiKind == FK_DroppedKerb) ? GUIDE_RAMP_PERCENT : 100) / 100;
	return GetGuideColour(psHit->uiKind, IsInJoint(psPattern, psHit) ? iBright * GUIDE_JOINT_PERCENT / 100 : iBright);
}


//////////////////////////////////////////////////////////////////////////
//
// The glass that a pixel's line of sight goes through, the farthest first as that's the order it's drawn in.
//
//////////////////////////////////////////////////////////////////////////
static void AddPanes(SWallGlass* psDest, SSightGlass* psGlass, const SGuideWalls* psWalls, int32 x, int32 y)
{
	SGlassPixel*	psPane;

	for (; (psDest != NULL) && (psGlass->iPanes > 0); psGlass->iPanes--)
	{
		psPane = &psGlass->asPanes[psGlass->iPanes - 1];
		psPane->uiX = (uint8)x;
		psPane->uiY = (uint8)y;
		psDest->asGlazing[psPane->uiSide] = psWalls->asGlazing[psPane->uiSide];
		psDest->asPixels.Add(psPane);
	}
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
// pattern is only some of that.  Their windows' glass is left clear, or what's
// behind it, and is added to psGlass if that isn't NULL.
//
//////////////////////////////////////////////////////////////////////////
void DrawGuide(CColourPicture* pcDest, const SFinePattern* psPattern, uint8 uiTurn, uint8 uiSlope, CArrayTemplate<SSeenKind>* pasSeen, CDepthPicture* pcDepths, CFacades* pcFacades, const SFinePattern* psWalls, ERoomPart ePart, const SFacadeLook* psLook, SWallGlass* psGlass)
{
	SFinePattern		sTurned;
	SGuideWalls			sWalls;
	SFacadeLook			sPlain;
	SGuideHit			sHit;
	SSightGlass			sGlass;
	const SFinePattern*	psPainted;
	ARGB32				sColour;
	int32				x;
	int32				y;
	bool				bHit;

	TurnPattern(&sTurned, psPattern, uiTurn);
	psPainted = (psWalls != NULL) ? psWalls : &sTurned;
	sPlain.Init();
	FindGuideWalls(&sWalls, psPainted, pcFacades, (psLook != NULL) ? psLook : &sPlain);
	pcDest->Kill();
	pcDest->Init(PICTURE_WIDTH, GetPictureHeight(uiSlope));
	if (pcDepths != NULL)
	{
		pcDepths->Kill();
		pcDepths->Init(PICTURE_WIDTH, GetPictureHeight(uiSlope));
	}
	for (y = 0; y < pcDest->GetHeight(); y++)
	{
		for (x = 0; x < PICTURE_WIDTH; x++)
		{
			sGlass.iPanes = 0;
			bHit = FindGuideHit(&sHit, &sTurned, &sWalls, ePart, uiSlope, x, y, &sGlass);
			AddPanes(psGlass, &sGlass, &sWalls, x, y);
			if (!bHit)
			{
				continue;
			}
			if (!GetCutColour(&sHit, &sTurned, psPainted, ePart, &sColour))
			{
				sColour = GetHitColour(&sHit, &sTurned, psPainted, &sWalls, pcFacades);
			}
			pcDest->Set(x, y, sColour);
			if (pasSeen != NULL)
			{
				AddSeen(pasSeen, sHit.uiKind, sHit.eFace == GF_Top, sHit.x, sHit.y, Greater(sHit.z, 0));
			}
			if (pcDepths != NULL)
			{
				pcDepths->Set(x, y, (uint16)GetHitDepth(&sHit));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What DrawGuide would draw at a pixel of a pattern's picture, or of ePart of what's the whole of psWhole.  False if nothing is.
//
//////////////////////////////////////////////////////////////////////////
bool FindSeenCell(SSeenCell* psDest, const SFinePattern* psTurned, const SFinePattern* psWhole, ERoomPart ePart, uint8 uiSlope, CFacades* pcFacades, const SFacadeLook* psLook, SInt32Vec2 sPixel)
{
	SGuideWalls		sWalls;
	SGuideHit		sHit;
	SSightGlass		sGlass;
	ARGB32			sColour;

	if ((sPixel.x < 0) || (sPixel.y < 0) || (sPixel.x >= PICTURE_WIDTH) || (sPixel.y >= GetPictureHeight(uiSlope)))
	{
		return false;
	}
	FindGuideWalls(&sWalls, psWhole, pcFacades, psLook);
	sGlass.iPanes = 0;
	if (!FindGuideHit(&sHit, psTurned, &sWalls, ePart, uiSlope, sPixel.x, sPixel.y, &sGlass))
	{
		return false;
	}
	psDest->uiKind = sHit.uiKind;
	psDest->bTop = sHit.eFace == GF_Top;
	psDest->bGlass = sGlass.iPanes > 0;
	psDest->eFace = (sHit.eFace == GF_East) ? CS_East : CS_South;
	psDest->sCell.Init(sHit.x, sHit.y, sHit.z);
	psDest->bCut = GetCutColour(&sHit, psTurned, psWhole, ePart, &sColour);
	if (!psDest->bCut)
	{
		GetHitColour(&sHit, psTurned, psWhole, &sWalls, pcFacades);
	}
	psDest->sPainted = sWalls.sPainted;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The guide of what has a fan on one of its walls, once for each of iTurns of its FAN_TURNS from how psLook has it.  Only the
// fan's pixels are looked for again.
//
//////////////////////////////////////////////////////////////////////////
void DrawTurnedGuides(CColourPicture* pacDest, int32 iTurns, const SFinePattern* psPattern, uint8 uiTurn, uint8 uiSlope, CFacades* pcFacades, const SFacadeLook* psLook)
{
	SFinePattern	sTurned;
	SGuideWalls		sWalls;
	SFacadeLook		sLook;
	SGuideHit		sHit;
	ARGB32			sColour;
	bool			abFans[GF_Max];
	int32			i;
	int32			x;
	int32			y;

	TurnPattern(&sTurned, psPattern, uiTurn);
	sLook = *psLook;
	FindGuideWalls(&sWalls, &sTurned, pcFacades, &sLook);
	for (i = 0; i < GF_Max; i++)
	{
		abFans[i] = pcFacades->IsFan(sWalls.apsFacades[i]);
	}
	for (i = 0; i < iTurns; i++)
	{
		pacDest[i].Kill();
		pacDest[i].Init(PICTURE_WIDTH, GetPictureHeight(uiSlope));
	}
	for (y = 0; y < GetPictureHeight(uiSlope); y++)
	{
		for (x = 0; x < PICTURE_WIDTH; x++)
		{
			if (!FindGuideHit(&sHit, &sTurned, &sWalls, RP_Max, uiSlope, x, y, NULL))
			{
				continue;
			}
			for (i = 0; i < iTurns; i++)
			{
				sLook.iFanTurn = i;
				if ((i == 0) || abFans[sHit.eFace])
				{
					sColour = GetHitColour(&sHit, &sTurned, &sTurned, &sWalls, pcFacades);
				}
				pacDest[i].Set(x, y, sColour);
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
static void DescribePlace(CChars* pszDest, SSeenKind* psSeen)
{
	int32	iWide;
	int32	iDeep;
	int32	iMiddleX;
	int32	iMiddleY;

	iWide = psSeen->sHigh.x - psSeen->sLow.x + 1;
	iDeep = psSeen->sHigh.y - psSeen->sLow.y + 1;
	iMiddleX = psSeen->sHigh.x + psSeen->sLow.x - (PATTERN_SIZE - 1);	//Twice as far from the middle of the tile.
	iMiddleY = psSeen->sHigh.y + psSeen->sLow.y - (PATTERN_SIZE - 1);

	if (psSeen->sLow.z >= PLACE_HIGH)
	{
		pszDest->Append(" high up");
	}
	else if ((psSeen->sLow.z >= PLACE_UP) && (psSeen->sHigh.z - psSeen->sLow.z >= PLACE_UP))
	{
		pszDest->Append(" standing");
	}

	if ((iWide >= PLACE_LONG) && (iDeep >= PLACE_LONG) && (psSeen->uiTops == 0))
	{
		pszDest->Append(" along both lower edges");
	}
	else if ((iWide >= PLACE_LONG) && (iDeep >= PLACE_LONG))
	{
		pszDest->Append((psSeen->uiPixels >= GUIDE_MOST_PIXELS) ? " over most of the tile" : " in parts of the tile");
	}
	else if (iWide >= PLACE_LONG)
	{
		pszDest->Append((iMiddleY < -PLACE_OFF) ? " along the upper right edge" : ((iMiddleY > PLACE_OFF) ? " along the lower left edge" : " from the upper left to the lower right across the middle"));
	}
	else if (iDeep >= PLACE_LONG)
	{
		pszDest->Append((iMiddleX < -PLACE_OFF) ? " along the upper left edge" : ((iMiddleX > PLACE_OFF) ? " along the lower right edge" : " from the upper right to the lower left across the middle"));
	}
	else if ((iMiddleX < -PLACE_OFF) && (iMiddleY < -PLACE_OFF))
	{
		pszDest->Append(" at the back corner");
	}
	else if ((iMiddleX > PLACE_OFF) && (iMiddleY > PLACE_OFF))
	{
		pszDest->Append(" at the front corner");
	}
	else if ((iMiddleX > PLACE_OFF) && (iMiddleY < -PLACE_OFF))
	{
		pszDest->Append(" at the right corner");
	}
	else if ((iMiddleX < -PLACE_OFF) && (iMiddleY > PLACE_OFF))
	{
		pszDest->Append(" at the left corner");
	}
	else if (iMiddleY < -PLACE_OFF)
	{
		pszDest->Append(" by the upper right edge");
	}
	else if (iMiddleY > PLACE_OFF)
	{
		pszDest->Append(" by the lower left edge");
	}
	else if (iMiddleX < -PLACE_OFF)
	{
		pszDest->Append(" by the upper left edge");
	}
	else if (iMiddleX > PLACE_OFF)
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
// The most that's seen first, and by kind where that's the same.
//
//////////////////////////////////////////////////////////////////////////
static int CompareSeen(const void* pv1, const void* pv2)
{
	const SSeenKind*	ps1;
	const SSeenKind*	ps2;

	ps1 = (const SSeenKind*)pv1;
	ps2 = (const SSeenKind*)pv2;
	if (ps1->uiPixels != ps2->uiPixels)
	{
		return (ps1->uiPixels > ps2->uiPixels) ? -1 : 1;
	}
	return (int)ps1->uiKind - (int)ps2->uiKind;
}


//////////////////////////////////////////////////////////////////////////
//
// The sentence PixelLab is given with a guide: each kind that can be seen
// and where, the most of it first, which is how they're left.
//
//////////////////////////////////////////////////////////////////////////
void DescribeSeen(CChars* pszDest, CArrayTemplate<SSeenKind>* pasSeen, uint8 uiSlope)
{
	size	ui;

	pszDest->Append("isometric pixel art game tile, city of the 1970s' future, lit from the upper left");
	pszDest->Append((uiSlope != SLOPE_FLAT) ? ", on sloping ground: " : ": ");
	pasSeen->QuickSort(CompareSeen);
	for (ui = 0; ui < pasSeen->NumElements(); ui++)
	{
		pszDest->Append((ui == 0) ? "" : ", ")->Append(GetFineKind(pasSeen->Get(ui)->uiKind)->szWords);
		DescribePlace(pszDest, pasSeen->Get(ui));
	}
}
