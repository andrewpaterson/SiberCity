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
#include "BaseLib/FNVHash.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/InternalObjectDeserialiser.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
#include "SavedCityRecord.h"
#include "SavedItems.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CSavedCityRecord::Init(void)
{
	PreInit();
	mpSimulation = NULL;
	masSums.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CSavedCityRecord::Class(void)
{
	M_Pointer(mpSimulation);
	U_Unknown(CArrayTemplate<SSavedSum>, masSums);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CSavedCityRecord::Free(void)
{
	masSums.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CSavedCityRecord::Save(CObjectWriter* pcFile) { return WriteItems(pcFile, &masSums); }
bool CSavedCityRecord::Load(CObjectReader* pcFile)
{
	masSums.Init();
	return ReadItems(pcFile, &masSums, SAVED_OBJECTS_MOST);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CSavedCityRecord::SetSimulation(Ptr<CCitySimulation> pSimulation) { mpSimulation = pSimulation; }
Ptr<CCitySimulation> CSavedCityRecord::GetSimulation(void) { return mpSimulation; }


//////////////////////////////////////////////////////////////////////////
//
// Of what the database has of an object.
//
//////////////////////////////////////////////////////////////////////////
bool CSavedCityRecord::FindSum(CCodabase* pcDatabase, OIndex oi, SSavedSum* psDest)
{
	CRecordMemory	cMemory;
	lsize			uiLength;
	void*			pvRecord;

	pvRecord = CInternalObjectDeserialiser::GetRecord(pcDatabase, oi, &cMemory, &uiLength);
	if (pvRecord == NULL)
	{
		return false;
	}
	psDest->oi = oi;
	psDest->uiLength = uiLength;
	psDest->uiHash = FNVHash64(pvRecord, uiLength);
	cMemory.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The city's objects, the simulation first, have been written and are what's saved from now on.  Those of the city that was saved
// before and isn't any more are removed.
//
//////////////////////////////////////////////////////////////////////////
bool CSavedCityRecord::SetSums(CCodabase* pcDatabase, CArrayOIndex* paoiObjects)
{
	SSavedSum	sSum;
	lsize		ui;
	size		uiSum;

	for (uiSum = 0; uiSum < masSums.NumElements(); uiSum++)
	{
		if ((paoiObjects->Find(masSums.Get(uiSum)->oi) == ARRAY_LARGE_ELEMENT_NOT_FOUND) && pcDatabase->Contains(masSums.Get(uiSum)->oi))
		{
			ReturnOnFalse(pcDatabase->Remove(masSums.Get(uiSum)->oi));
		}
	}
	masSums.ReInit();
	for (ui = 0; ui < paoiObjects->NumElements(); ui++)
	{
		ReturnOnFalse(FindSum(pcDatabase, paoiObjects->GetValue(ui), &sSum));
		masSums.Add(&sSum);
	}
	SetDirty(true);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether everything of the city is as it was when it was written, before any of it is made into objects: none of those expects a number that makes no sense.
//
//////////////////////////////////////////////////////////////////////////
bool CSavedCityRecord::IsWhole(CCodabase* pcDatabase)
{
	SSavedSum	sSum;
	size		ui;

	if (masSums.IsEmpty() || (masSums.Get(0)->oi != mpSimulation.GetIndex()))
	{
		return false;
	}
	for (ui = 0; ui < masSums.NumElements(); ui++)
	{
		if (!FindSum(pcDatabase, masSums.Get(ui)->oi, &sSum) || (sSum.uiLength != masSums.Get(ui)->uiLength) || (sSum.uiHash != masSums.Get(ui)->uiHash))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CSavedCityRecord::NumSums(void) const { return masSums.NumElements(); }
SSavedSum* CSavedCityRecord::GetSum(size uiObject) { return masSums.Get(uiObject); }

