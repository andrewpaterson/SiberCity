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
#ifndef __PERSON_PREVIEW_H__
#define __PERSON_PREVIEW_H__
#include "PeoplePictures.h"
#include "PeopleShown.h"


class CCityArea;
class CImage;


#define PREVIEW_WIDTH		72		//A little more than someone's own picture, for a double bed to be all on it,
#define PREVIEW_HEIGHT		80		//and a bunk bed.
#define PREVIEW_FEET_X		(PERSON_FEET_X + (PREVIEW_WIDTH - PERSON_PICTURE_WIDTH) / 2)	//Of whoever isn't on anything.
#define PREVIEW_FEET_Y		(PERSON_FEET_Y + (PREVIEW_HEIGHT - PERSON_PICTURE_HEIGHT) / 2)


//Someone by themselves, as they are in the city: turned as they're turned there, in what they've on, if that's nothing too, in
//the light of the signs they're near and with the seat or the bed that they're on.
class CPersonPreview
{
protected:
	CCityGrid*		mpcGrid;
	CPictureStore*	mpcStore;
	size			muiOn;			//The store's picture of what somebody was last on,
	CDepthPicture	mcOnDepths;		//and how near each of its pixels is.
	SInt32Vec2		msOnFrom;		//Where the first of it that's drawn is on that,
	SInt32Vec2		msOnTo;			//and just past the last.

	SPersonPicture*	mpsPerson;		//Who's to be drawn: NULL for nobody,
	SInt32Vec2		msPerson;		//their picture's upper left, with where the city's northern corner is on the screen as 0,
	int32			miPerson;		//and how near they are.
	bool			mbOn;			//Whether there's something that they're on,
	bool			mbThrough;		//and they're seen through it, as they're in it or it hides them,
	SInt32Vec2		msOn;			//and the same of that.
	int32			miOn;
	SInt32Vec2		msCorner;		//The preview's upper left, there too,
	SInt32Vec2		msFoot;			//and the middle of the light on the ground.

public:
	void	Init(CCityGrid* pcGrid, CPictureStore* pcStore);
	void	Kill(void);

	void	Draw(Ptr<CImage> pImage, Ptr<CCityArea> pArea, SPersonShown* psPerson, SPersonPicture* psPicture, int32 iNearer, bool bLit, ARGB32 sBackground);

protected:
	SCityProp*	FindOn(SPersonShown* psPerson, SInt32Vec2* psCell);
	void	SetOn(SPersonShown* psPerson);
	void	KeepOn(size uiPicture);
	bool	IsHidden(void);
	int32	GetOnDepth(SInt32Vec2 sAt);
	int32	GetPersonDepth(int32 x, int32 y);
	void	SetCorner(SPersonShown* psPerson, SInt32Vec2 sFeet);
	ARGB32	GetPixel(Ptr<CCityArea> pArea, SInt32Vec2 sPoint, bool bLit, ARGB32 sGround);
};


Ptr<CImage>	MakePreviewImage(ARGB32 sBackground);
SInt32Vec2	GetWalkScreenPlace(SInt32Vec3 sPlace);


#endif // __PERSON_PREVIEW_H__

