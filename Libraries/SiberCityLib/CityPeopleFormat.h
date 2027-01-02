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
#ifndef __CITY_PEOPLE_FORMAT_H__
#define __CITY_PEOPLE_FORMAT_H__
#include "BaseLib/DataOnDisk.h"
#include "ProceduralLib/BehaviourItems.h"
#include "ProceduralLib/PersonWorld.h"
#include "PersonWear.h"


//The people of a city and all they have, as its file holds them: behaviour's own structs (ProceduralLib), each with what's
//wanted to make a whole number of them fill a sector, as a simulation writes them.
//
//What's in a region is found from its lots.  A lot's dwellings are together (SCityLotHomes), a dwelling has its
//household's number, and a household's people are together, each with their ties by the same number.  Only items are
//listed by region, as they're what moves about.


//What holds items in a city: SItemHolder's uiKind.
#define HOLDER_LARDER			1
#define HOLDER_BIN				2
#define HOLDER_WARDROBE			3
#define HOLDER_WORN				4		//What somebody has on.  It has no place of its own.
#define HOLDER_SHELF			5		//What a shop sells that people keep.
#define HOLDER_SENT				6		//What waits at a warehouse to be brought to whoever bought it.
#define HOLDER_STREET_BIN		7		//One in a street or a park, or that a building shares.
#define HOLDER_VENDING			8		//A vending machine.


//The one thing the section of the time has.
struct SCityTime
{
	uint16			uiDay;			//Behaviour's: 7 is a Monday.
	uint16			uiMinute;		//Of the day.
};

DATA_OF_FIXED_WIDTH(SCityTime, 4);


//The dwellings of a lot.
struct SCityLotHomes
{
	uint16			uiFirstDwelling;
	uint16			uiDwellings;
};

DATA_OF_FIXED_WIDTH(SCityLotHomes, 4);


//The two things in a home that hold what's the household's.  Either may be ITEM_NONE.
struct SHomeHolders
{
	uint32			uiLarder;
	uint32			uiBin;
};

DATA_OF_FIXED_WIDTH(SHomeHolders, 8);


//What's let to one household: a home, or a bed in one.
struct SCityDwelling
{
	SHomeHolders	sHolders;
	SDwelling		sDwelling;
	uint16			uiHome;			//Of SCityHome.
	uint16			uiPad;
};

DATA_OF_FIXED_WIDTH(SCityDwelling, 24);


struct SCityHousehold
{
	SHousehold		sHousehold;
};

DATA_OF_FIXED_WIDTH(SCityHousehold, 76);


//What someone was in the middle of isn't here: they make up their mind afresh.
struct SCityPerson
{
	SPerson			sPerson;
	SCreature		sCreature;
	SPlace			sPlace;
	SPersonWear		sWear;
	uint16			uiNext;			//Whoever's next of the same household, BEHAVIOUR_NONE for the last of them.
};

DATA_OF_FIXED_WIDTH(SCityPerson, 64);


struct SCityTies
{
	SCreatureTie	asTies[TIES_EACH];
	uint16			auiPad[8];
};

DATA_OF_FIXED_WIDTH(SCityTies, 64);


#define VEHICLE_SHIFTS	2


//A vehicle and whose it is.
struct SOwnedVehicle
{
	uint16			uiPlace;		//The SParkingPlace that it stands in.
	uint16			uiOwner;		//A household, a workplace's or a dealer's area (in a file its SCityHome), or BEHAVIOUR_NONE for the city's own that nobody drives and in a file for a stall's.
	uint8			uiKind;			//EVehicleKind.
	uint8			uiColour;
	uint8			uiOwnerKind;	//EVehicleOwner.
	uint8			uiLentDays;		//That it's still lent for.
	uint16			auiPosts[VEHICLE_SHIFTS];	//Whose work it is to drive it, by day and by night.  BEHAVIOUR_NONE for nobody's.
	uint16			uiOwnPlace;		//That's kept for it while it's out, or BEHAVIOUR_NONE for a household's, which stands wherever there's room.
	uint16			uiLentTo;		//The household that drives it for now, or BEHAVIOUR_NONE.
	uint8			uiCargo;		//Crates in the back of a van or a truck, or a rubbish truck's sacks.
	uint8			auiSpare[15];
};

DATA_OF_FIXED_WIDTH(SOwnedVehicle, 32);


//How it is with a car that somebody's stolen.
enum EStolenCar
{
	SC_Taken,		//Whoever's it is doesn't know yet.
	SC_Missed,		//They've told the police.
	SC_Found,		//It's known where it is.
};


struct SStolenCar
{
	uint16	uiVehicle;	//An SOwnedVehicle.
	uint16	uiBy;
	uint16	uiSince;	//The minute that it came to be so.
	uint16	uiTo;		//The place that it's driven to.
	uint16	uiState;	//EStolenCar.
	uint16	uiGang;		//That it's for, or GANG_NONE if it was only for a ride.
};

DATA_OF_FIXED_WIDTH(SStolenCar, 12);


