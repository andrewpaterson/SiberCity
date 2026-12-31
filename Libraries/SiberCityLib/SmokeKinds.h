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
#ifndef __SMOKE_KINDS_H__
#define __SMOKE_KINDS_H__
#include "BaseLib/PrimitiveTypes.h"


#define SMOKE_PUFFS			100		//The most that a plume has.
#define SMOKE_TONES			257
#define SMOKE_STEAM_TONE	170


enum ESmokeKind
{
	SO_Steam,		//Of vents.
	SO_White,		//Of chimneys.
	SO_Wood,		//Of wood that burns in an oil drum: soft and grey.
	SO_Oil,			//Of oil that does: thick and black.
	SO_Wisp,		//Of a fire in a room, which has a chimney's worth of draught of its own: thin and short.
	SO_Cooking,		//What rises from a wok or a cooker with somebody at it.
	SO_Airing,		//What comes out of a smoky room into the street, by an open window or a fan.
	SO_Max
};


//How one kind goes.
struct SSmokeKind
{
	int32		iLife;		//Milliseconds until a puff's gone,
	int32		iEvery;		//and until the next leaves: no more than SMOKE_PUFFS in a life.
	float32		fNarrow;	//Metres from a puff's middle to its edge as it leaves,
	float32		fWidens;	//and what's added in each second.
	float32		fRises;		//Metres a second as it leaves,
	float32		fDrifts;	//and in the end.
	float32		fThick;		//As it leaves,
	float32		fThins;		//and how soon it thins as it widens: at 2 there's as much of it all the way.
	float32		fOver;		//Metres over the top of what it comes out of that it's first seen.
	float32		fSmallest;	//Of all that, how large the smallest source's is,
	float32		fLargest;	//and the largest's.  Most are nearer the smallest.
	float32		fUneven;	//How much each comes and goes, and its puffs differ: 0 is hardly.
	int32		iTone;		//Of SMOKE_TONES: 0 is black, SMOKE_STEAM_TONE is steam's and the last is white,
	int32		iTonesApart;	//and how many lighter than that a puff may be, so that it billows.
	float32		fInFlame;	//How thick it is in the air of its flame (CFlameField), if it begins there: its puffs are only seen as they leave that.
};


const SSmokeKind*	GetSmokeKind(uint8 uiKind);
float32				GetSmokePart(uint32 uiOwn, uint32 uiWhich);


#endif // __SMOKE_KINDS_H__
