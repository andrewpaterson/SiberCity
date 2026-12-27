/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __STAGE_PICTURE_H__
#define __STAGE_PICTURE_H__
#include "SiberCityLib/PeoplePictures.h"
#include "PersonStage.h"


//Somebody on a stage, with a floor of lines under them, in the city's own pixels: a bright line at the edge of each game cell
//and thin ones that quarter it.  Everything's rounded to a pixel as the city rounds it, so feet that slip on the lines
//slip on the city's floors.
//
//The floor's nearly black, or a bright colour that's as little like anything on whoever's there as can be.
//
//Either the floor moves and they stay in the middle, or it's still and they walk across it, and come in again on the
//other side.
class CStagePicture
{
protected:
	CPeoplePictures		mcPeople;
	CColourPicture		mcPicture;
	SInt32Vec2			msCamera;		//What's in the middle of a floor that's still, in WALK_UNITS.
	bool				mbFloorMoves;
	bool				mbStandsOut;	//The floor's a colour that they aren't.
	SPersonWear			msWear;			//Whom the colour was chosen for,
	ARGB32				msBackground;	//and what it is.

public:
	void				Init(const char* szDirectory);
	void				Kill(void);

	void				SetSize(int32 iWidth, int32 iHeight);
	SInt32Vec2			GetSize(void);
	void				SetFloorMoves(bool bMoves);
	bool				IsFloorMoving(void);
	void				SetStandsOut(bool bStandsOut);
	bool				IsStandingOut(void);
	void				Restart(void);

	void				Draw(CPersonStage* pcStage);
	Ptr<CImage>			MakeImage(void);
	void				CopyTo(Ptr<CImage> pImage);
	const char*			GetProblems(void);
	CPersonPaintings*	GetPaintings(void);

protected:
	void				ChooseBackground(const SPersonWear* psWear);
	uint32				GetLikeness(SPersonPicture* psPicture, ARGB32 sColour);
	void				MoveCamera(SInt32Vec3 sPlace);
	SInt32Vec2			GetPixel(SInt32Vec3 sPlace);
	void				DrawFloor(void);
	void				DrawFloorLine(int32 iAt, int32 iSide, int32 iTo, ARGB32 sColour);
	void				DrawSeat(SStageSeat* psSeat);
	void				DrawLine(SInt32Vec3 sFrom, SInt32Vec3 sTo, ARGB32 sColour);
	void				DrawPerson(CPersonStage* pcStage);
	void				SetPixel(int32 x, int32 y, ARGB32 sColour);
};


#endif // __STAGE_PICTURE_H__

