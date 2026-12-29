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
#define GUIDE_WIRE_PERCENT	50		//The brightness of a fence's wire, of 100 of its rails'.
#define GUIDE_LIT_PERCENT	92		//The least brightness, of 100, of what gives light.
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
};


#define SIGHT_CELLS			23		//The most fine cells that a line of sight goes through, and the end.
#define SIGHT_FACE_SHIFT	9		//Above which of a pattern's fine cells it is,
#define SIGHT_CELL_MASK		0x1ff
#define SIGHT_END			0xffff


//The fine cells that each pixel's line of sight goes through where the ground's level, from the top down.  They're the same
//whatever's in them, so they're found once.
struct SSightLines
{
	uint16	aauiCells[PICTURE_WIDTH * PICTURE_HEIGHT][SIGHT_CELLS];		//And the face that it goes in by.
	uint8	aauiSteps[PICTURE_WIDTH * PICTURE_HEIGHT][SIGHT_CELLS];		//How many steps up it is there.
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
// How many steps down the line of sight until it's in another fine cell.
// Outside the pattern that's all of them to the last before it.  On a
// slope the cells' tops aren't level, so it's one.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetStepsInCell(int32 iX, int32 iY, int32 iHigh, uint8 uiSlope)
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
//
//////////////////////////////////////////////////////////////////////////
static bool IsFence(uint16 uiKind)
{
	return (uiKind == FK_ChainLinkFence) || (uiKind == FK_SubstationFence) || (uiKind == FK_Railing) || (uiKind == FK_CellBars) || (uiKind == FK_LiftGlass);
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
	uiBeside = (psHit->eFace == GF_East) ? GetFineIndex(psHit->x, (psHit->y > 0) ? psHit->y - 1 : 1, psHit->z) : GetFineIndex((psHit->x > 0) ? psHit->x - 1 : 1, psHit->y, psHit->z);
	if (psPattern->auiKinds[uiBeside] != psHit->uiKind)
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
	if (psHit->uiKind == FK_Railing)
	{
		return (iAcross % 4 == 0) ? FP_Wire : FP_Hole;
	}
	return (((iAcross + iUp) % 4 == 0) || ((iAcross - iUp + PATTERN_SIZE * FINE_HEIGHT) % 4 == 0)) ? FP_Wire : FP_Hole;
}


//The painted sides of a pattern, by the guide's faces.  NULL for one that's not painted, and for its top.
struct SGuideWalls
{
	const SFacade*		apsFacades[GF_Max];
	const SFacadeLook*	psLook;		//How they are.
	const SFacade*		psWall;		//That was last looked for by its kind alone,
	uint16				uiWall;		//and the kind, or air.
	bool				bUpper;		//It's the upper level of a storey, so it has no floor.
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void FindGuideWalls(SGuideWalls* psDest, const SFinePattern* psPattern, CFacades* pcFacades, const SFacadeLook* psLook)
{
	uint16	auiKinds[PATTERN_SIZE * PATTERN_SIZE];

	memset(psDest, 0, sizeof(SGuideWalls));
	psDest->psLook = psLook;
	psDest->uiWall = FK_Air;
	psDest->bUpper = psPattern->auiKinds[GetFineIndex(PATTERN_SIZE / 2, PATTERN_SIZE / 2, 0)] != FK_FloorSlab;
	if ((pcFacades != NULL) && (pcFacades->NumFacades() != 0))
	{
		GetFacadeKinds(psPattern, CS_East, auiKinds);
		psDest->apsFacades[GF_East] = pcFacades->Find(auiKinds);
		GetFacadeKinds(psPattern, CS_South, auiKinds);
		psDest->apsFacades[GF_South] = pcFacades->Find(auiKinds);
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
// The painted colour of a place on the side of a wall that faces the room
// it's round.  An outside wall is lined, if it goes up to the top of its
// level as a storey's does.  It's night outside its windows, whether
// they're lit or not.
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
	if (!pcFacades->GetInside(uiInside, psWalls->bUpper, iAcross, iDown, psDest))
	{
		return false;
	}
	*psDest = GetShadedColour(*psDest, uiInside, psHit->eFace);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The painted colour of a place on the outside of a pattern or on top of
// anything in it, darker on the side away from the light.  False if it
// isn't painted.
//
//////////////////////////////////////////////////////////////////////////
static bool GetPaintedColour(SGuideWalls* psWalls, CFacades* pcFacades, const SFinePattern* psPattern, const SGuideHit* psHit, ARGB32* psDest)
{
	const SFacade*	psFacade;
	int32			iAcross;
	int32			iDown;
	int32			iIn;		//Fine cells in from the side away from who's looking.

	if ((pcFacades == NULL) || (psHit->z < 0))
	{
		return false;
	}
	if (psHit->eFace == GF_Top)
	{
		iAcross = ((psHit->iX - psHit->iY) / 4 + PICTURE_WIDTH - 1) / 2;
		iDown = (psHit->iX + psHit->iY) * GROUND_HEIGHT / (2 * PATTERN_SIZE * GUIDE_ACROSS);
		return pcFacades->GetGround(psHit->uiKind, Lesser(Greater(iAcross, 0), GROUND_WIDTH - 1), Lesser(Greater(iDown, 0), GROUND_HEIGHT - 1), psWalls->psLook, psDest);
	}
	iAcross = GetAcross(psHit, FACADE_WIDTH);
	iDown = FACADE_HEIGHT - 1 - psHit->iHigh * FACADE_HEIGHT / (PATTERN_SIZE * 2 * GUIDE_HEIGHT_STEPS);
	if ((iAcross < 0) || (iAcross >= FACADE_WIDTH) || (iDown < 0) || (iDown >= FACADE_HEIGHT))
	{
		return false;
	}
	iIn = (psHit->eFace == GF_East) ? psHit->x : psHit->y;
	if (iIn == 0)
	{
		return GetInsideColour(psWalls, pcFacades, psPattern, psHit, iAcross, iDown, psDest);
	}
	if (iIn != PATTERN_SIZE - 1)
	{
		return false;
	}
	psFacade = psWalls->apsFacades[psHit->eFace];
	if (psFacade == NULL)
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
		return false;
	}
	*psDest = GetShadedColour(pcFacades->GetWallColour(psFacade, iAcross, iDown, psWalls->psLook), psHit->uiKind, psHit->eFace);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Half way down a step, so it's never on the edge of a cell.
//
//////////////////////////////////////////////////////////////////////////
static void SetHitStep(SGuideHit* psHit, int32 iScreenX, int32 iScreenY, int32 iStep)
{
	psHit->iX = 2 * (2 * iScreenY + iScreenX) + 2 * iStep - 1;
	psHit->iY = 2 * (2 * iScreenY - iScreenX) + 2 * iStep - 1;
	psHit->iHigh = 2 * iStep - 1;
}
static void SetHitCell(SGuideHit* psHit)
{
	psHit->x = psHit->iX / GUIDE_ACROSS;
	psHit->y = psHit->iY / GUIDE_ACROSS;
	psHit->z = psHit->iHigh / (2 * GUIDE_HEIGHT_STEPS);
}


//////////////////////////////////////////////////////////////////////////
//
// A pixel's place on the picture is given in half pixels from the tile's northern corner, at the ground.
//
//////////////////////////////////////////////////////////////////////////
static void MakeSightLine(uint16* puiCells, uint8* puiSteps, int32 iScreenX, int32 iScreenY)
{
	SGuideHit	sHit;
	EGuideFace	eFace;
	int32		iLastX;
	int32		iLastZ;
	int32		iStep;

	iLastX = PATTERN_SIZE * 2;
	iLastZ = PATTERN_SIZE * 2;
	for (iStep = PATTERN_SIZE * GUIDE_HEIGHT_STEPS; iStep > 0; iStep -= GetStepsInCell(sHit.iX, sHit.iY, sHit.iHigh, SLOPE_FLAT))
	{
		SetHitStep(&sHit, iScreenX, iScreenY, iStep);
		if ((sHit.iX < 0) || (sHit.iY < 0))
		{
			break;
		}
		SetHitCell(&sHit);
		if ((sHit.x < PATTERN_SIZE) && (sHit.y < PATTERN_SIZE))
		{
			eFace = (sHit.z != iLastZ) ? GF_Top : ((sHit.x != iLastX) ? GF_East : GF_South);
			*puiCells++ = (uint16)(GetFineIndex(sHit.x, sHit.y, sHit.z) | ((size)eFace << SIGHT_FACE_SHIFT));
			*puiSteps++ = (uint8)iStep;
		}
		iLastX = sHit.x;
		iLastZ = sHit.z;
	}
	*puiCells = SIGHT_END;
}
static const SSightLines* MakeSightLines(void)
{
	static SSightLines	sLines;
	int32				x;
	int32				y;

	for (y = 0; y < PICTURE_HEIGHT; y++)
	{
		for (x = 0; x < PICTURE_WIDTH; x++)
		{
			MakeSightLine(sLines.aauiCells[y * PICTURE_WIDTH + x], sLines.aauiSteps[y * PICTURE_WIDTH + x], 2 * x + 1 - PICTURE_WIDTH, 2 * y + 1 - 2 * PATTERN_SIZE * FINE_HEIGHT);
		}
	}
	return &sLines;
}


//////////////////////////////////////////////////////////////////////////
//
// The first thing that a pixel shows where the ground's level, that isn't air or a hole in a fence.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
static bool FindLevelHit(SGuideHit* psHit, const SFinePattern* psPattern, const SSightLines* psLines, int32 iPixel, int32 iScreenX, int32 iScreenY)
{
	const uint16*	puiCell;

	for (puiCell = psLines->aauiCells[iPixel]; *puiCell != SIGHT_END; puiCell++)
	{
		psHit->uiKind = psPattern->auiKinds[*puiCell & SIGHT_CELL_MASK];
		if (psHit->uiKind == FK_Air)
		{
			continue;
		}
		psHit->eFace = (EGuideFace)(*puiCell >> SIGHT_FACE_SHIFT);
		SetHitStep(psHit, iScreenX, iScreenY, psLines->aauiSteps[iPixel][puiCell - psLines->aauiCells[iPixel]]);
		SetHitCell(psHit);
		psHit->eFence = IsFence(psHit->uiKind) ? GetFencePixel(psPattern, psHit) : FP_Hole;
		if ((psHit->eFence != FP_Hole) || !IsFence(psHit->uiKind))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Follows a pixel's line of sight down through the cells from iSteps up to the first that isn't air, or a hole in a fence,
// where the ground slopes.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
static bool FindSlopeHit(SGuideHit* psHit, const SFinePattern* psPattern, uint8 uiSlope, int32 iScreenX, int32 iScreenY, int32 iSteps)
{
	int32	iLastX;
	int32	iLastY;
	int32	iLastZ;
	int32	iStep;

	iLastX = PATTERN_SIZE * 2;
	iLastY = PATTERN_SIZE * 2;
	iLastZ = PATTERN_SIZE * 2;
	for (iStep = iSteps; iStep > 0; iStep -= GetStepsInCell(psHit->iX, psHit->iY, psHit->iHigh, uiSlope))
	{
		SetHitStep(psHit, iScreenX, iScreenY, iStep);
		if ((psHit->iX < 0) || (psHit->iY < 0))
		{
			return false;
		}
		SetHitCell(psHit);
		psHit->uiKind = FK_Air;
		psHit->eFence = FP_Hole;
		if ((psHit->x < PATTERN_SIZE) && (psHit->y < PATTERN_SIZE))
		{
			psHit->iHigh = psHit->iHigh * GUIDE_RISE_PARTS - GetFinerRise(uiSlope, psHit->iX, psHit->iY, PATTERN_SIZE * GUIDE_ACROSS) * GUIDE_RISE;
			psHit->z = (psHit->iHigh >= 0) ? psHit->iHigh / (2 * GUIDE_HEIGHT_STEPS * GUIDE_RISE_PARTS) : -1;
			psHit->iHigh = psHit->iHigh / GUIDE_RISE_PARTS;
			if ((psHit->z < 0) && ((uiSlope & LEAN_DOWN) != 0))
			{
				psHit->z = 0;
				psHit->iHigh = 0;
			}
			if (psHit->z < 0)
			{
				psHit->uiKind = ((uiSlope & LEAN_OVER) != 0) ? FK_Air : FK_Earth;
			}
			else if (psHit->z < PATTERN_SIZE)
			{
				psHit->uiKind = psPattern->auiKinds[GetFineIndex(psHit->x, psHit->y, psHit->z)];
			}
		}

		psHit->eFace = (psHit->z != iLastZ) ? GF_Top : ((psHit->x != iLastX) ? GF_East : GF_South);
		if (((iLastX >= PATTERN_SIZE) || (iLastY >= PATTERN_SIZE)) && (psHit->x < PATTERN_SIZE) && (psHit->y < PATTERN_SIZE) && (psHit->z < PATTERN_SIZE))
		{
			psHit->eFace = (psHit->x != iLastX) ? GF_East : GF_South;	//Outside it the heights are those of level ground, so they say nothing.
			if ((psHit->z >= 0) && (psHit->iHigh % (2 * GUIDE_HEIGHT_STEPS) >= 2 * GUIDE_HEIGHT_STEPS - 2 * GUIDE_HEIGHT_STEPS / FINE_HEIGHT) &&
				((psHit->z == PATTERN_SIZE - 1) ? (GetFineKind(psHit->uiKind)->eClass == FC_Road) : (psPattern->auiKinds[GetFineIndex(psHit->x, psHit->y, psHit->z + 1)] == FK_Air)))
			{
				psHit->eFace = GF_Top;		//Less than a pixel of its side, that would be a dotted line between it and the next.
			}
		}
		if ((psHit->z >= 0) && IsFence(psHit->uiKind))
		{
			psHit->eFence = GetFencePixel(psPattern, psHit);
			psHit->uiKind = (psHit->eFence == FP_Hole) ? (uint16)FK_Air : psHit->uiKind;
		}
		if (psHit->uiKind != FK_Air)
		{
			return true;
		}
		iLastX = psHit->x;
		iLastY = psHit->y;
		iLastZ = psHit->z;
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
	if ((x < 0) || (y < 0) || (x >= PATTERN_SIZE) || (y >= PATTERN_SIZE) || (psPattern->auiKinds[GetFineIndex(x, y, z)] == FK_Air))
	{
		return false;
	}
	if (z == PATTERN_SIZE - 1)
	{
		return ePart == RP_Far;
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

	if (((ePart != RP_Cut) && (ePart != RP_Far)) || (psHit->eFace != GF_Top) || (psHit->z < 0) || !IsCutOff(psPattern, psWhole, ePart, psHit->x, psHit->y, psHit->z))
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

	if (psHit->eFence != FP_Hole)
	{
		return GetGuideColour(psHit->uiKind, (psHit->eFence == FP_Rail) ? 100 : GUIDE_WIRE_PERCENT);
	}
	if (GetPaintedColour(psWalls, pcFacades, psPainted, psHit, &sColour))
	{
		return sColour;
	}
	iBright = GetBrightness(psHit->uiKind, psHit->eFace);
	return GetGuideColour(psHit->uiKind, IsInJoint(psPattern, psHit) ? iBright * GUIDE_JOINT_PERCENT / 100 : iBright);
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
void DrawGuide(CColourPicture* pcDest, const SFinePattern* psPattern, uint8 uiTurn, uint8 uiSlope, CArrayTemplate<SSeenKind>* pasSeen, CDepthPicture* pcDepths, CFacades* pcFacades, const SFinePattern* psWalls, ERoomPart ePart, const SFacadeLook* psLook)
{
	static const SSightLines*	psLines = MakeSightLines();
	SFinePattern		sTurned;
	SGuideWalls			sWalls;
	SFacadeLook			sPlain;
	SGuideHit			sHit;
	const SFinePattern*	psPainted;
	ARGB32				sColour;
	int32				iTop;
	int32				iScreenX;
	int32				iScreenY;
	int32				x;
	int32				y;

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
	iTop = (GetPictureHeight(uiSlope) - PICTURE_HEIGHT) / FINE_HEIGHT + PATTERN_SIZE;
	for (y = 0; y < pcDest->GetHeight(); y++)
	{
		for (x = 0; x < PICTURE_WIDTH; x++)
		{
			iScreenX = 2 * x + 1 - PICTURE_WIDTH;
			iScreenY = 2 * y + 1 - 2 * iTop * FINE_HEIGHT;
			if (!((uiSlope == SLOPE_FLAT) ? FindLevelHit(&sHit, &sTurned, psLines, y * PICTURE_WIDTH + x, iScreenX, iScreenY) : FindSlopeHit(&sHit, &sTurned, uiSlope, iScreenX, iScreenY, iTop * GUIDE_HEIGHT_STEPS)))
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
				pcDepths->Set(x, y, (uint16)((sHit.iX + sHit.iY) * DEPTH_UNITS / GUIDE_ACROSS + 1));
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
