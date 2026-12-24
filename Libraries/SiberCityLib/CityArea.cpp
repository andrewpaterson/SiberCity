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
	size		ui;

	PreInit();

	mpcGrid = pcGrid;
	mpcStore = pcStore;
	msMiddle.Init(0, 0);
	miLevels = 0;
	meBoard = eBoard;
	mcDepths.Init(pcStore, iWidth, iHeight);
	maCels.Init();
	for (ui = 0; ui < pcStore->NumPictures(); ui++)
	{
		maCels.Add(NULL);
	}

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
	U_Int32(miLevels);
	U_Enum(meBoard);
	U_Data(CAreaDepths, mcDepths);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityArea::Free(void)
{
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
int32 CCityArea::GetLevels(void) const { return miLevels; }
size CCityArea::NumSprites(void) { return mpSprites->NumSprites(); }
CAreaDepths* CCityArea::GetDepths(void) { return &mcDepths; }


//////////////////////////////////////////////////////////////////////////
//
// Where the northern corner of a game cell's ground is on the image, at a
// height: the middle cell's own is half way across it and down it.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityArea::GetPlace(int32 x, int32 y, int32 iFineHeight)
{
	SInt32Vec2	sPlace;
	SInt32Vec2	sMiddle;

	sPlace = GetScreenPlace(x, y, iFineHeight);
	sMiddle = GetScreenPlace(msMiddle.x, msMiddle.y, mpcGrid->GetGroundHeight(msMiddle.x, msMiddle.y));
	sPlace.x += (int32)mpImage->GetWidth() / 2 - sMiddle.x;
	sPlace.y += (int32)mpImage->GetHeight() / 2 - CELL_HALF_HEIGHT - sMiddle.y;
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CCityArea::GetCel(size uiPicture)
{
	Ptr<CImageCel>	pCel;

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
// Sprites for the levels of a column that are on the image, from its
// foundation up.  The levels shown are those from the ground.
//
//////////////////////////////////////////////////////////////////////////
void CCityArea::AddColumn(int32 x, int32 y)
{
	SCityPicture*	psPicture;
	STurnedPattern	sPattern;
	SInt32Vec2		sPlace;
	int32			iTop;
	int32			iHeight;
	int32			iLevels;
	int32			iLevel;

	sPlace = GetPlace(x, y, mpcGrid->GetBase(x, y));
	iLevels = Lesser(mpcGrid->GetGroundLevel(x, y) + miLevels, mpcGrid->GetLevels(x, y));
	for (iLevel = 0; iLevel < iLevels; iLevel++)
	{
		sPattern = mpcGrid->GetPattern(x, y, iLevel);
		if (sPattern.uiPattern != PATTERN_AIR)
		{
			iHeight = GetPictureHeight(mpcGrid->GetSlope(x, y));
			iTop = sPlace.y - iLevel * LEVEL_HEIGHT + 2 * CELL_HALF_HEIGHT - iHeight;
			if ((iTop < (int32)mpImage->GetHeight()) && (iTop + iHeight > 0))
			{
				psPicture = mpcStore->FindPicture(sPattern.uiPattern, sPattern.uiTurn, mpcGrid->GetSlope(x, y));
				mpSprites->AddSprite(GetCel(mpcStore->GetIndex(psPicture)), sPlace.x - CELL_HALF_WIDTH, iTop);
				mcDepths.Add(mpcStore->GetIndex(psPicture), sPlace.x - CELL_HALF_WIDTH, iTop, (x + y) * PATTERN_SIZE * DEPTH_UNITS);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Draws the area with a game cell in the middle of it, and iLevels of the
// city's levels.  Every column that could be on the image is looked at:
// those below its bottom edge are in it by as much as they're tall.
//
//////////////////////////////////////////////////////////////////////////
bool CCityArea::Show(SInt32Vec2 sMiddle, int32 iLevels)
{
	int32	iAcross;
	int32	iUp;
	int32	iDown;
	int32	x;
	int32	y;

	msMiddle = sMiddle;
	miLevels = iLevels;

	//How far x - y, and x + y to the back and to the front, can be from the middle's, in game cells.
	iAcross = (int32)mpImage->GetWidth() / 2 / CELL_HALF_WIDTH + 2;
	iUp = ((int32)mpImage->GetHeight() / 2 + CITY_HEIGHTS_MOST * FINE_HEIGHT) / CELL_HALF_HEIGHT + 3;
	iDown = ((int32)mpImage->GetHeight() / 2 + CITY_HEIGHTS_MOST * FINE_HEIGHT + iLevels * LEVEL_HEIGHT) / CELL_HALF_HEIGHT + 3;

	mcDepths.Clear();
	mpSprites->Clear();
	mpSprites->BeginChange();
	for (y = Greater(0, sMiddle.y - (iUp + iAcross) / 2); y <= Lesser(mpcGrid->GetDepth() - 1, sMiddle.y + (iDown + iAcross) / 2); y++)
	{
		for (x = Greater(0, sMiddle.x + (y - sMiddle.y) - iAcross); x <= Lesser(mpcGrid->GetWidth() - 1, sMiddle.x + (y - sMiddle.y) + iAcross); x++)
		{
			AddColumn(x, y);
		}
	}
	mpSprites->EndChange();

	mpImage->Black();
	return mpMaps->CreateCelBlitters() && mpMaps->Blit(false);
}

