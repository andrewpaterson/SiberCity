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
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "PropBlades.h"


//////////////////////////////////////////////////////////////////////////
//
// szDirectory may be NULL, and then there are none.
//
//////////////////////////////////////////////////////////////////////////
void CPropBlades::Init(CPropPictures* pcPictures, const char* szDirectory)
{
	size	ui;

	CBlades::Init();
	if (szDirectory == NULL)
	{
		return;
	}
	masLists.AddNum(pcPictures->NumPictures());
	memset(masLists.GetData(), 0, masLists.NumElements() * sizeof(SBladeList));
	for (ui = 0; ui < pcPictures->NumThings(); ui++)
	{
		if (IsGrassBank(pcPictures->GetThing(ui)->uiProp))
		{
			AddThing(pcPictures, ui);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPropBlades::AddThing(CPropPictures* pcPictures, size uiThing)
{
	CColourPicture	cSheet;
	CFileUtil		cFileUtil;
	CChars			szFileName;
	SPropSheet		sPlan;
	SInt32Vec2		sSize;
	size			uiPicture;
	int32			i;

	pcPictures->PlanSheet(&sPlan, uiThing);
	uiPicture = pcPictures->Find(pcPictures->GetThing(uiThing)->uiProp, sPlan.auiTurns[0]);
	sSize.Init(pcPictures->Get(uiPicture)->cColours.GetWidth(), pcPictures->Get(uiPicture)->cColours.GetHeight());
	pcPictures->GetFileName(&szFileName, PROP_BLADES_FOLDER, uiThing);
	cSheet.Init();
	if (cFileUtil.Exists(szFileName.Text()) && cSheet.LoadSized(szFileName.Text(), sPlan.iTurns * (sSize.x + 2 * BLADES_BESIDE), 2 * (sSize.y + BLADES_ABOVE)))
	{
		for (i = 0; i < sPlan.iTurns; i++)
		{
			AddPicture(pcPictures, pcPictures->Find(pcPictures->GetThing(uiThing)->uiProp, sPlan.auiTurns[i]), &cSheet, i);
		}
	}
	cSheet.Kill();
	szFileName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPropBlades::AddPicture(CPropPictures* pcPictures, size uiPicture, CColourPicture* pcSheet, int32 iTurn)
{
	CArrayTemplate<SGroundBlade>	asPlaces;
	SBladeList*						psList;
	SInt32Vec2						sSize;
	size							ui;

	sSize.Init(pcPictures->Get(uiPicture)->cColours.GetWidth(), pcPictures->Get(uiPicture)->cColours.GetHeight());
	asPlaces.Init();
	ReadBlades(&asPlaces, pcSheet, iTurn * (sSize.x + 2 * BLADES_BESIDE), sSize, false);
	psList = masLists.Get(uiPicture);
	psList->uiFirst = (uint32)masBlades.NumElements();
	for (ui = 0; ui < asPlaces.NumElements(); ui++)
	{
		if (asPlaces.Get(ui)->uiPixels != 0)
		{
			masBlades.Add(asPlaces.Get(ui));
			psList->uiBlades++;
		}
	}
	asPlaces.Kill();
}

