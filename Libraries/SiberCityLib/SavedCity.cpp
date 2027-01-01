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
#include "BaseLib/Codabase.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/Logger.h"
#include "BaseLib/SequenceFactory.h"
#include "StandardLib/Objects.h"
#include "SavedCity.h"


#define SAVED_OBJECTS_MOST	64		//More than a simulation has.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CSavedCity::Init(void)
{
	mpcSequence = NULL;
	mpcDatabase = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CSavedCity::Kill(void)
{
	SafeKill(mpcDatabase);
	SafeKill(mpcSequence);
}


//////////////////////////////////////////////////////////////////////////
//
// No object may have been made before it.  False if the store is damaged or another program has it, and then there are no objects
// either.
//
//////////////////////////////////////////////////////////////////////////
bool CSavedCity::Open(const char* szDirectory, EDurableSync eSync)
{
	mpcSequence = CSequenceFactory::Create(szDirectory, eSync);
	mpcDatabase = CCodabaseFactory::Create(szDirectory, eSync);
	if ((mpcSequence == NULL) || (mpcDatabase == NULL) || !mpcDatabase->Open())
	{
		Kill();
		return gcLogger.Error2(__METHOD__, " The saved city in [", szDirectory, "] can't be opened.", NULL);
	}
	ObjectsInit(mpcDatabase, mpcSequence);
	gcObjects.SetSchemaIdentity(CITY_SAVED_SCHEMA, CITY_SAVED_VERSION, 0);
	AddConstructors();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What has happened since it was last saved is lost.  Nothing may point to an object any more.
//
//////////////////////////////////////////////////////////////////////////
bool CSavedCity::Close(void)
{
	bool	bClosed;

	ObjectsDiscard();
	ObjectsKill();
	bClosed = mpcDatabase->Close();
	Kill();
	return bClosed;
}


//////////////////////////////////////////////////////////////////////////
//
// Of every class that a simulation's objects are of, as they're made by its name when they're read.
//
//////////////////////////////////////////////////////////////////////////
void CSavedCity::AddConstructors(void)
{
	gcObjects.AddConstructor<CCitySimulation>();
	gcObjects.AddConstructor<CCityBehaviour>();
	gcObjects.AddConstructor<CHouseholds>();
	gcObjects.AddConstructor<CItemStore>();
	gcObjects.AddConstructor<COfferTable>();
	gcObjects.AddConstructor<CTieTable>();
	gcObjects.AddConstructor<CBehaviourStepper>();
}


//////////////////////////////////////////////////////////////////////////
//
// Between two ticks.  It has to have the name CITY_SAVED_NAME, and nothing in it changes.  Its objects aren't told as what's in
// them changes, so every one of them is written.
//
//////////////////////////////////////////////////////////////////////////
bool CSavedCity::Save(Ptr<CCitySimulation> pSimulation)
{
	CArrayOIndex	aoiObjects;
	lsize			ui;
	bool			bSaved;

	if (!ORoot()->GetAll()->Contains(pSimulation))
	{
		ORoot()->Add(pSimulation);
	}
	aoiObjects.Init();
	bSaved = gcObjects.LoadForward(&pSimulation, &aoiObjects, SAVED_OBJECTS_MOST);
	for (ui = 0; bSaved && (ui < aoiObjects.NumElements()); ui++)
	{
		gcObjects.Get(aoiObjects.GetValue(ui))->SetDirty(true);
	}
	aoiObjects.Kill();
	return bSaved && gcObjects.CommitSoFar();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CSavedCity::IsAny(void) { return gcObjects.Contains(CITY_SAVED_NAME); }


//////////////////////////////////////////////////////////////////////////
//
// Null if there isn't one, or it can't be read.  It wants its city before anything else (CCitySimulation::GoOn).
//
//////////////////////////////////////////////////////////////////////////
Ptr<CCitySimulation> CSavedCity::Load(void)
{
	return gcObjects.Get<CCitySimulation>(CITY_SAVED_NAME);
}

