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
#include "CityArea.h"


//////////////////////////////////////////////////////////////////////////
//
// Nothing is drawn until an area is shown.  iWidth is a multiple of 8.
//
//////////////////////////////////////////////////////////////////////////
void CCityArea::Init(CCityGrid* pcGrid, CPictureStore* pcStore, int32 iWidth, int32 iHeight, EBoard eBoard)
{
	CInt32Rect	cRect;

	PreInit();

	mpcGrid = pcGrid;
	mpcStore = pcStore;
	msMiddle.Init(0, 0);
	msOffset.Init(0, 0);
	miLevels = 0;
	meBoard = eBoard;
	mcDepths.Init(pcStore, iWidth, iHeight);
	mcGlow.Init(pcStore, iWidth, iHeight);
	masShown.Init();
	maCels.Init();

	cRect.Init(0, 0, iWidth, iHeight);
	mpSprites = OTMalloc<CSpriteMap>();
	mpImage = mpSprites->CreateViewportImage(LT_Transient, &cRect);
	mpMaps = OTMalloc<CMaps>(OTMalloc<CImageCelBlitterCache>(mpImage), mpImage);
	mpMaps->AddMap(mpSprites);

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
	M_Pointer(mpSprites);
	M_Pointer(mpMaps);
	M_Embedded(maCels);
	U_Data(SInt32Vec2, msMiddle);
	U_Data(SInt32Vec2, msOffset);
	U_Int32(miLevels);
	U_Enum(meBoard);
	U_Data(CAreaDepths, mcDepths);
	U_Data(CAreaGlow, mcGlow);
	U_Data(CArrayTemplate<SAreaPicture>, masShown);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityArea::Free(void)
{
	masShown.Kill();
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
int32 CCityArea::GetWidth(void) { return mcDepths.GetWidth(); }
int32 CCityArea::GetHeight(void) { return mcDepths.GetHeight(); }
int32 CCityArea::GetReach(void) { return mcDepths.GetWidth() / CELL_HALF_WIDTH + mcDepths.GetHeight() / CELL_HALF_HEIGHT; }	//Game cells: nothing further from its middle than this, either way, is on it.
size CCityArea::NumSprites(void) { return mpSprites->NumSprites(); }
CAreaDepths* CCityArea::GetDepths(void) { return &mcDepths; }
CAreaGlow* CCityArea::GetGlow(void) { return &mcGlow; }
size CCityArea::NumShown(void) const { return masShown.NumElements(); }
SAreaPicture* CCityArea::GetShown(size uiShown) { return masShown.Get(uiShown); }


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
	sPlace.x += (int32)mpImage->GetWidth() / 2 - sMiddle.x - msOffset.x;
	sPlace.y += (int32)mpImage->GetHeight() / 2 - CELL_HALF_HEIGHT - sMiddle.y - msOffset.y;
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CCityArea::GetCel(size uiPicture)
{
	Ptr<CImageCel>	pCel;

	while ((size)maCels.NumElements() <= uiPicture)
	{
		maCels.Add(NULL);
	}
	pCel = maCels.Get(uiPicture);
	if (pCel.IsNull())
	{
		pCel = OTMalloc<CImageCel>((meBoard == BD_Max) ? mpcStore->GetColours(uiPicture)->MakeImage(LT_Transient) : mpcStore->Get(uiPicture, meBoard)->MakeImage(LT_Transient, mpcStore->GetPalette(meBoard)));
		maCels.Set(uiPicture, pCel);
	}
	return pCel;
}


//////////////////////////////////////////////////////////////////////////
//
// A sprite, if any of it is on the image, for what's in a game cell.
// iDepth is that of the corner the picture's depths are from.  What's flat is as deep as the floor under it, so that
// whoever walks over it isn't in it.
//
//////////////////////////////////////////////////////////////////////////
void CCityArea::AddPicture(size uiPicture, SInt32Vec2 sPlace, int32 iDepth, SInt32Vec3 sCell, bool bFlat)
{
	SInt32Vec2		sSize;
	SAreaPicture	sShown;

	sSize = mpcStore->GetSize(uiPicture);
	if ((sPlace.y < (int32)mpImage->GetHeight()) && (sPlace.y + sSize.y > 0) && (sPlace.x < (int32)mpImage->GetWidth()) && (sPlace.x + sSize.x > 0))
	{
		mpSprites->AddSprite(GetCel(uiPicture), sPlace.x, sPlace.y);
		if (!bFlat)
		{
			mcDepths.Add(uiPicture, sPlace.x, sPlace.y, iDepth);
		}
		sShown.uiPicture = uiPicture;
		sShown.sPlace = sPlace;
		sShown.iDepth = iDepth;
		sShown.uiX = (uint16)sCell.x;
		sShown.uiY = (uint16)sCell.y;
		sShown.uiLevel = (uint16)Greater(0, sCell.z - mpcGrid->GetGroundLevel(sCell.x, sCell.y));
		masShown.Add(&sShown);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a level is the lower one of a storey that's looked down into:
// the highest that's shown, with more over it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityArea::IsCut(int32 x, int32 y, int32 iLevel)
{
	return ((miLevels % LEVELS_IN_STOREY) == 1) && (iLevel == mpcGrid->GetGroundLevel(x, y) + miLevels - 1) && (mpcGrid->GetPattern(x, y, iLevel + 1).uiPattern != PATTERN_AIR);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something hangs on the outside of a wall that's been cut off low
// and so isn't shown.  A balcony still is, as it's below that.
//
//////////////////////////////////////////////////////////////////////////
bool CCityArea::IsPropCut(int32 x, int32 y, const SCityProp* psProp)
{
	SInt32Vec2	sWall;
	SInt32Vec2	sPlace;
	size		uiPicture;
	int32		iUp;
	int32		iLevel;

	if (!IsOnWallFace(psProp->uiProp))
	{
		return false;
	}
	sWall = GetBeside(x, y, (ECitySide)(psProp->uiPlace >> PROP_TURN_SHIFT));
	if (!mpcGrid->IsInside(sWall.x, sWall.y))
	{
		return false;
	}
	iLevel = mpcGrid->GetGroundLevel(sWall.x, sWall.y) + miLevels - 1;
	iUp = mpcGrid->GetPropPlace(x, y, psProp).z - mpcGrid->GetGroundHeight(sWall.x, sWall.y) - (miLevels - 1) * PATTERN_SIZE;
	return (iUp >= 0) && IsCut(sWall.x, sWall.y, iLevel) && mpcStore->FindShownCell(sWall.x, sWall.y, iLevel, &uiPicture, &sPlace) && mpcStore->FindPart(&uiPicture, RP_Cut);
}


//////////////////////////////////////////////////////////////////////////
//
// Sprites for the levels of a column that are on the image, from its
// foundation up, and for what stands on each.  The levels shown are those
// from the ground.  What hangs on a building's wall is over the top of a
// lower column, and the near walls of a room are over what's in it.  A room
// that's looked down into has them cut off low.
//
//////////////////////////////////////////////////////////////////////////
void CCityArea::AddColumn(int32 x, int32 y, SInt32Vec2 sCity)
{
	SCityProp*	psProp;
	SInt32Vec2	sPlace;
	SInt32Vec2	sFront;
	SInt32Vec3	sFine;
	SInt32Vec3	sCell;
	size		uiPicture;
	size		uiFront;
	size		uiProps;
	int32		iLevels;
	int32		iLevel;
	int32		iTop;		//Past the last that isn't air.
	int32		iDepth;
	int32		iPropDepth;
	bool		bFront;
	bool		bCut;

	uiProps = mpcGrid->GetProps(x, y, &psProp);
	iLevels = mpcGrid->GetGroundLevel(x, y) + miLevels;
	iTop = mpcGrid->GetLevels(x, y);
	iDepth = (x + y) * PATTERN_SIZE * DEPTH_UNITS;
	for (iLevel = 0; (iLevel < iLevels) && ((uiProps > 0) || (iLevel < iTop)); iLevel++)
	{
		sCell.Init(x, y, iLevel);
		bFront = false;
		if ((iLevel < iTop) && mpcStore->FindShownCell(x, y, iLevel, &uiPicture, &sPlace))
		{
			sPlace.Init(sCity.x + sPlace.x, sCity.y + sPlace.y);
			sFront = sPlace;
			uiFront = uiPicture;
			bCut = IsCut(x, y, iLevel) && mpcStore->FindPart(&uiPicture, RP_Cut);
			bFront = (uiProps > 0) && (psProp->uiLevel == iLevel) && mpcStore->FindPart(&uiFront, bCut ? RP_CutFront : RP_Front);
			AddPicture(uiPicture, sPlace, iDepth, sCell);
		}
		while ((uiProps > 0) && (psProp->uiLevel == iLevel))
		{
			if (!IsPropCut(x, y, psProp))
			{
				mpcStore->FindProp(x, y, psProp, &uiPicture, &sPlace);
				sFine = mpcGrid->GetPropPlace(x, y, psProp);
				sPlace.Init(sCity.x + sPlace.x, sCity.y + sPlace.y);
				iPropDepth = (sFine.x + sFine.y) * DEPTH_UNITS;
				AddPicture(uiPicture, sPlace, iPropDepth, sCell, IsFlat(psProp->uiProp));
				if (meBoard == BD_Max)
				{
					mcGlow.Add(uiPicture, sPlace, iPropDepth, sFine.z - mpcGrid->GetGroundHeight(x, y) - PROP_FOOT);
				}
			}
			psProp++;
			uiProps--;
		}
		if (bFront)
		{
			AddPicture(uiFront, sFront, iDepth, sCell);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Draws the area with a game cell in the middle of it, and iLevels of the
// city's levels.  Every column that could be on the image is looked at:
// those below its bottom edge are in it by as much as they're tall, and
// what stands on them is.
//
//////////////////////////////////////////////////////////////////////////
bool CCityArea::Show(SInt32Vec2 sMiddle, int32 iLevels, SInt32Vec2 sOffset)
{
	SInt32Vec2	sCity;
	int32		iAcross;
	int32		iUp;
	int32		iDown;
	int32		x;
	int32		y;

	msMiddle = sMiddle;
	msOffset = sOffset;
	miLevels = iLevels;

	//How far x - y, and x + y to the back and to the front, can be from the middle's, in game cells.
	iAcross = ((int32)mpImage->GetWidth() / 2 + abs(sOffset.x)) / CELL_HALF_WIDTH + 2;
	iUp = ((int32)mpImage->GetHeight() / 2 + abs(sOffset.y) + CITY_HEIGHTS_MOST * FINE_HEIGHT) / CELL_HALF_HEIGHT + 3;
	iDown = ((int32)mpImage->GetHeight() / 2 + abs(sOffset.y) + CITY_HEIGHTS_MOST * FINE_HEIGHT + (iLevels + PROP_LEVELS) * LEVEL_HEIGHT) / CELL_HALF_HEIGHT + 3;

	sCity = GetPlace(0, 0, 0);
	mcDepths.Clear();
	mcGlow.Clear();
	masShown.ReInit();
	mpSprites->Clear();
	mpSprites->BeginChange();
	for (y = Greater(0, sMiddle.y - (iUp + iAcross) / 2); y <= Lesser(mpcGrid->GetDepth() - 1, sMiddle.y + (iDown + iAcross) / 2); y++)
	{
		for (x = Greater(0, sMiddle.x + (y - sMiddle.y) - iAcross); x <= Lesser(mpcGrid->GetWidth() - 1, sMiddle.x + (y - sMiddle.y) + iAcross); x++)
		{
			AddColumn(x, y, sCity);
		}
	}
	mpSprites->EndChange();

	mpImage->Black();
	if (!mpMaps->CreateCelBlitters() || !mpMaps->Blit(false))
	{
		return false;
	}
	mcGlow.Make(&mcDepths);
	mcGlow.Draw(mpImage);
	return true;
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

