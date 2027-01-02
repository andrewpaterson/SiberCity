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
#ifndef __SAVED_ITEMS_H__
#define __SAVED_ITEMS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/DataOnDisk.h"
#include "BaseLib/ErrorTypes.h"
#include "BaseLib/FileReader.h"
#include "BaseLib/FileWriter.h"
#include "BaseLib/Logger.h"


//Whether its bytes in memory are its bytes in a file, on every build.
template<class M> struct SSavedItem				{ enum { AsItIs = (SDataOnDisk<M>::FileSize != 0) }; };
template<> struct SSavedItem<uint8>				{ enum { AsItIs = true }; };
template<> struct SSavedItem<uint16>			{ enum { AsItIs = true }; };
template<> struct SSavedItem<uint32>			{ enum { AsItIs = true }; };
template<> struct SSavedItem<uint64>			{ enum { AsItIs = true }; };
template<> struct SSavedItem<int32>				{ enum { AsItIs = true }; };
template<> struct SSavedItem<float32>			{ enum { AsItIs = true }; };


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool WriteItem(CFileWriter* pcFile, const M* psItem)
{
	static_assert(SSavedItem<M>::AsItIs, "It has to be declared DATA_OF_FIXED_WIDTH to be saved as it is.");
	return pcFile->WriteData(psItem, sizeof(M));
}


template<class M>
bool ReadItem(CFileReader* pcFile, M* psDest)
{
	static_assert(SSavedItem<M>::AsItIs, "It has to be declared DATA_OF_FIXED_WIDTH to be saved as it is.");
	return pcFile->ReadData(psDest, sizeof(M));
}


//////////////////////////////////////////////////////////////////////////
//
// How many there are, and then each.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool WriteItems(CFileWriter* pcFile, CArrayTemplate<M>* pasItems)
{
	static_assert(SSavedItem<M>::AsItIs, "It has to be declared DATA_OF_FIXED_WIDTH to be saved as it is.");
	ReturnOnFalse(pcFile->WriteInt32((uint32)pasItems->NumElements()));
	return pasItems->IsEmpty() || pcFile->WriteData(pasItems->GetData(), (lsize)pasItems->NumElements() * sizeof(M));
}


//////////////////////////////////////////////////////////////////////////
//
// In place of whatever's in pasDest, which has been initialised.  False if there are more than uiMost, as then it isn't what was written.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool ReadItems(CFileReader* pcFile, CArrayTemplate<M>* pasDest, size uiMost)
{
	uint32	uiItems;

	static_assert(SSavedItem<M>::AsItIs, "It has to be declared DATA_OF_FIXED_WIDTH to be saved as it is.");
	ReturnOnFalse(pcFile->ReadInt32(&uiItems));
	if (uiItems > uiMost)
	{
		return gcLogger.Error2(__METHOD__, " There are more saved than there can be.", NULL);
	}
	pasDest->ReInit();
	if (uiItems == 0)
	{
		return true;
	}
	pasDest->AddNum((size)uiItems);
	return pcFile->ReadData(pasDest->GetData(), (lsize)uiItems * sizeof(M));
}


//////////////////////////////////////////////////////////////////////////
//
// The same, of a collection that always has as many as it has now.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool ReadAllItems(CFileReader* pcFile, CArrayTemplate<M>* pasDest)
{
	size	uiItems;

	uiItems = pasDest->NumElements();
	ReturnOnFalse(ReadItems(pcFile, pasDest, uiItems));
	return (pasDest->NumElements() == uiItems) ? true : gcLogger.Error2(__METHOD__, " There aren't as many saved as there are in the city.", NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Of numbers that are nearly all 0, only those that aren't.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool WriteFew(CFileWriter* pcFile, CArrayTemplate<M>* pauiItems)
{
	uint32	uiItems;
	size	ui;

	uiItems = 0;
	for (ui = 0; ui < pauiItems->NumElements(); ui++)
	{
		uiItems += (*pauiItems->Get(ui) != 0) ? 1 : 0;
	}
	ReturnOnFalse(pcFile->WriteInt32(uiItems));
	for (ui = 0; ui < pauiItems->NumElements(); ui++)
	{
		if (*pauiItems->Get(ui) != 0)
		{
			ReturnOnFalse(pcFile->WriteInt32((uint32)ui));
			ReturnOnFalse(WriteItem(pcFile, pauiItems->Get(ui)));
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Into as many as there were then.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool ReadFew(CFileReader* pcFile, CArrayTemplate<M>* pauiDest)
{
	uint32	uiItems;
	uint32	uiItem;

	pauiDest->Zero();
	ReturnOnFalse(pcFile->ReadInt32(&uiItems));
	for (; uiItems > 0; uiItems--)
	{
		ReturnOnFalse(pcFile->ReadInt32(&uiItem));
		if (uiItem >= pauiDest->NumElements())
		{
			return gcLogger.Error2(__METHOD__, " Something's saved that isn't in the city.", NULL);
		}
		ReturnOnFalse(ReadItem(pcFile, pauiDest->Get((size)uiItem)));
	}
	return true;
}


#endif // __SAVED_ITEMS_H__

