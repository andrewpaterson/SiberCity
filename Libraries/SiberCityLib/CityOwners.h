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
#ifndef __CITY_OWNERS_H__
#define __CITY_OWNERS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Chars.h"
#include "CityPeopleFormat.h"


class CCityBehaviour;
class CCityHomes;
class CCityMaker;
class CFileReader;
class CFileWriter;


#define CORPORATION_NONE	0xffff


//Whom somewhere, and what stands there, is for.  To use a thing isn't to have it.
enum EWhoMayUse
{
	WU_Anybody,
	WU_Home,		//Whoever lives there, and their guests.
	WU_Building,	//Whoever lives or works in the building.
	WU_Staff,
};


//A place of work that a corporation's wanted for, and how many work there.
struct SBigPlace
{
	uint16	uiArea;
	uint16	uiPosts;
};


//Whose everything in a city is.  Each home, firm and shop has an owner, each stall in the street and each lot, and whatever stands
//there is theirs: a city has far too many things to keep it for each.  What differs has it with the thing itself, as a household's
//belongings and its vehicle have.
//
//A home, a firm or a shop can have OW_Lot, which is that it goes with its building, as homes that are let and rooms that are empty do.
class CCityOwners
{
protected:
	CCityMaker*						mpcCity;
	CCityHomes*						mpcHomes;
	CArrayTemplate<SOwner>			masHomes;			//By SCityHome.
	CArrayTemplate<SOwner>			masLots;
	CArrayTemplate<SOwner>			masStalls;			//By their areas, from the first that's a stall.
	CArrayTemplate<SCorporation>	masCorporations;

public:
	void			Init(void);
	void			Kill(void);
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);

	void			SetCity(CCityMaker* pcCity, CCityHomes* pcHomes);
	void			Make(CCityBehaviour* pcPeople, uint32 uiSeed);

	SOwner			GetOfArea(uint16 uiArea);
	SOwner			GetOfLot(uint16 uiLot);
	SOwner			GetOfHome(uint16 uiHome);
	void			SetOfArea(uint16 uiArea, SOwner sOwner);
	void			SetOfLot(uint16 uiLot, SOwner sOwner);

	size			NumCorporations(void) const;
	SCorporation*	GetCorporation(size uiCorporation);
	uint16			FindCorporationOf(uint16 uiWho);
	uint16			FindNextOwner(CCityBehaviour* pcPeople, uint16 uiWho);
	uint16			PickCorporation(uint32 uiChance);
	void			HandOver(uint16 uiCorporation, uint16 uiBuyer);
	size			NumLots(void) const;

	void			AddAll(CArrayTemplate<SOwner>* pasDest);
	void			AppendName(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiCorporation);

protected:
	SOwner*			GetEntry(uint16 uiArea);
	void			AddPlaces(CCityBehaviour* pcPeople, CArrayTemplate<SBigPlace>* pasBig);
	void			CountPosts(CCityBehaviour* pcPeople, CArrayTemplate<uint16>* pauiPosts, CArrayTemplate<uint16>* pauiBest);
	void			AddCorporations(CCityBehaviour* pcPeople, size uiNum, uint32 uiSeed);
	uint16			FindRichest(CCityBehaviour* pcPeople, CArrayTemplate<uint8>* pauiHas);
	void			ShareOut(CArrayTemplate<SBigPlace>* pasBig, uint32 uiSeed);
	void			AddLots(uint32 uiSeed);
	bool			IsBig(uint16 uiArea, int32 iPosts);
	uint16			FindOnlyShopkeeper(uint16 uiLot);
	bool			FindMostOfLot(uint16 uiLot, SOwner* psDest);
};


SOwner	MakeOwner(EOwner eOwner, uint16 uiWhich = 0);
bool	IsSameOwner(SOwner sOne, SOwner sOther);
bool	IsCitysUse(uint8 uiUse);
bool	IsCitysWork(uint8 uiHomeKind);
bool	IsOwnedHome(uint8 uiHomeKind);


#endif // __CITY_OWNERS_H__

