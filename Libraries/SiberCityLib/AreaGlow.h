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
#ifndef __AREA_GLOW_H__
#define __AREA_GLOW_H__
#include "AreaDepths.h"
#include "RunPicture.h"


//What a sign gives off, found once from its picture.
struct SSignLight
{
	bool		bLooked;
	bool		bLit;
	SInt32Vec2	sMiddle;		//Of what's lit, on its picture.
	SInt32Vec2	sHalf;			//How far that goes each way.
	int32		iDepth;			//The middle's, from the picture's corner in DEPTH_UNITS.
	int32		iReach;			//In fine cells, how far it's seen on what's round it.
	int32		iMost;			//The most it lights anything, of 255.
	int32		aiColour[3];	//Red, green and blue, the most of them 255.
	uint8		uiTurn;			//The side of its game cell that it shines away from is this one.
};


//One of them in an area.
struct SAreaLight
{
	size		uiPicture;
	SInt32Vec2	sPlace;			//Its picture's upper left on the area.
	int32		iDepth;
	int32		iGround;		//How far under the bottom of the picture's prop the ground is, in fine cells.
};


//Where a sign in an area lights things.  How far things are from it is in GLOW_PARTS of a fine cell.
struct SGlowReach
{
	SSignLight*	psSign;
	SInt32Vec2	sMiddle;		//On the area.
	int32		iSquare;		//How far it reaches, squared.
	bool		bGround;		//It's over ground that it's seen in,
	int32		iGround;		//which is this far up from its middle: less than 0.
	int32		iMirror;		//How far down the screen from the sign what's seen of it in the ground is.
};


//The light that the signs in an area shed on what's near them: the wall they hang on, whoever goes by, and the wet ground
//in front, which they're seen in upside down.  It isn't part of any picture, so a wall's is the same wherever it is.
class CAreaGlow
{
protected:
	CPictureStore*					mpcStore;
	int32							miWidth;
	int32							miHeight;
	CArrayTemplate<SSignLight>		masSigns;		//By the store's pictures.
	CArrayTemplate<SAreaLight>		masLights;
	CArrayTemplate<uint8>			mauiLight;		//Red, green and blue for every pixel.

public:
	void			Init(CPictureStore* pcStore, int32 iWidth, int32 iHeight);
	void			Kill(void);

	void			Clear(void);
	void			Add(size uiPicture, SInt32Vec2 sPlace, int32 iDepth, int32 iGround);
	void			MakeRows(CAreaDepths* pcDepths, int32 iTop, int32 iEnd);
	void			LightRows(const SAreaRows* psRows, bool bBlueFirst);
	void			Light(int32 x, int32 y, ARGB32* psColour);

	size			NumLights(void) const;

protected:
	SSignLight*		GetSign(size uiPicture);
	void			LookAt(SSignLight* psSign, size uiPicture);
	int32			GetLightAt(SGlowReach* psReach, int32 iNear, int32 x, int32 y);
	void			Shed(SAreaLight* psLight, CAreaDepths* pcDepths, int32 iTop, int32 iEnd);
	int32			GetReflection(SSignLight* psSign, int32 iAside, int32 iDown, int32 y);
};


#endif // __AREA_GLOW_H__

