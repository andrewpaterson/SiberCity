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
#ifndef __SAVED_CITY_H__
#define __SAVED_CITY_H__
#include "BaseLib/DurableSync.h"
#include "SavedCityRecord.h"


#define CITY_SAVED_NAME		"City"			//The record's.
#define CITY_SAVED_SCHEMA	"SiberCity"
#define CITY_SAVED_VERSION	3				//One more whenever what a Save writes changes: what another version saved isn't loaded.


enum ESavedOpen
{
	SO_Opened,		//Whether there's a city in it or none yet.
	SO_InUse,		//Another program has it.
	SO_Refused,		//It's damaged, or another version of the program saved it.
};


class CCodabase;
class CSequence;


//The one city that's kept from one time that the program runs to the next, in a Codabase: its simulation and people, as objects
//of a record that the root has (CSavedCityRecord).  Open and Close are in place of ObjectsInit and ObjectsKill, as it's the store that every object is made in.
//Whatever isn't to be saved has to be transient, or not be held by the root.
//
//A save is one commit, so a crash in the middle of it leaves the city as it was saved before.
class CSavedCity
{
protected:
	CSequence*	mpcSequence;
	CCodabase*	mpcDatabase;

public:
	void					Init(void);
	void					Kill(void);

	ESavedOpen				Open(const char* szDirectory, EDurableSync eSync);
	bool					Close(void);

	bool					Save(Ptr<CCitySimulation> pSimulation);
	bool					IsAny(void);
	Ptr<CCitySimulation>	Load(void);

protected:
	void					AddConstructors(void);
	bool					IsInUse(const char* szDirectory);
	bool					IsWhole(void);
};


#endif // __SAVED_CITY_H__

