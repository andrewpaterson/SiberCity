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
#ifndef __CITY_LAYERS_H__
#define __CITY_LAYERS_H__
#include "BaseLib/Int32Vec2.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"


class CCity;


#define RENT_AS_LISTED		100		//What GetRentPart gives where land's worth neither more nor less than most.


//What the simulation knows of each 14 m square of a city, and what comes of it: how much goes by, how foul the air is, how
//much trouble there's been lately, and what the land's worth.  A square's traffic is what's counted there, its trouble what
//happens and then fades, and the rest is worked out from those once an hour.
class CCityLayers
{
protected:
	SInt32Vec2					msSize;			//In squares.
	CArrayTemplate<uint16>		mauiPassing;	//What's been counted since the hour.
	CArrayTemplate<uint8>		mauiOut;		//How many people were out in it this minute,
	CArrayTemplate<uint8>		mauiWatched;	//and how many police in or near it.
	CArrayTemplate<uint8>		mauiTraffic;
	CArrayTemplate<uint16>		mauiCrime;		//In CRIME_PARTS-ths, so that it fades slowly.
	CArrayTemplate<uint8>		mauiPollution;
	CArrayTemplate<uint8>		mauiLandValue;
	CArrayTemplate<uint8>		mauiGangs;		//Whose streets, by gasGangNames, or 0xff.

	//What the city is, that doesn't change.
	CArrayTemplate<uint8>		mauiWorks;		//How much each square's works foul the air.
	CArrayTemplate<uint8>		mauiStations;	//What a station near by adds to the land's worth.
	CArrayTemplate<uint8>		mauiLamps;		//Whether there's one in it or beside it.
	CArrayTemplate<uint16>		mauiSpread;		//Only while pollution's worked out, and one line of it.
	CArrayTemplate<uint16>		mauiLine;

	uint32						muiHours;		//How many times they've all been worked out,
	uint32						muiCrimes;		//how often there's been trouble,
	uint32						muiGangChanges;	//and how often streets have become somebody else's.  None's saved.

public:
	void		Init(void);
	void		Kill(void);

	void		Make(CCity* pcCity);
	bool		Save(CObjectWriter* pcFile);
	bool		Load(CObjectReader* pcFile);

	void		StartMinute(void);
	void		AddVehicle(SInt32Vec2 sCell);
	void		AddPerson(SInt32Vec2 sCell, bool bPolice);
	void		AddCrime(SInt32Vec2 sCell, int32 iHow);
	void		PassHour(void);

	uint8		Get(uint8 uiLayer, SInt32Vec2 sCell);
	uint32		GetChanges(uint8 uiLayer);
	int32		GetRentPart(SInt32Vec2 sCell);
	uint8		GetSafety(SInt32Vec2 sCell, bool bDark);
	uint8		GetGang(SInt32Vec2 sCell);
	void		SetGang(SInt32Vec2 sCell, uint8 uiGang);
	void		FindSquaresOf(uint8 uiGang, CArrayTemplate<SInt32Vec2>* pasDest);
	int32		GetFarFrom(uint8 uiGang, SInt32Vec2 sCell);	//From the nearest of those squares, in game cells along x and along y.  INT32_MAX if there's none.
	uint32		GetGangChanges(void) const;

protected:
	template<class M>
	void		AddSquares(CArrayTemplate<M>* paDest);
	size		GetSquare(SInt32Vec2 sCell);
	void		MakeWorks(CCity* pcCity);
	void		MakeTraffic(CCity* pcCity);
	void		MakeStations(CCity* pcCity);
	void		MakeLamps(CCity* pcCity);
	void		Spread(size uiLines, size uiLineStep, size uiAlong, size uiStep);
	void		SetPollution(void);
	void		SetLandValue(void);
};


#endif // __CITY_LAYERS_H__

