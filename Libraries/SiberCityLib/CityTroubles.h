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
#ifndef __CITY_TROUBLES_H__
#define __CITY_TROUBLES_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/DataOnDisk.h"
#include "CityTraffic.h"
#include "FootPaths.h"
#include "IndoorWays.h"
#include "CityUnits.h"


class CFileReader;
class CFileWriter;


#define TROUBLE_SEEN_FAR	(5 * TRAFFIC_CELL)	//As far off as this people notice.
#define TROUBLE_NONE		0					//No trouble's number.


enum ECityTrouble
{
	CTR_Argument,
	CTR_Chase,
	CTR_Arrest,
	CTR_Brawl,
	CTR_Robbery,

	CTR_Num,
};


//Two whom others stop for, or keep away from.
struct SCityTrouble
{
	uint16		uiNumber;	//No other's had it for a long time.
	uint16		uiWho;
	uint16		uiOther;
	uint8		uiKind;		//ECityTrouble.
	bool		bMarked;	//Others keep off sMarked.
	SPlace		sPlace;
	SInt32Vec3	sMiddle;	//The same in WALK_UNITS, between the two of them.
	SInt32Vec2	sMarked;	//A game cell.
	uint32		uiSeen;		//The tick that it was last still going on.
	uint16		uiWatching;	//How many have stopped for it.
	uint16		uiSpare;
};

DATA_OF_FIXED_WIDTH(SCityTrouble, 40);


//The arguments, chases and fights that are going on where the city's watched, and who can see them.
class CCityTroubles
{
protected:
	CIndoorWays*					mpcWays;
	CFootPaths*						mpcPaths;
	CArrayTemplate<SCityTrouble>	masTroubles;
	uint16							muiNumber;	//The last's.

public:
	void			Init(void);
	void			Kill(void);
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);		//Once it's made.

	void			Make(CIndoorWays* pcWays, CFootPaths* pcPaths);
	void			Tell(uint16 uiWho, uint16 uiOther, uint8 uiKind, SPlace sPlace, SInt32Vec3 sMiddle, uint32 uiTick);
	void			DropOld(uint32 uiTick);

	size			Num(void) const;
	SCityTrouble*	Get(size uiTrouble);
	SCityTrouble*	GetByNumber(uint16 uiNumber);
	SCityTrouble*	FindInSight(uint16 uiWho, SPlace sPlace, SInt32Vec3 sFrom);
	bool			IsInSight(SCityTrouble* psTrouble, SPlace sPlace, SInt32Vec3 sFrom);
};


#endif // __CITY_TROUBLES_H__

