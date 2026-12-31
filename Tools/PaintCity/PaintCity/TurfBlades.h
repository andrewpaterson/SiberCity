/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __TURF_BLADES_H__
#define __TURF_BLADES_H__
#include "BaseLib/ArrayInt.h"
#include "SiberCityLib/GroundBlades.h"
#include "Grounds.h"
#include "Sheet.h"


#define BLADE_NOWHERE	-1000


//A pixel of a slab or a bank, or of what's round it that a blade from it can go over.
struct SBladePlace
{
	SPaint	sPlain;		//The ground with no blade there, and
	SPaint	sPainted;	//as it's painted.
	bool	bOn;		//It's of the picture itself, and not round it.
	bool	bGreen;		//Grass can grow there, and it isn't bare earth.
	int32	iFootX;		//The foot of the blade that it's in, or BLADE_NOWHERE.
	int32	iFootY;
};


//The blades of a slab or of one turn of a bank of grass, taken out of what was painted, for the game to lean in the wind.
//
//A blade is what's joined together and is lighter or darker than the ground. Blades one over another are joined too, so that's cut every so many
//rows. Each has its foot in the middle of its lowest row, and only those whose foot is on the picture, on grass, are its own: they're whole, whatever
//they go over, and so what's laid beside the slab is seen behind them.
class CTurfBlades
{
protected:
	SBladePlace*	masPlaces;
	int32			miLong;		//The rows of the longest blade.
	int32			miWidth;	//The picture's, and
	int32			miHeight;
	int32			miAcross;	//with what's round it.
	int32			miDown;

public:
	void			Init(int32 iLong, int32 iWidth, int32 iHeight);
	void			Kill(void);

	SBladePlace*	Get(int32 x, int32 y);			//From BLADES_BESIDE and BLADES_ABOVE before the picture's corner.
	void			Find(void);						//After every place has been set.
	void			AddFlower(int32 x, int32 y, const SPaint& sPaint);		//It nods with its blade, or on a stalk that isn't seen.
	SPaint			GetGround(int32 x, int32 y);	//What's under the blades.
	void			Draw(CSheet* pcSheet, int32 iLeft, SInt32Vec2 sFrom, SInt32Vec2 sSize);		//As CBlades reads it, that much of the picture as if it were all of one.
	bool			Save(const char* szFileName);	//All of it, on a sheet of its own.

protected:
	bool			IsBlade(int32 x, int32 y);
	void			FindJoined(CArrayInt* paiJoined, int32 iFirst, bool* pabSeen);
	void			SetFeet(CArrayInt* paiJoined);
	bool			IsGrowing(SBladePlace* psPlace);
};


#endif // __TURF_BLADES_H__

