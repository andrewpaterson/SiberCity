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
#ifndef __WORK_PICTURES_H__
#define __WORK_PICTURES_H__
#include "ColourPicture.h"
#include "Guide.h"
#include "OutsiderWork.h"
#include "PictureStore.h"


//What's drawn at a COutsiderWork beside whoever's there.
enum EWorkPicture
{
	JP_Panes,		//Where a cab or a wheelhouse is seen into: only there is whoever's in it drawn.  Not a cradle's.
	JP_Back,		//A cradle's behind whoever's in it, without its ropes,
	JP_Front,		//and in front of them.
	JP_Max,
};


#define CRADLE_ROPES		2


struct SCabPane;


struct SWorkPicture
{
	CColourPicture	cColours;
	CDepthPicture	cDepths;	//From the prop's corner, and MOVER_DEPTH_MIDDLE more.
	SInt32Vec2		sCorner;	//Where its upper left is from the prop's north west and lowest corner, on the screen.
};


//Where one of them is there, from the prop's corner in WALK_UNITS.
struct SWorkPlace
{
	SInt32Vec3	sFeet;		//Or under their hips, if they sit.
	uint8		uiFacing;	//ECitySide.
};


//Taken from the props' own pictures as they're loaded, so that a cab or a cradle with nobody in it looks as it was painted.
class CWorkPictures
{
protected:
	SWorkPicture	maaasPictures[OJ_Max][PATTERN_TURNS][JP_Max];
	CColourPicture	mcRope;
	CPropTable*		mpcProps;

public:
	void			Init(CPictureStore* pcStore, CPropTable* pcProps);
	void			Kill(void);

	SWorkPicture*	Get(uint8 uiKind, uint8 uiTurn, EWorkPicture ePicture);
	CColourPicture*	GetRope(void);
	bool			IsSeenInto(uint8 uiKind, uint8 uiTurn);
	SWorkPlace		GetPlace(uint8 uiKind, uint8 uiTurn);
	SInt32Vec3		GetRopeFoot(uint8 uiTurn, int32 iRope);

protected:
	void			MakePanes(CPropPictures* pcPictures, uint8 uiKind, uint8 uiTurn);
	bool			AddPane(CPropPictures* pcPictures, uint8 uiKind, uint8 uiTurn, const SCabPane* psPane, SWorkPicture* psDest, bool bAnyColour);
	void			MakeCradle(CPropPictures* pcPictures, uint8 uiTurn);
	ARGB32			GetPainted(CPropPictures* pcPictures, uint8 uiKind, uint8 uiTurn, SInt32Vec2 sPixel);
	SInt32Vec3		Turn(uint8 uiKind, uint8 uiTurn, SInt32Vec3 sModel);
};


#endif // __WORK_PICTURES_H__

