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
#ifndef __LIVE_FLAMES_H__
#define __LIVE_FLAMES_H__
#include "ColourPicture.h"
#include "FlameField.h"


#define LIVE_FLAMES_MOST	32		//More than are ever seen at once.
#define LIVE_FLAME_FOOT		4		//How far down the front of what it's in it goes, from its sides.
#define LIVE_FLAME_WIDTH	124		//What burns is in its middle, and there's room for the sparks that leave the field.
#define LIVE_FLAME_OVER		8
#define LIVE_FLAME_HEIGHT	(LIVE_FLAME_OVER + FLAME_FIELD_HEIGHT + LIVE_FLAME_FOOT)


//One thing that's burning, and how it looks now.
struct SLiveFlame
{
	uint32			uiOwn;
	int32			iTick;		//When it was last seen.
	CFlameField		cField;
	CColourPicture	cPicture;
};


//Where one is on the area.
struct SFlameSeen
{
	uint32		uiOwn;		//There may be more than one with the same flame.
	SLiveFlame*	psFlame;
	SInt32Vec2	sCorner;	//Of its field,
	SInt32Vec2	sPicture;	//and of its picture.
	int32		iDepth;
};


//The flames that are seen, each with air of its own that goes on for as long as somebody's looking.  Those that aren't seen
//cost nothing, and stay as they were until there's a new one that needs the room.
class CLiveFlames
{
protected:
	SLiveFlame*					mapsFlames[LIVE_FLAMES_MOST];
	int32						miFlames;
	CArrayTemplate<SFlameSeen>	masSeen;		//This time.

public:
	void			Init(void);
	void			Kill(void);

	SLiveFlame*		Get(uint32 uiOwn, int32 iTick, SFloat32Vec2 sWind = SFloat32Vec2(0.0f, 0.0f));	//In pixels a second, aside and up.
	int32			NumFlames(void);

	void			ClearSeen(void);
	void			AddSeen(SFlameSeen* psSeen);
	SFlameSeen*		FindSeen(uint32 uiOwn);

protected:
	SLiveFlame*		Find(uint32 uiOwn, int32 iTick, SFloat32Vec2 sWind);
	void			Draw(SLiveFlame* psFlame);
};


#endif // __LIVE_FLAMES_H__

