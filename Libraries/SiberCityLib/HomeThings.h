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
#ifndef __HOME_THINGS_H__
#define __HOME_THINGS_H__
#include "BaseLib/ArrayTemplate.h"
#include "CityFormat.h"
#include "Valuables.h"


class CCityHomes;
class CCity;


//Something in a home that's seen for as long as somebody there owns it.
struct SHomeThing
{
	SCityProp*	psProp;
	SInt32Vec2	sCell;
	uint8		uiThing;	//EValuable.
};


//Which of what stands in some rooms.
enum EHomeThings
{
	HT_Kept,		//What's somebody's who lives there.
	HT_Machines,
	HT_Counters,	//A shop's.
	HT_Walls,
};


#define THINGS_CHANGED_MOST		32		//Cells to be drawn again that are told apart.


//What of a city's homes is there only while it's somebody's: a television that's pawned isn't in the room any more.  The city's own props say
//which are gone (PROP_GONE), and which of them, of the machines in its works and of its shops' counters are broken (PROP_BROKEN), or of its bins full, and are as
//they were made again once this is killed.
class CHomeThings
{
protected:
	CArrayTemplate<SHomeThing>	masThings;		//Those of one dwelling together, by dwelling.
	CArrayTemplate<uint32>		mauiFirst;		//Where each dwelling's begin, and one more: where they end.
	CArrayTemplate<uint64>		mauiHas;		//By dwelling, a bit for each EValuable that whoever lives there has at home.
	CArrayTemplate<uint64>		mauiBroken;		//The same, of those that don't work.
	CArrayTemplate<SHomeThing>	masBins;		//The same of their bins.  They aren't an EValuable either.
	CArrayTemplate<uint32>		mauiFirstBin;
	CArrayTemplate<SHomeThing>	masMachines;	//Those that can break, in every works.  They aren't an EValuable.
	CArrayTemplate<SHomeThing>	masCounters;	//Those that can be smashed, in every shop,
	CArrayTemplate<uint16>		mauiCounterAreas;	//and whose each is.
	CArrayTemplate<SHomeThing>	masWalls;		//The walls of lights in the shrines, where those who've died rest.
	CArrayTemplate<SInt32Vec2>	masChanged;		//Where any have come or gone since they were last asked for.

public:
	void		Init(void);
	void		Kill(void);

	void		Make(CCity* pcCity, CCityHomes* pcHomes);
	void		Show(uint16 uiDwelling, uint64 uiHas, uint64 uiBroken);
	uint64		GetWorking(uint16 uiDwelling);
	size		NumThings(uint16 uiDwelling);
	SHomeThing*	GetThing(uint16 uiDwelling, size uiThing);
	size		NumBins(uint16 uiDwelling);
	SHomeThing*	GetBin(uint16 uiDwelling, size uiBin);
	void		ShowBins(uint16 uiDwelling, bool bFull);
	size		NumMachines(void) const;
	SHomeThing*	GetMachine(size uiMachine);
	void		ShowMachine(size uiMachine, bool bBroken);
	size		NumCounters(void) const;
	SHomeThing*	GetCounter(size uiCounter);
	uint16		GetCounterArea(size uiCounter);
	void		ShowCounter(size uiCounter, bool bSmashed);
	size		NumWalls(void) const;
	SHomeThing*	GetWall(size uiWall);
	void		SetChanged(SInt32Vec2 sCell);
	bool		TakeChanges(SInt32Vec2 sMiddle, int32 iFar);

protected:
	void		AddHome(CCity* pcCity, uint16 uiHome, EHomeThings eWhich);
	void		AddRoom(CCity* pcCity, uint16 uiRoom, EHomeThings eWhich);
	void		SetState(SHomeThing* psThing, uint8 uiState);
};


#endif // __HOME_THINGS_H__

