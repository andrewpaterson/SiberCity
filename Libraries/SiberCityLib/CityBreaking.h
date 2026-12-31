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
#ifndef __CITY_BREAKING_H__
#define __CITY_BREAKING_H__
#include "ProceduralLib/BehaviourStepper.h"
#include "BaseLib/ArrayTemplate.h"
#include "CityOwners.h"
#include "HomeThings.h"


class CCityBehaviour;
class CFileReader;
class CFileWriter;


//A home's television or a machine in a works that has to be mended.
struct SBrokenThing
{
	uint32	uiItem;			//ITEM_NONE for a machine,
	uint32	uiMachine;		//which of CHomeThings's it is.
	uint16	uiHousehold;	//That has it.  BEHAVIOUR_NONE for a machine.
	uint16	uiSince;		//The day it broke,
	uint16	uiAsk;			//and that whoever pays for it sends for somebody.
	uint16	uiMender;		//On their way to it or at it, or BEHAVIOUR_NONE.
};


//Why something's still broken.
enum EBrokenWait
{
	BW_Mender,		//Somebody's seeing to it.
	BW_Landlord,	//Who's been asked, and takes their time.
	BW_Money,		//There isn't enough.
	BW_Nobody,		//There's nobody free to do it yet.
};


//What's broken in homes and works, who sees to it, and who pays for that.
class CBrokenThings
{
protected:
	CCityBehaviour*					mpcPeople;	//Whose things they are.  It has this.
	CArrayTemplate<SBrokenThing>	masBroken;

public:
	void			Init(CCityBehaviour* pcPeople);
	void			Kill(void);
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);

	void			NextMinute(void);

	size			NumBroken(void) const;
	SBrokenThing*	GetBroken(size uiBroken);
	SBrokenThing*	FindBrokenItem(uint32 uiItem);
	SBrokenThing*	FindBrokenAt(SInt32Vec2 sCell, const SCityProp* psProp);
	SBrokenThing*	FindToMend(uint16 uiWho);
	SHomeThing*		FindBrokenThing(SBrokenThing* psBroken);
	uint64			GetBrokenIn(uint16 uiHousehold);
	bool			IsBroken(uint32 uiItem);
	bool			IsWorkBroken(uint16 uiWho);

	bool			BreakItem(uint16 uiHousehold, uint32 uiItem);
	void			BreakMachine(size uiMachine);
	uint16			GetMendingPrice(SBrokenThing* psBroken);
	SOwner			GetPayerOfMending(SBrokenThing* psBroken);
	EBrokenWait		GetBrokenWait(SBrokenThing* psBroken);

	void			FindMending(uint16 uiWho, SWant* psWant);
	bool			FindByBroken(uint16 uiWho, SStepAt* psAt);
	bool			Mend(uint16 uiWho);

protected:
	SHomeThing*		FindThingOf(uint16 uiHousehold, uint8 uiThing);
	uint16			GetWorkOfMachine(size uiMachine);
	SInt32Vec2		GetBrokenCell(SBrokenThing* psBroken);
	bool			IsStillBroken(SBrokenThing* psBroken);
	void			AddBroken(uint32 uiItem, uint32 uiMachine, uint16 uiHousehold, uint16 uiAsk);
	void			FollowBroken(SBrokenThing* psBroken);
	void			EndBroken(size uiBroken);
	bool			CanPayMending(SBrokenThing* psBroken);
	bool			PayMending(SBrokenThing* psBroken, uint16 uiWho);
	bool			MayBeSentToMend(uint16 uiWho);
	uint16			FindCaretaker(uint16 uiDwelling);
	uint16			FindRepairer(SInt32Vec2 sCell);
	uint16			FindMender(SBrokenThing* psBroken);
	void			BreakSome(void);
	void			PassBroken(size uiBroken);
};


#endif // __CITY_BREAKING_H__

