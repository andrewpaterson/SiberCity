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
#ifndef __HOME_TABLES_H__
#define __HOME_TABLES_H__
#include "ProceduralLib/BehaviourTimetable.h"
#include "CityFormat.h"


#define HOME_RUNGS		5	//Of the ladder of homes.


//What a kind of home costs, and what those who live there are likely to have.
struct SHomeTerms
{
	uint8	uiRung;			//Of the ladder of homes: 0 is free.
	uint16	uiRent;			//A week, for the home, or for each bed if bEachBed.
	bool	bEachBed;
	uint16	uiWageLeast;	//A day.
	uint16	uiWageMost;
	uint8	uiJobless;		//Of 100 who could work, how many have nowhere to.
	uint8	uiWeeksMoney;	//They've up to this many weeks' rent to begin with,
	uint16	uiMoneyLeast;	//and this.
};


#define HOMES_EMPTY			6		//Of 100 homes.
#define HOME_PRICE			50		//How many weeks' rent a home that isn't let costs,
#define HOME_UPKEEP			30		//how much of 100 of that rent it takes each week to keep it up,
#define HOMES_ON_LOAN		55		//and how many of 100 who have one still pay a bank for it.
#define STUDIOS_EMPTY		16		//Of 100 studios for two that are empty as well, so that there's somewhere for two who'd live together.
#define STUDIOS_LET_TO_ONE	45		//Of 100 of the rest of them.
#define PRICE_OF_MACHINE	9		//A meal from a machine,
#define PRICE_OF_CANTEEN	7		//at work,
#define PRICE_AT_STALL		8		//in the street,
#define PRICE_EATING_OUT	12		//and at a counter, from this to
#define PRICE_DEAREST		24
#define COURIER_FEE			2		//On top, for whoever brings it to the door.
#define WORK_NEARER			8		//How far a place of work seems to someone looking for one is from this to 7 more, in eighths,
									//as not everyone finds the nearest.
#define WAY_TO_POST_MOST	135		//Game cells to work or to school on foot, or a bus ride that takes as long: not quite three hours of the city's time.


extern const SHomeTerms			gasHomeTerms[HK_Max];
extern const STimetableEntry	gsChildSchool;
extern const STimetableEntry	gsTeenSchool;


uint8	GetPostDress(uint8 uiUse);
int32	GetListedRent(uint8 uiKind, uint8 uiBeds);


#endif // __HOME_TABLES_H__

