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
#include "ProceduralLib/PersonTasks.h"
#include "HomeTables.h"


//By EHomeKind.
const SHomeTerms	gasHomeTerms[HK_Max] =
{
	//Rung.	Rent.	Each.	Wages.			Jobless.	Weeks.	Least.
	{0,		0,		false,	0,		0,		0,			0,		0},
	{0,		0,		false,	25,		60,		60,			0,		5},		//Squat.
	{0,		0,		false,	30,		75,		45,			0,		10},	//Shack.
	{1,		70,		false,	60,		100,	14,			5,		20},	//Pod.
	{1,		60,		false,	60,		95,		9,			5,		20},	//Dormitory.
	{2,		220,	false,	85,		150,	9,			6,		30},	//Studio.
	{2,		260,	false,	90,		170,	14,			5,		60},	//Hotel room.
	{2,		120,	false,	85,		115,	0,			8,		60},	//Caretaker.
	{2,		110,	true,	80,		140,	11,			5,		60},	//Shared flat.
	{2,		240,	false,	85,		150,	8,			6,		40},	//Over a shop.
	{3,		400,	false,	120,	210,	8,			6,		60},	//Family flat.
	{3,		460,	false,	130,	230,	8,			7,		80},	//House.
	{3,		560,	false,	160,	290,	7,			8,		200},	//Open plan.
	{4,		1500,	false,	500,	950,	20,			14,		4000},	//Penthouse.
};


const STimetableEntry	gsChildSchool = { 9 * 60, 15 * 60, 0x1f, 0, 0, TIMETABLE_CERTAIN, 0 };
const STimetableEntry	gsTeenSchool = { 8 * 60 + 30, 15 * 60 + 45, 0x1f, 0, 0, TIMETABLE_CERTAIN, 5 };


//////////////////////////////////////////////////////////////////////////
//
// What's worn to work where a lot's used for something, an EPersonDress.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetPostDress(uint8 uiUse)
{
	switch (uiUse)
	{
	case LU_Offices:
	case LU_DataHall:
	case LU_School:
	case LU_Hotel:
		return PDR_Office;
	case LU_Clinic:
		return PDR_Medical;
	case LU_Police:
		return PDR_Police;
	case LU_Factory:
	case LU_Warehouse:
	case LU_PowerStation:
	case LU_Yard:
		return PDR_Work;
	default:
		return PDR_Street;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A week, for a home of a kind with so many beds, wherever it is.
//
//////////////////////////////////////////////////////////////////////////
int32 GetListedRent(uint8 uiKind, uint8 uiBeds) { return gasHomeTerms[uiKind].uiRent * (gasHomeTerms[uiKind].bEachBed ? uiBeds : 1); }

