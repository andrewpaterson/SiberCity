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
class CSwingSeats;
class CImage;


#define PREVIEW_WIDTH		92		//A good deal more than someone's own picture, for a double bed to be all on it,
#define PREVIEW_HEIGHT		92		//and a bunk bed.
#define PREVIEW_ON_MOST		2		//Props of what somebody's on, each in a game cell of its own: a bed's head and its foot.
#define PREVIEW_FEET_X		(PERSON_FEET_X + (PREVIEW_WIDTH - PERSON_PICTURE_WIDTH) / 2)	//Of whoever isn't on anything.
#define PREVIEW_FEET_Y		(PERSON_FEET_Y + (PREVIEW_HEIGHT - PERSON_PICTURE_HEIGHT) / 2)


//One prop of what somebody's on.
struct SPreviewOn
{
	size			uiPicture;		//The store's of it, ON_NONE for the seat of a swing,
	CDepthPicture	cDepths;		//and how near each of its pixels is,
	CColourPicture*	pcSeat;			//or the seat, which is all as near as iNear.  NULL for anything else.
	SInt32Vec2		sFrom;			//Where the first of it that's drawn is on that,
	SInt32Vec2		sTo;			//and just past the last.
	SInt32Vec2		sAt;			//The picture's upper left, with where the city's northern corner is on the screen as 0,
	int32			iNear;			//and how near it is.
};


//Someone by themselves, as they are in the city: turned as they're turned there, in what they've on, if that's nothing too, in
//the light of the signs they're near and with the seat or the bed that they're on.
class CPersonPreview
{
protected:
	CCityGrid*		mpcGrid;
	CPictureStore*	mpcStore;
	CSwingSeats*	mpcSeats;
	SPreviewOn		masOn[PREVIEW_ON_MOST];		//What somebody was last on,
	int32			miOn;			//and how many of those it is: 0 when they're on nothing.

	SPersonPicture*	mpsPerson;		//Who's to be drawn: NULL for nobody,
	SInt32Vec2		msPerson;		//their picture's upper left, with where the city's northern corner is on the screen as 0,
	int32			miPerson;		//and how near they are.
	bool			mbThrough;		//Whether they're seen through what they're on, as they're in it or it hides them.
	SInt32Vec2		msCorner;		//The preview's upper left, there too,
	SInt32Vec2		msFoot;			//and the middle of the light on the ground.

public:
	void	Init(CCityGrid* pcGrid, CPictureStore* pcStore, CSwingSeats* pcSeats);
	void	Kill(void);

	void	Draw(Ptr<CImage> pImage, Ptr<CCityArea> pArea, SPersonShown* psPerson, SPersonPicture* psPicture, int32 iNearer, bool bLit, ARGB32 sBackground);

protected:
	SCityProp*	FindOn(SPersonShown* psPerson, SInt32Vec2* psCell);
	void	SetOn(SPersonShown* psPerson);
	void	AddOn(SInt32Vec2 sCell, SCityProp* psProp);
	void	AddSeat(SPersonShown* psPerson, SInt32Vec2 sCell, SCityProp* psProp);
	void	KeepOn(SPreviewOn* psOn, size uiPicture);
	int32	GetDepthOn(SPreviewOn* psOn, SInt32Vec2 sAt);
	bool	IsHidden(void);
	int32	GetOnDepth(SInt32Vec2 sPoint, int32* piOn);
	int32	GetPersonDepth(int32 x, int32 y);
	void	SetCorner(SPersonShown* psPerson, SInt32Vec2 sFeet);
	ARGB32	GetPixel(Ptr<CCityArea> pArea, SInt32Vec2 sPoint, bool bLit, ARGB32 sGround);
};


Ptr<CImage>	MakePreviewImage(ARGB32 sBackground);
SInt32Vec2	GetWalkScreenPlace(SInt32Vec3 sPlace);


#endif // __PERSON_PREVIEW_H__

