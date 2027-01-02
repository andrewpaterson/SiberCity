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
#ifndef __CITY_MOODS_H__
#define __CITY_MOODS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/DataOnDisk.h"


class CFileReader;
class CFileWriter;
class CCityBehaviour;


//What somebody in their way has made of someone.
enum ECityMood
{
	CMO_None,
	CMO_Angry,
	CMO_Cowed,
	CMO_FedUp,		//With waiting behind others.
	CMO_Pushed,		//By somebody who got up out of the road.
};


//How someone takes those in their way, for as long as they're seen.
struct SCityMood
{
	uint8	uiMood;			//ECityMood,
	uint8	uiAnger;		//of 100, for an argument,
	uint16	uiAbout;		//whom with, or BEHAVIOUR_NONE,
	uint32	uiUntil;		//and the tick that it's over.
	uint32	uiFearUntil;	//The tick that they feel as safe again as they did.
	uint16	uiWaited;		//Seconds that they've been behind others, more or less.
	uint16	uiSpare;

	void	Init(void);
};

DATA_OF_FIXED_WIDTH(SCityMood, 16);


//Two who stand before each other, and who'll give way.
struct SCityQuarrel
{
	uint16	uiWho;			//Gives way.
	uint16	uiOther;
	uint16	uiTicks;		//Until they do.
	bool	bFight;			//They don't: the other goes for them.
	uint8	uiSpare;
};

DATA_OF_FIXED_WIDTH(SCityQuarrel, 8);


//What people make of whoever's in their way: who gets angry and who gives way, the arguments that come of it, and who's been pushed.
class CCityMoods
{
protected:
	CCityBehaviour*					mpcPeople;	//Who they are.  It has this.
	CArrayTemplate<SCityQuarrel>	masQuarrels;
	CArrayTemplate<SCityQuarrel>	masPushed;	//Those who'll have it out with whoever pushed them, if they get to in time.

public:
	void			Init(CCityBehaviour* pcPeople);
	void			Kill(void);
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);		//Once it's made.
	void			Make(void);

	void			Set(uint16 uiWho, uint8 uiMood, uint16 uiAbout, uint32 uiTicks);
	void			Meet(uint16 uiWho, uint16 uiOther);
	void			PassQuarrels(void);
	void			PassPushes(void);
	SCityMood*		Get(uint16 uiWho);
	size			NumQuarrels(void);
	SCityQuarrel*	GetQuarrel(size uiQuarrel);

protected:
	uint8			FindAnger(uint16 uiWho, uint16 uiOther);
};


#endif // __CITY_MOODS_H__