//What a shot left on whatever solid it hit.
struct SShotMark
{
	int32	iFineX;		//The fine cell that it hit.
	int32	iFineY;
	int32	iFineZ;
	uint16	uiDay;
	uint8	uiSide;		//The ECitySide that it came from.
	uint8	uiGlass;	//1 if it's a window, or anything else of glass.
};

DATA_OF_FIXED_WIDTH(SShotMark, 16);


//Somebody fired, not long ago.
struct SShotFired
{
	uint32	uiTick;		//CCityBehaviour::GetTicks as it was then.
	uint16	uiWho;
	uint16	uiAt;
	uint8	uiWeapon;	//EWeapon.
	uint8	auiSpare[3];
};

DATA_OF_FIXED_WIDTH(SShotFired, 12);


//Somebody who went down while it was watched, for as long as they're there.
struct SFall
{
	uint32	uiTick;		//CCityBehaviour::GetTicks as it was then.
	uint16	uiWho;
	uint8	uiFacing;	//The ECitySide that they fell to.
	bool	bThrown;	//A vehicle knocked them there
	int32	iFromX;		//from here, in WALK_UNITS.
	int32	iFromY;
	int32	iFromZ;
};

DATA_OF_FIXED_WIDTH(SFall, 20);


//Somebody who's been told the code of a door that isn't theirs.
struct SToldCode
{
	uint16	uiWho;
	uint16	uiUnit;		//An SCityHome.
};

DATA_OF_FIXED_WIDTH(SToldCode, 4);


//Whose a thing or a place can be.
enum EOwner
{
	OW_Lot,			//It goes with the building that it's in.
	OW_City,
	OW_Person,
	OW_Household,
	OW_Corporation,
	OW_Resident,	//Whoever lives there.
	OW_Home,		//A lot's: whoever lives in that home, which is all of it.
	OW_Nobody,

	OW_Max,
};


struct SOwner
{
	uint8	uiKind;		//EOwner.
	uint8	uiPad;
	uint16	uiWhich;	//By behaviour's numbers, or an SCityHome.
};

DATA_OF_FIXED_WIDTH(SOwner, 4);


//Some of a city's places of work and buildings, with one person who has them all.
struct SCorporation
{
	uint16	uiOwner;		//Of it.
	uint16	uiNamedAfter;	//Whose family name it has, by the number that they're named by, or BEHAVIOUR_NONE.
	uint8	uiFirstWord;	//Of its name.
	uint8	uiSecondWord;
	uint8	uiFailed;	//Whether it has nothing any more: another has it all.
	uint8	uiPad;
};

DATA_OF_FIXED_WIDTH(SCorporation, 8);


//What came in to a place of work this week and went out.  One that's a corporation's pays into and out of that's, and the city's own out
//of the city's.
struct SPlaceBook
{
	int32	iTill;		//What there is, for somewhere that's one person's.  Less than 0 is owed.
	int32	iTakings;
	int32	iCosts;
	int32	iLast;		//What it made last week, less than 0 for a loss.
	int32	iLoan;		//What whoever has it still owes a bank for it, or did when it shut.
	uint16	uiLoanWeek;	//What's paid back each week.
	uint8	uiShort;	//Weeks in a row that it's been owing.
	uint8	uiShut;		//Whether it stands empty, until somebody takes it over.
};

DATA_OF_FIXED_WIDTH(SPlaceBook, 24);


struct SCorporationBook
{
	int32	iMoney;		//Less than 0 is owed.
	int32	iRents;		//This week, of what it lets.
	int32	iTakings;	//All of it, with the rents.
	int32	iCosts;
	int32	iLast;
	int32	iLastCosts;
	uint16	uiShort;	//Weeks in a row that it's been owing.
	uint16	uiPad;
};

DATA_OF_FIXED_WIDTH(SCorporationBook, 28);


//What's been spent with some kind of business and not with any that's known, until it's shared out between them at the end of the week.
enum EMoneyPool
{
	MP_Works,
	MP_Offices,
	MP_Shops,

	MP_Num,
};


//The city's own.
struct SCityPurse
{
	int32	iMoney;
	int32	iTakings;			//This week, which is nearly all tax,
	int32	iFares;				//and this much of it for rides.
	int32	iCosts;
	int32	iLastTakings;
	int32	iLastFares;
	int32	iLastCosts;
	int32	aiPools[MP_Num];
	int32	iFromAway;			//Ever, from buyers outside the city and whoever else isn't in it,
	int32	iToAway;			//and to them.
	int32	iLastLocal;			//What works and offices were paid last week from inside the city,
	int32	iLastAway;			//and from outside it.
	uint16	uiTax;				//Of 100.
	uint16	uiPad;
};

DATA_OF_FIXED_WIDTH(SCityPurse, 60);


struct SCityPost
{
	SPost			sPost;
	uint16			auiPad[4];
};

DATA_OF_FIXED_WIDTH(SCityPost, 32);


#endif // __CITY_PEOPLE_FORMAT_H__

