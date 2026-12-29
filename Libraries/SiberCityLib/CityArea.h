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
#ifndef __CITY_AREA_H__
#define __CITY_AREA_H__
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "SupportLib/ImageCel.h"
#include "SupportLib/Maps.h"
#include "SupportLib/SpriteMap.h"
#include "AreaDepths.h"
#include "AreaGlow.h"
#include "AreaSteps.h"
#include "PictureStore.h"


#define CITY_AREA_ALL_LEVELS	41		//The tallest building's storeys and its roof.
#define CITY_AREA_OWN_GROUND	-1		//The levels are counted from the ground in the middle.


//One picture that's on an area.
struct SAreaPicture
{
	size			uiPicture;		//The store's.
	SInt32Vec2		sPlace;			//Its upper left on the area.
	int32			iDepth;			//Of the corner its depths are from.
	uint16			uiX;			//The game cell it's in.
	uint16			uiY;
	uint16			uiLevel;		//From the ground's.
};


//One area of a city as it's seen, drawn once onto an image when it's chosen (Show).  Each game cell in it is a sprite in
//a CSpriteMap, the farthest first so that the nearer ones cover them, and so is each prop, after what it stands on.
//
//The sprite map knows nothing of the city: where a game cell is on the image is worked out here (Guide.h's screen
//places), and what stands in front of what is the grid's to say (CCityGrid::GetInFront).
//
//The ground isn't all as high, and the city's cut off at one height: so many levels over one place's ground.  Each column is cut
//at whichever of its own storeys is nearest that, so that a storey's never cut through, and its ground floor's always shown.
//
//With SetSteps it goes down in steps instead, from the back to the front (CAreaSteps).
class CCityArea : public CObject
{
CONSTRUCTABLE(CCityArea);
DESTRUCTABLE(CCityArea);
protected:
	CCityGrid*			mpcGrid;		//Neither is an object, and both outlive the area.
	CPictureStore*		mpcStore;
	Ptr<CImage>			mpImage;
	Ptr<CSpriteMap>		mpSprites;
	Ptr<CMaps>			mpMaps;
	CArray<CImageCel>	maCels;			//By the store's pictures, NULL until one is first seen.
	CArray<CImageCel>	maPieces;		//PROP_PIECES for each split of the store's props, the same.
	CAreaDepths			mcDepths;		//Not an object, nor is
	CAreaGlow			mcGlow;			//the signs' light, which there's none of in a board's colours.
	CArrayTemplate<SAreaPicture>	masShown;	//The farthest first.
	SInt32Vec2			msMiddle;		//The game cell in the middle of it,
	SInt32Vec2			msOffset;		//and how many pixels right of that and below it the image's own middle is.
	int32				miLevels;		//How many levels of the city are drawn, so that what's under the rest can be seen,
	int32				miGround;		//and the height of the ground that they're over, in fine cells.
	CAreaSteps			mcSteps;		//Empty if it's all cut off at the one height.
	EBoard				meBoard;		//In whose colours it is, or BD_Max for full colour.

public:
	void			Init(CCityGrid* pcGrid, CPictureStore* pcStore, int32 iWidth, int32 iHeight, EBoard eBoard = BD_SFT65);
	void			Class(void) override;
	void			Free(void) override;

	bool			Save(CObjectWriter* pcFile) override;
	bool			Load(CObjectReader* pcFile) override;

	void			SetSteps(CCityRecords* pcRecords, CCityRooms* pcRooms);
	bool			Show(SInt32Vec2 sMiddle, int32 iLevels, SInt32Vec2 sOffset = SInt32Vec2(0, 0), int32 iGround = CITY_AREA_OWN_GROUND);
	void			Move(SInt32Vec2* psMiddle, SInt32Vec2* psOffset, SInt32Vec2 sBy, SInt32Vec2* psPast = NULL);
	Ptr<CImage>		GetImage(void) const;
	SInt32Vec2		GetMiddle(void) const;
	SInt32Vec2		GetOffset(void) const;
	int32			GetLevels(void) const;
	int32			GetLevelsAt(int32 x, int32 y);
	int32			GetWidth(void);
	int32			GetHeight(void);
	int32			GetReach(void);
	size			NumSprites(void);
	CAreaDepths*	GetDepths(void);
	CAreaGlow*		GetGlow(void);
	size			NumShown(void) const;
	SAreaPicture*	GetShown(size uiShown);
	SInt32Vec2		GetPlace(int32 x, int32 y, int32 iFineHeight);
	SInt32Vec2		GetMiddleShown(void);
	SAreaPicture*	FindShownAt(SInt32Vec2 sPoint);
	SCityProp*		FindPropOf(const SAreaPicture* psShown);
	bool			IsLadderCut(int32 x, int32 y, const SCityProp* psProp);
	bool			IsPropCut(int32 x, int32 y, const SCityProp* psProp);
	bool			IsFlightCut(int32 x, int32 y, const SCityProp* psProp);
	bool			IsUnderSlope(int32 x, int32 y);

protected:
	bool			IsCut(int32 x, int32 y, int32 iLevel);
	bool			FindWall(int32 x, int32 y, const SCityProp* psProp, SInt32Vec2* psWall, int32* piUp);
	bool			IsWallCut(SInt32Vec2 sWall, int32 iUp);
	bool			IsWallLower(int32 x, int32 y, const SCityProp* psProp);
	bool			IsRoadCut(int32 x, int32 y, int32 iLevel);
	void			AddColumn(int32 x, int32 y, SInt32Vec2 sCity);
	void			AddFarWalls(int32 x, int32 y, int32 iLevel, SInt32Vec2 sCity);
	bool			AddProp(int32 x, int32 y, const SCityProp* psProp, int32 iLevel, SInt32Vec2 sCity);
	void			AddLight(int32 x, int32 y, const SCityProp* psProp, SInt32Vec2 sCity);
	int32			GetSplitLevel(int32 x, int32 y, const SCityProp* psProp);
	bool			IsOnImage(size uiPicture, SInt32Vec2 sPlace);
	void			AddShown(size uiPicture, SInt32Vec2 sPlace, int32 iDepth, SInt32Vec3 sCell);
	void			AddPicture(size uiPicture, SInt32Vec2 sPlace, int32 iDepth, SInt32Vec3 sCell, bool bFlat = false);
	Ptr<CImageCel>	GetCel(size uiPicture);
	Ptr<CImageCel>	GetPieceCel(size uiPicture, size uiSplit, int32 iPiece);
};


#endif // __CITY_AREA_H__

