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
#ifndef __CITY_GANGS_H__
#define __CITY_GANGS_H__
#include "BaseLib/DataOnDisk.h"
#include "ProceduralLib/PersonGangs.h"
#include "BaseLib/Chars.h"


class CFileReader;
class CFileWriter;
class CCityBehaviour;


#define CREW_LEAST		2
#define CREW_MOST		4
#define CREW_NONE		UINT16_MAX


//Those of a street gang who go out together.
struct SGangCrew
{
	uint16	auiWhos[CREW_MOST];		//Whoever's first says when and where.
	uint8	uiNum;
	uint8	uiWanted;				//How many there are to be.
	uint8	uiGang;
	uint8	uiSpare;
};

DATA_OF_FIXED_WIDTH(SGangCrew, 12);


//The same in a city, where they have streets, and a family may pay them.
class CCityGangs : public CPersonGangs
{
protected:
	CCityBehaviour*				mpcPeople;	//The same as mpcWorld.
	CArrayTemplate<SGangCrew>	masCrews;	//These come from who's in which gang, each minute.
	CArrayTemplate<uint16>		mauiCrews;	//By person, or CREW_NONE.

public:
	void		Init(CPersonWorld* pcWorld) override;
	void		Kill(void) override;
	bool		WriteNow(CFileWriter* pcFile);
	bool		ReadNow(CFileReader* pcFile);		//Once it's made.

	bool		MayJoin(uint16 uiWho, uint8 uiGang) override;
	bool		MayStay(uint16 uiWho, uint8 uiGang) override;
	uint16		GetSlumOf(uint16 uiWho);
	void		AppendName(CChars* pszDest, uint8 uiGang);
	uint8		GetAt(SInt32Vec2 sCell);
	void		FindWant(uint16 uiWho, SWant* psWant);
	bool		FindCorner(uint16 uiWho, SPlace* psDest);
	bool		IsTimeToGoOn(uint16 uiWho);
	void		FindCrews(void);
	size		NumCrews(void) const;
	SGangCrew*	GetCrew(size uiCrew);
	SGangCrew*	GetCrewOf(uint16 uiWho);

protected:
	uint16		GetFirstOf(uint16 uiWho);
	uint32		GetCornerOf(uint16 uiWho);
	uint32		GetCornerMinute(uint16 uiWho);
	SInt32Vec2	FindSquareNear(CArrayTemplate<SInt32Vec2>* pasSquares, SInt32Vec2 sSquare, uint32 uiChance);
	void		Fund(uint8 uiGang) override;
	bool		OwnsPlace(uint16 uiWho);
	bool		HasChildAtHome(uint16 uiWho);
	int32		GetFarFrom(uint16 uiWho, uint8 uiGang) override;
	bool		IsOut(uint16 uiWho);
};


#endif // __CITY_GANGS_H__

