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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "BuildingPatterns.h"
#include "CityArea.h"
#include "CityFires.h"
#include "LiveFlames.h"
#include "RoomParts.h"


#define AREA_SWAY			16		//How far from the image something may be that leans onto it, in pixels.
#define AREA_CROWN_WIDE		60		//How much farther the crown of the largest tree goes in the wind than its props' pictures, to each side
#define AREA_CROWN_HIGH		96		//and up.


//////////////////////////////////////////////////////////////////////////
//
// Nothing is drawn until an area is shown.  Its image has its colours in
// eOrder, CCO_RGB or CCO_BGR, and is drawn by pcThreads, which may be NULL.
//
//////////////////////////////////////////////////////////////////////////
void CCityArea::Init(CCityGrid* pcGrid, CPictureStore* pcStore, int32 iWidth, int32 iHeight, CCityThreads* pcThreads, EColourOrder eOrder)
{
	PreInit();

	mpcGrid = pcGrid;
	mpcStore = pcStore;
	msMiddle.Init(0, 0);
	msOffset.Init(0, 0);
	msOpened.Init(CITY_AREA_NOT_OPENED, CITY_AREA_NOT_OPENED);
	miLevels = 0;
	miGround = 0;
	miStorey = 0;
	mcDepths.Init(pcStore, iWidth, iHeight);
	mcGlow.Init(pcStore, mpcGrid->GetPropTable(), iWidth, iHeight);
	mcSteps.Init();
	mcEdges.Init(pcGrid);
	mcDrawer.Init(pcStore, &mcDepths, &mcGlow, pcThreads, eOrder == CCO_BGR);
	mcGrass.Init(pcGrid, pcStore);
	masShown.Init();
	mpImage = MakeColourImage(LT_Transient, iWidth, iHeight, eOrder == CCO_BGR);
	mpImage->Black();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityArea::Class(void)
{
	U_Pointer(mpcGrid);
	U_Pointer(mpcStore);
	M_Pointer(mpImage);
	U_Data(SInt32Vec2, msMiddle);
	U_Data(SInt32Vec2, msOffset);
	U_Data(SInt32Vec2, msOpened);
	U_Int32(miLevels);
	U_Int32(miGround);
	U_Int32(miStorey);
	U_Unknown(CAreaDepths, mcDepths);
	U_Unknown(CAreaGlow, mcGlow);
	U_Unknown(CAreaSteps, mcSteps);
	U_Unknown(CGroundEdges, mcEdges);
	U_Unknown(CAreaDrawer, mcDrawer);
	U_Unknown(CAreaGrass, mcGrass);
	U_Unknown(CArrayTemplate<SAreaPicture>, masShown);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityArea::Free(void)
{
	masShown.Kill();
	mcGrass.Kill();
	mcEdges.Kill();
	mcSteps.Kill();
	mcDrawer.Kill();
	mcGlow.Kill();
	mcDepths.Kill();
	mpcStore = NULL;
	mpcGrid = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityArea::Save(CObjectWriter* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityArea::Load(CObjectReader* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CCityArea::GetImage(void) const { return mpImage; }
SInt32Vec2 CCityArea::GetMiddle(void) const { return msMiddle; }
SInt32Vec2 CCityArea::GetOffset(void) const { return msOffset; }
int32 CCityArea::GetLevels(void) const { return miLevels; }
bool CCityArea::IsUnderGround(void) const { return miLevels < 1; }
int32 CCityArea::GetWidth(void) { return mcDepths.GetWidth(); }
int32 CCityArea::GetHeight(void) { return mcDepths.GetHeight(); }


//////////////////////////////////////////////////////////////////////////
//
// How many of a column's levels are drawn, from its own ground: more where
// that's lower than the ground the area's levels are over and fewer where
// it's higher, by whole storeys, and by the steps there are from the back to
// the front.  All of them are if all of the area's are.  Under the ground
// it's less than one, and as many for each, but that the banks of deep water
// are counted from and not its top.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityArea::GetLevelsAt(int32 x, int32 y)
{
	int32	iStoreys;

	if (IsUnderGround())
	{
		return miLevels + mcEdges.GetSunk(x, y);
	}
	iStoreys = GetStoreysLower(miGround, mpcGrid->GetGroundHeight(x, y));
	if (miLevels >= CITY_AREA_ALL_LEVELS)
	{
		return miLevels + Greater(0, iStoreys) * LEVELS_IN_STOREY;
	}
	iStoreys += mcSteps.IsEmpty() ? 0 : mcSteps.Get(x, y);
	return Greater(1, miLevels + iStoreys * LEVELS_IN_STOREY);
}
int32 CCityArea::GetReach(void) { return mcDepths.GetWidth() / CELL_HALF_WIDTH + mcDepths.GetHeight() / CELL_HALF_HEIGHT; }	//Game cells: nothing further from its middle than this, either way, is on it.
size CCityArea::NumDrawn(void) { return mcDrawer.NumItems(); }
CAreaDrawer* CCityArea::GetDrawer(void) { return &mcDrawer; }
CAreaDepths* CCityArea::GetDepths(void) { return &mcDepths; }
CAreaGlow* CCityArea::GetGlow(void) { return &mcGlow; }
CAreaGrass* CCityArea::GetGrass(void) { return &mcGrass; }
size CCityArea::NumShown(void) const { return masShown.NumElements(); }
SAreaPicture* CCityArea::GetShown(size uiShown) { return masShown.Get(uiShown); }


//////////////////////////////////////////////////////////////////////////
//
// What's seen at a place on the image: the nearest picture that isn't clear there, or NULL.  With puiBefore it's the nearest of those
// that are drawn before that one, which it's then set to: from NumShown() each is behind the last.
//
//////////////////////////////////////////////////////////////////////////
SAreaPicture* CCityArea::FindShownAt(SInt32Vec2 sPoint, size* puiBefore)
{
	SAreaPicture*	psShown;
	SInt32Vec2		sSize;
	size			ui;
	int32			x;
	int32			y;

	for (ui = (puiBefore != NULL) ? *puiBefore : masShown.NumElements(); ui > 0; ui--)
	{
		psShown = masShown.Get(ui - 1);
		sSize = mpcStore->GetSize(psShown->uiPicture);
		x = sPoint.x - psShown->sPlace.x;
		y = sPoint.y - psShown->sPlace.y;
		if ((x >= 0) && (y >= 0) && (x < sSize.x) && (y < sSize.y) && (mpcStore->GetColours(psShown->uiPicture)->Get(x, y) != COLOUR_CLEAR))
		{
			if (puiBefore != NULL)
			{
				*puiBefore = ui - 1;
			}
			return psShown;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The prop that a picture's of, or NULL if it's of a wall, a floor or the ground.  Two alike in one game cell are the first of them.
//
//////////////////////////////////////////////////////////////////////////
SCityProp* CCityArea::FindPropOf(const SAreaPicture* psShown)
{
	SCityProp*	psProp;
	SInt32Vec2	sPlace;
	size		uiPicture;
	size		uiProps;

	if (!mpcStore->IsProp(psShown->uiPicture))
	{
		return NULL;
	}
	for (uiProps = mpcGrid->GetProps(psShown->uiX, psShown->uiY, &psProp); uiProps > 0; uiProps--, psProp++)
	{
		mpcStore->FindProp(psShown->uiX, psShown->uiY, psProp, &uiPicture, &sPlace);
		if ((uiPicture == psShown->uiPicture) && ((psProp->uiState & PROP_GONE) == 0))
		{
			return psProp;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the northern corner of a game cell's ground is on the image, at a
// height: the middle cell's own is half way across it and down it, less
// the offset.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityArea::GetPlace(int32 x, int32 y, int32 iFineHeight)
{
	SInt32Vec2	sPlace;
	SInt32Vec2	sMiddle;

	sPlace = GetScreenPlace(x, y, iFineHeight);
	sMiddle = GetScreenPlace(msMiddle.x, msMiddle.y, mpcGrid->GetGroundHeight(msMiddle.x, msMiddle.y));
	sPlace.x += GetWidth() / 2 - sMiddle.x - msOffset.x;
	sPlace.y += GetHeight() / 2 - CELL_HALF_HEIGHT - sMiddle.y - msOffset.y;
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// What's in a game cell, if any of it is on the image.  iDepth is that of
// the corner the picture's depths are from.
//
//////////////////////////////////////////////////////////////////////////
void CCityArea::AddPicture(size uiPicture, size uiWhole, SInt32Vec2 sPlace, int32 iDepth, SInt32Vec3 sCell)
{
	if (IsOnImage(uiPicture, sPlace))
	{
		mcDrawer.Add(uiPicture, uiWhole, sPlace, iDepth, masShown.NumElements());
		AddShown(uiPicture, uiWhole, sPlace, iDepth, sCell);
		mcGrass.Add(uiPicture, masShown.NumElements() - 1, SInt32Vec2(sCell.x, sCell.y), &mcDrawer);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Or some of the grass on it can be.
//
//////////////////////////////////////////////////////////////////////////
bool CCityArea::IsOnImage(size uiPicture, SInt32Vec2 sPlace)
{
	SInt32Vec2	sSize;

	sSize = mpcStore->GetSize(uiPicture);
	return (sPlace.y < GetHeight() + (mpcStore->HasBlades(uiPicture) ? BLADES_PAST : 0)) && (sPlace.y + sSize.y > 0) && (sPlace.x < GetWidth()) && (sPlace.x + sSize.x > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it is, or could lean onto it in the wind.
//
//////////////////////////////////////////////////////////////////////////
bool CCityArea::IsNearImage(uint16 uiProp, size uiPicture, SInt32Vec2 sPlace)
{
	SInt32Vec2	sSize;
	int32		iBeside;
	int32		iBelow;

	sSize = mpcStore->GetSize(uiPicture);
	iBeside = AREA_SWAY + (IsLargeTree(uiProp) ? AREA_CROWN_WIDE : 0);
	iBelow = Greater(AREA_SWAY + (IsLargeTree(uiProp) ? AREA_CROWN_HIGH : 0), mpcStore->HasBlades(uiPicture) ? BLADES_PAST : 0);
	return (sPlace.y < GetHeight() + iBelow) && (sPlace.y + sSize.y > -AREA_SWAY) && (sPlace.x < GetWidth() + iBeside) && (sPlace.x + sSize.x > -iBeside);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's a drum that isn't on the image, but near enough for some of a flame in it to be.
//
//////////////////////////////////////////////////////////////////////////
bool CCityArea::IsFlameOnly(const SCityProp* psProp, size uiPicture, SInt32Vec2 sPlace)
{
	SInt32Vec2	sSize;

	if (!HasTallFlame(psProp->uiProp) || IsOnImage(uiPicture, sPlace))
	{
		return false;
	}
	sSize = mpcStore->GetSize(uiPicture);
	return (sPlace.y < GetHeight() + LIVE_FLAME_HEIGHT) && (sPlace.y + sSize.y > 0) && (sPlace.x < GetWidth() + LIVE_FLAME_WIDTH / 2) && (sPlace.x + sSize.x > -LIVE_FLAME_WIDTH / 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityArea::AddShown(size uiPicture, size uiWhole, SInt32Vec2 sPlace, int32 iDepth, SInt32Vec3 sCell)
{
	SAreaPicture	sShown;

	sShown.uiPicture = uiPicture;
	sShown.uiWhole = uiWhole;
	sShown.sPlace = sPlace;
	sShown.iDepth = iDepth;
	sShown.uiX = (uint16)sCell.x;
	sShown.uiY = (uint16)sCell.y;
	sShown.uiLevel = (uint16)Greater(0, sCell.z - mpcGrid->GetGroundLevel(sCell.x, sCell.y));
	masShown.Add(&sShown);
}


//////////////////////////////////////////////////////////////////////////
//
// Which of those shown a picture that's there already is: one of the last, as it's in the same game cell.
//
//////////////////////////////////////////////////////////////////////////
size CCityArea::FindShown(size uiPicture, SInt32Vec2 sPlace)
{
	SAreaPicture*	psShown;
	size			ui;

	for (ui = masShown.NumElements(); ui > 0; ui--)
	{
		psShown = masShown.Get(ui - 1);
		if ((psShown->uiPicture == uiPicture) && (psShown->sPlace.x == sPlace.x) && (psShown->sPlace.y == sPlace.y))
		{
			return ui - 1;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a level is the lower one of a storey that's looked down into:
// the highest that's shown, with more over it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityArea::IsCut(int32 x, int32 y, int32 iLevel)
{
	int32	iLevels;

	iLevels = GetLevelsAt(x, y);
	return ((iLevels & (LEVELS_IN_STOREY - 1)) == 1) && (iLevel == mpcGrid->GetGroundLevel(x, y) + iLevels - 1) && (mpcGrid->GetPattern(x, y, iLevel + 1).uiPattern != PATTERN_AIR);
}


//////////////////////////////////////////////////////////////////////////
//
// The column whose wall something hangs on, and how far up it is from the
// bottom of the highest level of that that's shown.  False if that's past
// the city's edge.
//
//////////////////////////////////////////////////////////////////////////
bool CCityArea::FindWall(int32 x, int32 y, const SCityProp* psProp, SInt32Vec2* psWall, int32* piUp)
{
	*piUp = 0;
	*psWall = GetBeside(x, y, (ECitySide)GetPropTurn(psProp));
	if (!mpcGrid->IsInside(psWall->x, psWall->y))
	{
		return false;
	}
	*piUp = mpcGrid->GetPropPlace(x, y, psProp).z - mpcGrid->GetGroundHeight(psWall->x, psWall->y) - (GetLevelsAt(psWall->x, psWall->y) - 1) * PATTERN_SIZE;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what's iUp from the bottom of the highest level of a column
// that's shown is on that level, and the walls there are cut off low.
//
//////////////////////////////////////////////////////////////////////////
bool CCityArea::IsWallCut(SInt32Vec2 sWall, int32 iUp)
{
	SInt32Vec2	sPlace;
	size		uiPicture;
	int32		iLevel;

	iLevel = mpcGrid->GetGroundLevel(sWall.x, sWall.y) + GetLevelsAt(sWall.x, sWall.y) - 1;
	return (iUp >= 0) && (iUp < PATTERN_SIZE) && IsCut(sWall.x, sWall.y, iLevel) && mpcStore->FindShownCell(sWall.x, sWall.y, iLevel, &uiPicture, &sPlace) && mpcStore->FindPart(&uiPicture, RP_Cut);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the platform that a drop ladder hangs from, on the level over the
// ladder's top, isn't shown, or all of its wall that is shown is under it: on
// a slope the ground it's over may be higher than its building's.
//
//////////////////////////////////////////////////////////////////////////
bool CCityArea::IsLadderCut(int32 x, int32 y, const SCityProp* psProp)
{
	SInt32Vec2	sWall;
	int32		iPlatform;
	int32		iUp;
	bool		bWall;

	bWall = FindWall(x, y, psProp, &sWall, &iUp);
	if (bWall && (iUp >= PATTERN_SIZE))
	{
		return true;
	}
	iPlatform = psProp->uiLevel + (((psProp->uiHeight & PROP_HEIGHT_MASK) + mpcGrid->GetPropTable()->Get(psProp->uiProp)->iHeight) >> PATTERN_SHIFT);
	iUp += mpcGrid->GetBase(x, y) + iPlatform * PATTERN_SIZE - mpcGrid->GetPropPlace(x, y, psProp).z;		//The platform's.
	return (iPlatform >= mpcGrid->GetGroundLevel(x, y) + GetLevelsAt(x, y)) && (!bWall || (iUp >= PATTERN_SIZE));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something hangs on the outside of a wall that's been cut off low
// and so isn't shown, or is over all of the wall that is.  What's no higher
// than what's left of the wall is still there.  A balcony still
// is, as it's below that.  A drop ladder goes with the platform over it, and so does a fire
// escape's lowest flight.
//
//////////////////////////////////////////////////////////////////////////
bool CCityArea::IsPropCut(int32 x, int32 y, const SCityProp* psProp)
{
	SInt32Vec2	sWall;
	int32		iUp;

	if ((psProp->uiProp == PR_DropLadder) || (psProp->uiProp == PR_FireEscapeFoot))
	{
		return IsLadderCut(x, y, psProp);
	}
	if (!mcSteps.IsEmpty() && IsWallLower(x, y, psProp))
	{
		return true;
	}
	if (!IsOnWallFace(psProp->uiProp) || !FindWall(x, y, psProp, &sWall, &iUp))
	{
		return false;
	}
	return (iUp >= PATTERN_SIZE) || (IsWallCut(sWall, iUp) && (iUp + mpcGrid->GetPropTable()->Get(psProp->uiProp)->iHeight > ROOM_CUT_Z));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something's over all that's shown of its own game cell, but hangs on the outside of a wall beside that whose level is shown: over
// a street, a yard or a line that has fewer levels shown than the building has.  It's there whenever its wall is.
//
//////////////////////////////////////////////////////////////////////////
bool CCityArea::IsOnWallBeside(int32 x, int32 y, const SCityProp* psProp)
{
	SInt32Vec2	sWall;
	int32		iUp;

	if ((!IsSign(psProp->uiProp) && !IsHung(psProp->uiProp)) || (psProp->uiLevel < mpcGrid->GetGroundLevel(x, y) + GetLevelsAt(x, y)) || (mpcGrid->GetPattern(x, y, psProp->uiLevel).uiPattern != PATTERN_AIR))
	{
		return false;
	}
	return FindWall(x, y, psProp, &sWall, &iUp) && (iUp < PATTERN_SIZE) && (mpcGrid->GetPattern(sWall.x, sWall.y, (mpcGrid->GetPropPlace(x, y, psProp).z - mpcGrid->GetBase(sWall.x, sWall.y)) >> PATTERN_SHIFT).uiPattern != PATTERN_AIR);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something that isn't on the ground or a floor is over all that's
// shown of the building it's on, where more's shown of the street: between
// two buildings there's as much as of the higher one.
//
//////////////////////////////////////////////////////////////////////////
bool CCityArea::IsWallLower(int32 x, int32 y, const SCityProp* psProp)
{
	SInt32Vec2	sWall;
	int32		iUp;

	if ((psProp->uiLevel <= mpcGrid->GetGroundLevel(x, y)) || (mpcGrid->GetPattern(x, y, psProp->uiLevel).uiPattern != PATTERN_AIR))
	{
		return false;
	}
	return FindWall(x, y, psProp, &sWall, &iUp) && (iUp >= PATTERN_SIZE) && (GetLevelsAt(sWall.x, sWall.y) < GetLevelsAt(x, y)) && (mpcGrid->GetLevels(sWall.x, sWall.y) > mpcGrid->GetGroundLevel(sWall.x, sWall.y) + GetLevelsAt(sWall.x, sWall.y));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a fire escape's on a storey whose wall has been cut off low, so
// that its flight would go up past that to nowhere.  Its platform still is
// shown, with the railing round it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityArea::IsFlightCut(int32 x, int32 y, const SCityProp* psProp)
{
	SInt32Vec2	sWall;
	int32		iUp;

	return (psProp->uiProp == PR_FireEscape) && FindWall(x, y, psProp, &sWall, &iUp) && IsWallCut(sWall, iUp);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's the under side of a road on its way up whose top is in the
// level over it, and so isn't shown.
//
//////////////////////////////////////////////////////////////////////////
bool CCityArea::IsRoadCut(int32 x, int32 y, int32 iLevel)
{
	CPatternTable*	pcPatterns;
	STurnedPattern	sPattern;

	pcPatterns = mpcGrid->GetPatterns();
	if (pcPatterns->GetLean(mpcGrid->GetPattern(x, y, iLevel).uiPattern) == SLOPE_FLAT)
	{
		return false;
	}
	sPattern = mpcGrid->GetPattern(x, y, iLevel + 1);
	return (pcPatterns->GetLean(sPattern.uiPattern) != SLOPE_FLAT) && (pcPatterns->Get(sPattern.uiPattern)->auiKinds[GetFineIndex(PATTERN_SIZE / 2, PATTERN_SIZE / 2, 0)] != FK_Air);
}


//////////////////////////////////////////////////////////////////////////
//
// Pictures for the levels of a column that are on the image, from its
// foundation up, but for those of it that are never seen, and for what
// stands on each.  The levels shown are those from the ground.  What hangs
// on a building's wall is over the top of a lower column, and the near walls of a room are over what's in it.  What's
// taller than its level is drawn in pieces, each with the walls it's level
// with, so that those behind it aren't drawn over it.  A room
// that's looked down into has them cut off low, but for its doors.
//
//////////////////////////////////////////////////////////////////////////
void CCityArea::AddColumn(int32 x, int32 y, SInt32Vec2 sCity)
{
	SCityProp*	psProps;
	SInt32Vec2	sPlace;
	SInt32Vec2	sFront;
	SInt32Vec3	sCell;
	size		uiPicture;
	size		uiFront;
	size		uiProps;
	size		uiFirst;	//Of those that aren't under the level.
	size		ui;
	int32		iLevels;
	int32		iLevel;
	int32		iTop;		//Past the last that isn't air.
	int32		iDepth;
	bool		bCell;
	bool		bCut;
	bool		bAny;

	if (IsUnderGround())
	{
		AddBuried(x, y, sCity);
		return;
	}
	uiProps = mpcGrid->GetProps(x, y, &psProps);
	uiFirst = 0;
	iLevels = mpcGrid->GetGroundLevel(x, y) + GetLevelsAt(x, y);
	iTop = mpcGrid->GetLevels(x, y);
	iDepth = (x + y) * PATTERN_SIZE * DEPTH_UNITS;
	for (iLevel = mpcGrid->GetHiddenLevels(x, y); (iLevel < iLevels) && ((uiFirst < uiProps) || (iLevel < iTop)); iLevel++)
	{
		sCell.Init(x, y, iLevel);
		bCut = false;
		bCell = (iLevel < iTop) && ((iLevel < iLevels - 1) || !IsRoadCut(x, y, iLevel)) && mpcStore->FindShownCell(x, y, iLevel, &uiPicture, &sPlace);
		if (bCell)
		{
			sPlace.Init(sCity.x + sPlace.x, sCity.y + sPlace.y);
			sFront = sPlace;
			uiFront = uiPicture;
			bCut = IsCut(x, y, iLevel) && mpcStore->FindPart(&uiPicture, RP_Cut);
			AddPicture(uiPicture, uiPicture, sPlace, iDepth, sCell);
			if (IsCut(x, y, iLevel))
			{
				AddFarWalls(x, y, iLevel + 1, sCity);
			}
		}
		bAny = false;
		for (ui = 0; (ui < uiProps) && (psProps[ui].uiLevel <= iLevel); ui++)
		{
			bAny |= AddProp(x, y, &psProps[ui], iLevel, sCity);
			uiFirst = (psProps[ui].uiLevel == iLevel) ? ui + 1 : uiFirst;
		}
		if (bCell && bAny && mpcStore->FindPart(&uiFront, bCut ? RP_CutFront : RP_Front))
		{
			AddPicture(uiFront, uiPicture, sFront, iDepth, sCell);
		}
		if (bCell && IsCut(x, y, iLevel))
		{
			AddNearDoors(x, y, iLevel + 1, sCity);
		}
	}
	for (ui = 0; ui < uiProps; ui++)
	{
		if (IsOnWallBeside(x, y, &psProps[ui]))
		{
			AddProp(x, y, &psProps[ui], psProps[ui].uiLevel, sCity);
		}
	}
	if ((iLevels > 0) && (iLevels < iTop))
	{
		AddLanding(x, y, iLevels + (IsCut(x, y, iLevels - 1) ? 1 : 0), sCity);
	}
	for (ui = 0; ui < uiProps; ui++)
	{
		AddLight(x, y, &psProps[ui], sCity);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's shown of a column under the ground, up to the top of the storey that the area's cut off at, without any water that's in it.
//
//////////////////////////////////////////////////////////////////////////
void CCityArea::AddBuried(int32 x, int32 y, SInt32Vec2 sCity)
{
	SInt32Vec2	sPlace;
	size		uiPicture;
	int32		iGround;
	int32		iEnd;
	int32		iLevel;

	iGround = mpcGrid->GetGroundLevel(x, y);
	iEnd = (iGround == 0) ? 0 : Lesser(iGround, iGround + GetLevelsAt(x, y) + 1);
	for (iLevel = 0; iLevel < iEnd; iLevel++)
	{
		if (mcEdges.IsShown(x, y, iLevel) && mpcStore->FindShownCell(x, y, iLevel, &uiPicture, &sPlace))
		{
			mpcStore->FindDryPart(&uiPicture, x, y);
			AddPicture(uiPicture, uiPicture, SInt32Vec2(sCity.x + sPlace.x, sCity.y + sPlace.y), (x + y) * PATTERN_SIZE * DEPTH_UNITS, SInt32Vec3(x, y, iLevel));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a road goes up or down there, or over what's there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityArea::IsUnderSlope(int32 x, int32 y)
{
	int32	iLevel;

	for (iLevel = mpcGrid->GetGroundLevel(x, y); iLevel < mpcGrid->GetLevels(x, y); iLevel++)
	{
		if (mpcGrid->GetPatterns()->GetLean(mpcGrid->GetPattern(x, y, iLevel).uiPattern) != SLOPE_FLAT)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A storey that's looked down into has its walls on the far sides whole, so
// that there's something behind what's in it: they go up over the level
// that's cut off, and hide nothing of it.  A slip road's sides, and what
// holds it up, aren't walls.  Nor is a flight of stairs, all of which is there
// for whoever goes up it.
//
//////////////////////////////////////////////////////////////////////////
void CCityArea::AddFarWalls(int32 x, int32 y, int32 iLevel, SInt32Vec2 sCity)
{
	SInt32Vec2	sPlace;
	size		uiPicture;

	if (!IsUnderSlope(x, y) && mpcStore->FindShownCell(x, y, iLevel, &uiPicture, &sPlace) && (mpcStore->FindPart(&uiPicture, RP_Flight) || mpcStore->FindPart(&uiPicture, RP_Far)))
	{
		AddPicture(uiPicture, uiPicture, SInt32Vec2(sCity.x + sPlace.x, sCity.y + sPlace.y), (x + y) * PATTERN_SIZE * DEPTH_UNITS, SInt32Vec3(x, y, iLevel));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The upper halves of the doors in a storey's near walls, which are whole when those are cut off low.  They go over what's in the room.
//
//////////////////////////////////////////////////////////////////////////
void CCityArea::AddNearDoors(int32 x, int32 y, int32 iLevel, SInt32Vec2 sCity)
{
	SInt32Vec2	sPlace;
	size		uiPicture;

	if (!IsUnderSlope(x, y) && mpcStore->FindShownCell(x, y, iLevel, &uiPicture, &sPlace) && mpcStore->FindPart(&uiPicture, RP_NearDoors))
	{
		AddPicture(uiPicture, uiPicture, SInt32Vec2(sCity.x + sPlace.x, sCity.y + sPlace.y), (x + y) * PATTERN_SIZE * DEPTH_UNITS, SInt32Vec3(x, y, iLevel));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The last step and the top of the banisters of a flight whose storey is the highest that's shown.
//
//////////////////////////////////////////////////////////////////////////
void CCityArea::AddLanding(int32 x, int32 y, int32 iLevel, SInt32Vec2 sCity)
{
	SInt32Vec2	sPlace;
	size		uiPicture;

	if (((iLevel - mpcGrid->GetGroundLevel(x, y)) % LEVELS_IN_STOREY == 0) && mpcStore->FindShownCell(x, y, iLevel, &uiPicture, &sPlace) && mpcStore->FindPart(&uiPicture, RP_Landing))
	{
		AddPicture(uiPicture, uiPicture, SInt32Vec2(sCity.x + sPlace.x, sCity.y + sPlace.y), (x + y) * PATTERN_SIZE * DEPTH_UNITS, SInt32Vec3(x, y, iLevel));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The highest level that's shown, no higher than the prop is, on which its
// game cell has something: a room's walls, for what stands in it.  The
// prop's own if there's nothing over it.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityArea::GetSplitLevel(int32 x, int32 y, const SCityProp* psProp)
{
	int32	iLevel;
	int32	iMost;

	iMost = Lesser(mpcGrid->GetLevels(x, y), mpcGrid->GetGroundLevel(x, y) + GetLevelsAt(x, y)) - 1;
	iLevel = psProp->uiLevel + (((psProp->uiHeight & PROP_HEIGHT_MASK) + mpcGrid->GetPropTable()->Get(psProp->uiProp)->iHeight - 1) >> PATTERN_SHIFT);
	for (iLevel = Lesser(iLevel, iMost); iLevel > psProp->uiLevel; iLevel--)
	{
		if (mpcGrid->GetPattern(x, y, iLevel).uiPattern != PATTERN_AIR)
		{
			return iLevel;
		}
	}
	return psProp->uiLevel;
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever of a prop is drawn with a level: all of it with its own, or
// only what's on that level if there's something over it that would be
// drawn on the rest.  What's higher than all that is goes with the highest.
// A fire escape's flight goes with its wall.  False if none of it is, or it's
// a cradle, which goes up and down (CAreaMovers).
//
//////////////////////////////////////////////////////////////////////////
bool CCityArea::AddProp(int32 x, int32 y, const SCityProp* psProp, int32 iLevel, SInt32Vec2 sCity)
{
	SInt32Vec2	sPlace;
	SInt32Vec3	sFine;
	size		uiPicture;
	size		uiSplit;
	size		uiShown;
	int32		iSplit;
	int32		iDepth;
	int32		iPiece;
	int32		iLast;
	bool		bSplit;

	if (((psProp->uiState & PROP_GONE) != 0) || (psProp->uiProp == PR_WallCradle) || (iLevel >= psProp->uiLevel + PROP_PIECES) || ((iLevel > psProp->uiLevel) && (iLevel > GetSplitLevel(x, y, psProp))))
	{
		return false;
	}
	if (IsPropCut(x, y, psProp))
	{
		return iLevel == psProp->uiLevel;
	}
	iSplit = GetSplitLevel(x, y, psProp);
	bSplit = iSplit > psProp->uiLevel;
	mpcStore->FindProp(x, y, psProp, &uiPicture, &sPlace);
	sFine = mpcGrid->GetPropPlace(x, y, psProp);
	iDepth = (sFine.x + sFine.y) * DEPTH_UNITS;
	sPlace.Init(sCity.x + sPlace.x, sCity.y + sPlace.y);
	if (IsFlightCut(x, y, psProp))
	{
		if (iLevel != psProp->uiLevel)
		{
			return false;
		}
		if (IsOnImage(uiPicture, sPlace))
		{
			//Its first piece is up to the railing's top when the next level begins there.
			uiSplit = mpcStore->GetPropPictures()->FindSplit(uiPicture - mpcStore->NumPatternPictures(), PATTERN_SIZE - FIRE_ESCAPE_RAIL);
			mcDrawer.AddPiece(uiPicture, uiSplit, 0, sPlace, iDepth, masShown.NumElements());
			AddShown(uiPicture, uiPicture, sPlace, iDepth, SInt32Vec3(x, y, iLevel));
		}
	}
	else if (IsFlameOnly(psProp, uiPicture, sPlace))
	{
		if (iLevel == psProp->uiLevel)
		{
			AddShown(uiPicture, uiPicture, sPlace, iDepth, SInt32Vec3(x, y, iLevel));
		}
	}
	else if (!IsNearImage(psProp->uiProp, uiPicture, sPlace))
	{
		return true;
	}
	else if (!bSplit)
	{
		mcDrawer.Add(uiPicture, uiPicture, sPlace, iDepth, masShown.NumElements());
		AddShown(uiPicture, uiPicture, sPlace, iDepth, SInt32Vec3(x, y, iLevel));
		mcGrass.Add(uiPicture, masShown.NumElements() - 1, SInt32Vec2(x, y), &mcDrawer);
	}
	else
	{
		uiSplit = mpcStore->GetPropPictures()->FindSplit(uiPicture - mpcStore->NumPatternPictures(), (uint8)(psProp->uiHeight & PROP_HEIGHT_MASK));
		iPiece = iLevel - psProp->uiLevel;
		iLast = (iLevel == iSplit) ? PROP_PIECES - 1 : iPiece;
		uiShown = (iLevel == psProp->uiLevel) ? masShown.NumElements() : FindShown(uiPicture, sPlace);
		for (; iPiece <= iLast; iPiece++)
		{
			mcDrawer.AddPiece(uiPicture, uiSplit, iPiece, sPlace, iDepth, uiShown);
		}
		if (iLevel == psProp->uiLevel)
		{
			AddShown(uiPicture, uiPicture, sPlace, iDepth, SInt32Vec3(x, y, iLevel));
			mcGrass.Add(uiPicture, uiShown, SInt32Vec2(x, y), &mcDrawer);
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The light of a sign or a lamp, whether or not it's shown itself: what's under the levels that aren't is as lit as if they were.  That of a
// screen, if the room it's in may be looked into: it's on the highest storey that's shown there.
//
//////////////////////////////////////////////////////////////////////////
void CCityArea::AddLight(int32 x, int32 y, const SCityProp* psProp, SInt32Vec2 sCity)
{
	SInt32Vec2	sPlace;
	SInt32Vec3	sFine;
	SInt32Vec3	sCell;
	size		uiPicture;
	bool		bScreen;
	bool		bLamp;
	int32		iUnder;		//How far under it the ground is, or a screen's floor.

	bScreen = (GetScreenKind(psProp->uiProp) != SN_None) && ((psProp->uiState & PROP_BROKEN) == 0);
	bLamp = (GetLampReach(psProp->uiProp) > 0) && ((psProp->uiState & PROP_BROKEN) == 0);
	if (((psProp->uiState & PROP_GONE) != 0) || (!bScreen && !bLamp && !IsNeon(psProp->uiProp) && !IsSignal(psProp->uiProp)))
	{
		return;
	}
	sCell.Init(x, y, Greater(0, psProp->uiLevel - mpcGrid->GetGroundLevel(x, y)));
	if (bScreen && (sCell.z / LEVELS_IN_STOREY < (Lesser(GetLevelsAt(x, y), mpcGrid->GetLevels(x, y) - mpcGrid->GetGroundLevel(x, y)) - 1) / LEVELS_IN_STOREY))
	{
		return;
	}
	mpcStore->FindProp(x, y, psProp, &uiPicture, &sPlace);
	sFine = mpcGrid->GetPropPlace(x, y, psProp);
	sPlace.Init(sCity.x + sPlace.x, sCity.y + sPlace.y);
	iUnder = sFine.z - mpcGrid->GetGroundHeight(x, y) - PROP_FOOT;
	mcGlow.Add(uiPicture, sPlace, sFine, bScreen ? iUnder - sCell.z / LEVELS_IN_STOREY * LEVELS_IN_STOREY * PATTERN_SIZE : iUnder, sCell);
}


//////////////////////////////////////////////////////////////////////////
//
// Has it go down in steps from the back to the front, in areas that are
// shown after it.
//
//////////////////////////////////////////////////////////////////////////
void CCityArea::SetSteps(CCityRecords* pcRecords, CCityRooms* pcRooms) { mcSteps.Make(mpcGrid, pcRecords, pcRooms); }
void CCityArea::SetOpened(SInt32Vec2 sCell) { msOpened = sCell; }		//A game cell of the building that's looked down into, which counts while it's by the middle.


//////////////////////////////////////////////////////////////////////////
//
// The game cell whose floor is in the middle of the image, on the storey
// that what's there is on.  Its ground is as far below the middle as that's up.
// Somebody in a bed that's by the back wall of a building is over what's
// behind it, so ground that isn't the building's own gives way to what is, a
// game cell in front.  So does a street that's as high as the building, and another building that is, if it's known which is looked into.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityArea::GetMiddleShown(void)
{
	SInt32Vec2	sNorth;
	SInt32Vec2	sPlace;
	SInt32Vec2	sCell;
	SInt32Vec2	sFront;
	SInt32Vec2	sLevel;		//The first whose ground is as high as the area's,
	bool		bLevel;		//if there is one.
	int32		i;

	sNorth = GetPlace(0, 0, miGround + miStorey * LEVELS_IN_STOREY * PATTERN_SIZE + PROP_FOOT);
	sPlace.Init((int32)mpImage->GetWidth() / 2 - sNorth.x, (int32)mpImage->GetHeight() / 2 - sNorth.y);
	sCell.Init((sPlace.y * 2 + sPlace.x) / PICTURE_WIDTH, (sPlace.y * 2 - sPlace.x) / PICTURE_WIDTH);
	if ((abs(msOpened.x - sCell.x) <= 1) && (abs(msOpened.y - sCell.y) <= 1) && mpcGrid->IsInside(msOpened.x, msOpened.y) && (mpcGrid->GetGroundHeight(msOpened.x, msOpened.y) == miGround))
	{
		return msOpened;
	}
	sLevel = sCell;
	bLevel = false;
	for (i = 0; i < 4; i++)
	{
		sFront.Init(sCell.x + (i & 1), sCell.y + (i >> 1));
		if (!mpcGrid->IsInside(sFront.x, sFront.y) || (mpcGrid->GetGroundHeight(sFront.x, sFront.y) != miGround))
		{
			continue;
		}
		if (mcSteps.IsEmpty() || (mcSteps.GetIndex(sFront.x, sFront.y) != CITY_NONE))
		{
			return sFront;
		}
		sLevel = bLevel ? sLevel : sFront;
		bLevel = true;
	}
	return sLevel;
}


//////////////////////////////////////////////////////////////////////////
//
// Chooses the area and draws what stays as it is in it.
//
//////////////////////////////////////////////////////////////////////////
void CCityArea::Show(SInt32Vec2 sMiddle, int32 iLevels, SInt32Vec2 sOffset, int32 iGround, int32 iStorey)
{
	Choose(sMiddle, iLevels, sOffset, iGround, iStorey);
	Draw();
}


//////////////////////////////////////////////////////////////////////////
//
// Its pictures as they look now, with whatever goes about over them.
//
//////////////////////////////////////////////////////////////////////////
void CCityArea::Draw(CAreaOver* pcOver)
{
	if (pcOver == NULL)
	{
		mcGlow.GetHeadlights()->Clear();		//The vehicles that they're on aren't there either.
	}
	mcDrawer.Draw((uint32*)mpImage->GetData(), pcOver);
	mpImage->Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// Lists what an area has in it with a game cell in the middle of it, and iLevels of the
// city's levels over ground that's iGround high.  The steps are from what's in the middle on iStorey.  Every column that could be on the image is looked at:
// those below its bottom edge are in it by as much as they're tall, and
// what stands on them is, and those above its top edge by as much as they're
// deep if it's under the ground.
//
//////////////////////////////////////////////////////////////////////////
void CCityArea::Choose(SInt32Vec2 sMiddle, int32 iLevels, SInt32Vec2 sOffset, int32 iGround, int32 iStorey)
{
	SInt32Vec2	sCity;
	int32		iAcross;
	int32		iUp;
	int32		iDown;
	int32		iMost;		//Of the levels that there can be of anything in front of the middle, but for the ground's height.
	int32		x;
	int32		y;

	msMiddle = sMiddle;
	msOffset = sOffset;
	iLevels = (iLevels < 1) ? Greater(iLevels - ((iLevels & 1) ^ 1), CITY_AREA_DEEPEST) : iLevels;	//Always a storey that's looked down into.
	miLevels = iLevels;
	miGround = (iGround == CITY_AREA_OWN_GROUND) ? mpcGrid->GetGroundHeight(sMiddle.x, sMiddle.y) : iGround;
	miStorey = (iStorey == CITY_AREA_TOP_STOREY) ? (iLevels - 1) / LEVELS_IN_STOREY : iStorey;
	iMost = Greater(iLevels, 0);
	if (!mcSteps.IsEmpty() && !IsUnderGround() && (iLevels < CITY_AREA_ALL_LEVELS))
	{
		mcSteps.Find(GetMiddleShown(), iLevels, miGround);
		iMost += mcSteps.GetMostInFront() * LEVELS_IN_STOREY;
	}

	//How far x - y, and x + y to the back and to the front, can be from the middle's, in game cells.
	iAcross = (GetWidth() / 2 + abs(sOffset.x) + AREA_CROWN_WIDE) / CELL_HALF_WIDTH + 2;
	iUp = (GetHeight() / 2 + abs(sOffset.y) + CITY_HEIGHTS_MOST * FINE_HEIGHT) / CELL_HALF_HEIGHT + 3;
	iUp += IsUnderGround() ? GROUND_LEVELS_MOST * LEVEL_HEIGHT / CELL_HALF_HEIGHT : 0;
	iDown = (GetHeight() / 2 + abs(sOffset.y) + CITY_HEIGHTS_MOST * FINE_HEIGHT + (iMost + LEVELS_IN_STOREY / 2 + PROP_LEVELS) * LEVEL_HEIGHT + AREA_CROWN_HIGH) / CELL_HALF_HEIGHT + 3;

	sCity = GetPlace(0, 0, 0);
	mcGlow.Clear();
	masShown.ReInit();
	mcDrawer.Clear();
	mcGrass.Clear();
	for (y = Greater(0, sMiddle.y - (iUp + iAcross) / 2); y <= Lesser(mpcGrid->GetDepth() - 1, sMiddle.y + (iDown + iAcross) / 2); y++)
	{
		for (x = Greater(0, sMiddle.x + (y - sMiddle.y) - iAcross); x <= Lesser(mpcGrid->GetWidth() - 1, sMiddle.x + (y - sMiddle.y) + iAcross); x++)
		{
			AddColumn(x, y, sCity);
		}
	}
	mcDrawer.MakeWanted();
	mcGrass.FindWinds();
}


//////////////////////////////////////////////////////////////////////////
//
// A middle and its offset, moved by that many of the image's pixels, to
// the game cell whose ground is there then.  It's kept in the city.  The
// ground's height there isn't known before the cell is, so it's looked for
// a few times; whichever it ends at, the offset is from that one.  psPast is
// given how many pixels past the city's edge it would have gone.
//
//////////////////////////////////////////////////////////////////////////
void CCityArea::Move(SInt32Vec2* psMiddle, SInt32Vec2* psOffset, SInt32Vec2 sBy, SInt32Vec2* psPast)
{
	SInt32Vec2	sPlace;
	SInt32Vec2	sWanted;
	SInt32Vec2	sGround;
	SInt32Vec2	sParts;
	int32		iHeight;
	int32		i;

	sPlace = GetScreenPlace(psMiddle->x, psMiddle->y, mpcGrid->GetGroundHeight(psMiddle->x, psMiddle->y));
	sPlace.Init(sPlace.x + psOffset->x + sBy.x, sPlace.y + psOffset->y + sBy.y);
	iHeight = 0;
	for (i = 0; i < 4; i++)
	{
		//Along each side of the city, in parts of a game cell: a cell is as many as its picture is wide.
		iHeight = mpcGrid->GetGroundHeight(psMiddle->x, psMiddle->y);
		sGround.Init(sPlace.x, sPlace.y + CELL_HALF_HEIGHT + iHeight * FINE_HEIGHT);
		sParts.Init(sGround.y * 2 + sGround.x, sGround.y * 2 - sGround.x);
		sParts.Init(Greater(0, Lesser(sParts.x, mpcGrid->GetWidth() * PICTURE_WIDTH - 1)), Greater(0, Lesser(sParts.y, mpcGrid->GetDepth() * PICTURE_WIDTH - 1)));
		psMiddle->Init(sParts.x / PICTURE_WIDTH, sParts.y / PICTURE_WIDTH);
	}
	sWanted = sPlace;
	sPlace.Init((sParts.x - sParts.y) / 2, (sParts.x + sParts.y) / 4 - CELL_HALF_HEIGHT - iHeight * FINE_HEIGHT);
	sGround = GetScreenPlace(psMiddle->x, psMiddle->y, mpcGrid->GetGroundHeight(psMiddle->x, psMiddle->y));
	psOffset->Init(sPlace.x - sGround.x, sPlace.y - sGround.y);
	if (psPast != NULL)
	{
		psPast->Init(sWanted.x - sPlace.x, sWanted.y - sPlace.y);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same from psPast past the city's edge, and it may end up past it too: over the far edges, by as much as a building there that's iLevels
// high rises over them on the screen.  It's above somewhere in the city then, and never past the other edges.
//
//////////////////////////////////////////////////////////////////////////
void CCityArea::MoveOver(SInt32Vec2* psMiddle, SInt32Vec2* psOffset, SInt32Vec2* psPast, SInt32Vec2 sBy, int32 iLevels)
{
	SInt32Vec2	sPlace;
	int32		iHeight;
	int32		iAcross;
	int32		iEdge;		//How far down the far edge is there, with the ground as high as it is there.

	sBy.Init(sBy.x + psPast->x, sBy.y + psPast->y);
	sPlace = GetScreenPlace(psMiddle->x, psMiddle->y, mpcGrid->GetGroundHeight(psMiddle->x, psMiddle->y));
	sPlace.Init(sPlace.x + psOffset->x + sBy.x, sPlace.y + psOffset->y + sBy.y + CELL_HALF_HEIGHT);
	iAcross = Greater(1 - mpcGrid->GetDepth() * PICTURE_WIDTH / 2, Lesser(sPlace.x, mpcGrid->GetWidth() * PICTURE_WIDTH / 2 - 1));
	iHeight = (iAcross >= 0) ? mpcGrid->GetGroundHeight(iAcross / CELL_HALF_WIDTH, 0) : mpcGrid->GetGroundHeight(0, -iAcross / CELL_HALF_WIDTH);
	iEdge = abs(iAcross) / 2 - iHeight * FINE_HEIGHT;
	if ((iLevels <= 1) || (sPlace.y >= iEdge))
	{
		Move(psMiddle, psOffset, sBy);
		psPast->Init(0, 0);
		return;
	}
	Move(psMiddle, psOffset, SInt32Vec2(sBy.x + iAcross - sPlace.x, sBy.y + iEdge - sPlace.y));	//To below it, and then straight up.
	psPast->Init(0, Greater(-(iLevels - 1) * LEVEL_HEIGHT, sPlace.y - iEdge));
}

