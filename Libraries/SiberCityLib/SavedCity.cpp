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
#include "BaseLib/DiskFile.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/SequenceFactory.h"
#include "StandardLib/Objects.h"
#include "SavedCity.h"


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
// No object may have been made before it, and there are none if it isn't SO_Opened.  The database comes before the sequence, as it's what
// another program that has it is refused by.
//
//////////////////////////////////////////////////////////////////////////
ESavedOpen CSavedCity::Open(const char* szDirectory, EDurableSync eSync)
{
	mpcDatabase = CCodabaseFactory::Create(szDirectory, eSync);
	mpcSequence = (mpcDatabase != NULL) ? CSequenceFactory::Create(szDirectory, eSync) : NULL;
	if ((mpcSequence == NULL) || !mpcDatabase->Open())
	{
		Kill();
		return IsInUse(szDirectory) ? SO_InUse : SO_Refused;
	}
	ObjectsInit(mpcDatabase, mpcSequence);
	gcObjects.SetSchemaIdentity(CITY_SAVED_SCHEMA, CITY_SAVED_VERSION, 0);
	AddConstructors();
	if ((mpcDatabase->NumIndices() != 0) && !IsWhole())
	{
		Close();
		return SO_Refused;
	}
	return SO_Opened;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether another program has it, or this one has it open already.
//
//////////////////////////////////////////////////////////////////////////
bool CSavedCity::IsInUse(const char* szDirectory)
{
	CFileUtil	cFileUtil;
	CDiskFile	cLock;
	CChars		szLock;
	bool		bInUse;

	cFileUtil.InitPathIn(&szLock, szDirectory, CODABASE_LOCK_FILE);
	cLock.Init(szLock);
	bInUse = cLock.Open(EFM_ReadWrite) && !cLock.Lock();
	cLock.Kill();
	szLock.Kill();
	return bInUse;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's a city, that this version of the program saved, and nothing of it is damaged.
//
//////////////////////////////////////////////////////////////////////////
bool CSavedCity::IsWhole(void)
{
	Ptr<CSavedCityRecord>	pRecord;

	if (!IsAny())
	{
		return false;
	}
	pRecord = gcObjects.Get<CSavedCityRecord>(CITY_SAVED_NAME);
	return pRecord.IsNotNull() && pRecord->IsWhole(mpcDatabase);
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
	gcObjects.AddConstructor<CSavedCityRecord>();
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
// Between two ticks, and nothing in it changes.  Its objects aren't told as what's in them changes, so every one of them is written.  A city
// that was saved before is no more, and nothing else may have it still.
//
//////////////////////////////////////////////////////////////////////////
bool CSavedCity::Save(Ptr<CCitySimulation> pSimulation)
{
	Ptr<CSavedCityRecord>	pRecord;
	CArrayOIndex			aoiObjects;
	CArrayOIndex			aoiSaved;		//Those of them that aren't transient.
	CPointer				pObject;
	lsize					ui;
	bool					bSaved;

	if (IsAny())
	{
		pRecord = gcObjects.Get<CSavedCityRecord>(CITY_SAVED_NAME);
	}
	else
	{
		pRecord = OPNMalloc<CSavedCityRecord>(CITY_SAVED_NAME);
		ORoot()->Add(pRecord);
	}
	pRecord->SetSimulation(pSimulation);
	aoiObjects.Init();
	aoiSaved.Init();
	bSaved = gcObjects.LoadForward(&pSimulation, &aoiObjects, SAVED_OBJECTS_MOST);
	for (ui = 0; bSaved && (ui < aoiObjects.NumElements()); ui++)
	{
		pObject = gcObjects.Get(aoiObjects.GetValue(ui));
		if (!pObject.BaseObject()->IsTransient())
		{
			pObject.BaseObject()->SetDirty(true);
			aoiSaved.Add(aoiObjects.GetValue(ui));
		}
	}
	pObject = NULL;
	bSaved = bSaved && gcObjects.Flush() && pRecord->SetSums(mpcDatabase, &aoiSaved);
	aoiSaved.Kill();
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
// Null if there isn't one.  It wants its city before anything else (CCitySimulation::GoOn).
//
//////////////////////////////////////////////////////////////////////////
Ptr<CCitySimulation> CSavedCity::Load(void)
{
	Ptr<CSavedCityRecord>	pRecord;

	if (!IsAny())
	{
		return NULL;
	}
	pRecord = gcObjects.Get<CSavedCityRecord>(CITY_SAVED_NAME);
	return pRecord->GetSimulation();
}

