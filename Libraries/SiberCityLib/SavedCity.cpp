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
#include <stdlib.h>
#include "BaseLib/Codabase.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/Logger.h"
#include "BaseLib/SequenceFactory.h"
#include "StandardLib/Objects.h"
#include "SavedCity.h"
#include "TableRows.h"


//A Codabase's, which all of its files but the lock are in.
static const char* const	gaszSavedFolders[] = {"Primary", "Backup"};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CSavedCity::Init(void)
{
	mpcSequence = NULL;
	mpcDatabase = NULL;
	mszDirectory.Init();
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
	mszDirectory.ReInit();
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
	mszDirectory.Set(szDirectory);
	ObjectsInit(mpcDatabase, mpcSequence);
	gcObjects.SetCheckpointLimits(0, CHECKPOINT_BYTES);		//One is due whenever it's asked for.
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
// One that's refused is renamed, in place of any that was before, and there's an empty one where it was.  If none can be made there it's put back:
// it may be that nothing can be written.
//
//////////////////////////////////////////////////////////////////////////
ESavedOpen CSavedCity::OpenOrPutAside(const char* szDirectory, EDurableSync eSync)
{
	CFileUtil	cFileUtil;
	CChars		szAside;
	ESavedOpen	eOpened;

	cFileUtil.TouchDir(szDirectory);
	eOpened = cFileUtil.IsDirectory(szDirectory) ? Open(szDirectory, eSync) : SO_Refused;
	if ((eOpened != SO_Refused) || !cFileUtil.IsDirectory(szDirectory))
	{
		return eOpened;
	}
	GetAside(&szAside, szDirectory);
	cFileUtil.RemoveDir(szAside.Text());
	if (cFileUtil.Rename(szDirectory, szAside.Text()))
	{
		cFileUtil.TouchDir(szDirectory);
		if (Open(szDirectory, eSync) != SO_Opened)
		{
			cFileUtil.RemoveDir(szDirectory);
			cFileUtil.Rename(szAside.Text(), szDirectory);
		}
		else
		{
			gcLogger.Warning2(__METHOD__, " The saved city couldn't be used.  It's in [", szAside.Text(), "].", NULL);
		}
	}
	szAside.Kill();
	return SO_Refused;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CSavedCity::GetAside(CChars* pszDest, const char* szDirectory)
{
	pszDest->Init(szDirectory);
	pszDest->Append(CITY_SAVED_ASIDE);
}


//////////////////////////////////////////////////////////////////////////
//
// What was last committed, while the database goes on being used: a city that this program makes otherwise than the one that saved it is only found
// to be so once it's made.  The lock isn't copied.
//
//////////////////////////////////////////////////////////////////////////
bool CSavedCity::CopyAside(void)
{
	CFileUtil	cFileUtil;
	CChars		szAside;
	CChars		szFrom;
	CChars		szTo;
	size		ui;
	bool		bCopied;

	GetAside(&szAside, mszDirectory.Text());
	cFileUtil.RemoveDir(szAside.Text());
	cFileUtil.TouchDir(szAside.Text());
	bCopied = true;
	for (ui = 0; bCopied && (ui < NUM_ROWS(gaszSavedFolders)); ui++)
	{
		cFileUtil.InitPathIn(&szFrom, mszDirectory.Text(), gaszSavedFolders[ui]);
		cFileUtil.InitPathIn(&szTo, szAside.Text(), gaszSavedFolders[ui]);
		bCopied = cFileUtil.CopyDir(szFrom.Text(), szTo.Text());
		szTo.Kill();
		szFrom.Kill();
	}
	szAside.Kill();
	return bCopied;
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
//
//
//////////////////////////////////////////////////////////////////////////
ECommitProgress CSavedCity::GetProgress(void) { return mpcDatabase->CommitProgress(); }
bool CSavedCity::IsOpen(void) const { return mpcDatabase != NULL; }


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
// Without bWait it's committed on the database's own thread.  Whether that could be is only known by the next save.
//
//////////////////////////////////////////////////////////////////////////
bool CSavedCity::Save(Ptr<CCitySimulation> pSimulation, const SSavedView* psView, bool bWait)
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
	pRecord->SetView(psView);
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
	return bSaved && (bWait ? gcObjects.CommitSoFar() : gcObjects.Checkpoint());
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
Ptr<CCitySimulation> CSavedCity::Load(SSavedView* psDest)
{
	Ptr<CSavedCityRecord>	pRecord;

	if (!IsAny())
	{
		return NULL;
	}
	pRecord = gcObjects.Get<CSavedCityRecord>(CITY_SAVED_NAME);
	*psDest = *pRecord->GetView();
	return pRecord->GetSimulation();
}


//////////////////////////////////////////////////////////////////////////
//
// The one that's saved, or was loaded, is done with: once nothing else has it its memory's freed.  The database still has it as it was last saved,
// until another's saved.  Nothing of what it has come to since is written.
//
//////////////////////////////////////////////////////////////////////////
void CSavedCity::Forget(Ptr<CCitySimulation> pSimulation)
{
	Ptr<CSavedCityRecord>	pRecord;
	CArrayOIndex			aoiObjects;
	lsize					ui;

	if (!IsAny())
	{
		return;
	}
	pRecord = gcObjects.Get<CSavedCityRecord>(CITY_SAVED_NAME);
	pRecord->SetSimulation(NULL);
	pRecord->SetDirty(false);
	aoiObjects.Init();
	gcObjects.LoadForward(&pSimulation, &aoiObjects, SAVED_OBJECTS_MOST);
	for (ui = 0; ui < aoiObjects.NumElements(); ui++)
	{
		gcObjects.Get(aoiObjects.GetValue(ui))->SetDirty(false);
	}
	aoiObjects.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool FindSavedCityFolder(CChars* pszDest)
{
	CFileUtil	cFileUtil;
	const char*	szUser;

	pszDest->Init();
#ifdef _WIN32
	szUser = getenv("APPDATA");
#else
	szUser = getenv("HOME");
#endif // _WIN32
	if (StrEmpty(szUser))
	{
		return false;
	}
	pszDest->Set(szUser);
#ifndef _WIN32
	cFileUtil.AppendToPath(pszDest, ".config");
#endif // !_WIN32
	cFileUtil.AppendToPath(pszDest, "SiberCity");
	cFileUtil.AppendToPath(pszDest, "City");
	return true;
}

