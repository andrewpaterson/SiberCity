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
#ifndef __CITY_FAMILIES_H__
#define __CITY_FAMILIES_H__
#include "ProceduralLib/BehaviourPlace.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Chars.h"


class CCityBehaviour;
class CFileReader;
class CFileWriter;


#define FAMILY_OFFICERS		2
#define FUNDS_MOST			10		//Days of what its people are paid, that a gang that isn't free has at the most.


//Organised crime.  Its people are a gang of their own (GK_Family), whose leader is its boss and has the corporation that its front is of.
struct SFamily
{
	uint16	uiFront;		//The area of the club or the bathhouse whose books its money goes through,
	uint16	uiWorkshop;		//and of where cars are painted again, or BEHAVIOUR_NONE.
	uint16	uiNamed;		//Whose number gave it its name.
	uint16	uiDoctor;		//Somebody who mends its people and says nothing, or BEHAVIOUR_NONE.
	uint16	auiOfficers[FAMILY_OFFICERS];	//Of the police, who are paid to look away.  The same.
	uint8	uiGang;
	uint8	uiPad;
};


//The city's families: who runs them and who they pay to help, and what goes between their fronts' books and their gangs'.
class CCityFamilies
{
protected:
	CCityBehaviour*			mpcPeople;		//Who's in them.  It has this.
	CArrayTemplate<SFamily>	masFamilies;	//By SGang::uiFrom of the gangs that they own.

public:
	void		Init(CCityBehaviour* pcPeople);
	void		Kill(void);
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);

	SFamily*	AddFamily(SFamily* psFamily);
	size		NumFamilies(void) const;
	SFamily*	GetFamily(size uiFamily);
	SFamily*	FindFamilyOf(uint16 uiWho);
	SFamily*	FindFamilyOfGang(uint8 uiGang);
	bool		IsFront(uint16 uiArea);
	bool		IsBoughtOfficer(uint16 uiWho);
	uint16		GetBookkeeper(SFamily* psFamily);
	uint16		FindNextBoss(uint16 uiWho);
	void		AppendFamilyName(CChars* pszDest, SFamily* psFamily);

	int32		GetGangCost(uint8 uiGang);
	void		FundGang(uint8 uiGang);
	void		PayHelpers(SFamily* psFamily);

	bool		IsFrontTime(uint16 uiWho);
	bool		FindAtFront(uint16 uiWho, SPlace* psDest);

protected:
	void		PayHelper(SFamily* psFamily, uint16 uiWho);
	bool		IsHelperFor(uint16 uiWho, bool bOfficer);
	uint16		FindHelper(bool bOfficer);
	void		HealGang(uint8 uiGang);
	void		BringArms(uint8 uiGang);
};


#endif // __CITY_FAMILIES_H__

