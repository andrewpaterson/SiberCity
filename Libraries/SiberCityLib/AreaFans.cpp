/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "AreaFans.h"
#include "Props.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaFans::Init(CPictureStore* pcStore)
{
	mpcStore = pcStore;
	LoadFanInside(&mcInside, pcStore->GetDirectory());
	mapsPictures.Init();
	masFans.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaFans::Kill(void)
{
	SFanPictures*	psPictures;
	size			ui;
	int32			i;

	for (ui = 0; ui < mapsPictures.NumElements(); ui++)
	{
		psPictures = mapsPictures.GetPtr(ui);
		for (i = 0; i < FAN_SWINGS * FAN_SPINS; i++)
		{
			if (psPictures->abMade[i])
			{
				psPictures->acRuns[i].Kill();
			}
		}
		psPictures->cDepths.Kill();
		SafeFree(psPictures);
	}
	masFans.Kill();
	mapsPictures.Kill();
	mcInside.Kill();
	mpcStore = NULL;
}
size CAreaFans::NumFans(void) const { return masFans.NumElements(); }
SAreaFan* CAreaFans::GetFan(uint32 uiFan)
{
	size	ui;

	for (ui = 0; ui < masFans.NumElements(); ui++)
	{
		if (masFans.Get(ui)->uiFan == uiFan)
		{
			return masFans.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// SIZE_MAX if its blades can't be seen on that turn.
//
//////////////////////////////////////////////////////////////////////////
size CAreaFans::FindPictures(SPropPicture* psProp, size uiPropPicture)
{
	SFanPictures*	psPictures;
	SFanDisc		sDisc;
	size			ui;

	for (ui = 0; ui < mapsPictures.NumElements(); ui++)
	{
		psPictures = mapsPictures.GetPtr(ui);
		if ((psPictures->uiPicture == SIZE_MAX) && (psPictures->uiProp == psProp->uiProp) && (psPictures->uiTurn == psProp->uiTurn))
		{
			return ui;
		}
	}
	if (!FindFanDisc(psProp, &sDisc))
	{
		return SIZE_MAX;
	}
	psPictures = NewMalloc<SFanPictures>();
	psPictures->uiPicture = SIZE_MAX;
	psPictures->eSide = CS_North;
	psPictures->bUpper = false;
	psPictures->fMiddle = 0.0f;
	psPictures->uiProp = psProp->uiProp;
	psPictures->uiTurn = psProp->uiTurn;
	psPictures->sDisc = sDisc;
	psPictures->cDepths.Init();
	mpcStore->GetPropPictures()->DrawDepths(&psPictures->cDepths, uiPropPicture);
	memset(psPictures->abMade, 0, sizeof(psPictures->abMade));
	mapsPictures.Add(psPictures);
	return mapsPictures.NumElements() - 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CAreaFans::FindInside(size uiPicture, ECitySide eSide, bool bUpper, float32 fMiddle)
{
	SFanPictures*	psPictures;
	size			ui;

	for (ui = 0; ui < mapsPictures.NumElements(); ui++)
	{
		if (mapsPictures.GetPtr(ui)->uiPicture == uiPicture)
		{
			return ui;
		}
	}
	psPictures = NewMalloc<SFanPictures>();
	psPictures->uiPicture = uiPicture;
	psPictures->eSide = eSide;
	psPictures->bUpper = bUpper;
	psPictures->fMiddle = fMiddle;
	psPictures->uiProp = PR_Max;
	psPictures->uiTurn = 0;
	psPictures->sDisc.iNeck = 0;
	psPictures->cDepths.Init();
	memset(psPictures->abMade, 0, sizeof(psPictures->abMade));
	mapsPictures.Add(psPictures);
	return mapsPictures.NumElements() - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whenever the area's pictures are chosen.
//
//////////////////////////////////////////////////////////////////////////
void CAreaFans::Find(Ptr<CCityArea> pArea, CCityFans* pcFans)
{
	SAreaPicture*	psShown;
	SPropPicture*	psProp;
	SAreaFan		sFan;
	ECitySide		eSide;
	bool			bUpper;
	float32			fMiddle;
	size			ui;

	masFans.ReInit();
	for (ui = 0; ui < pArea->NumShown(); ui++)
	{
		psShown = pArea->GetShown(ui);
		sFan.pcLast = NULL;
		if (mpcStore->GetWalls()->HasFarFan(psShown->uiPicture, &eSide, &bUpper, &fMiddle))
		{
			sFan.uiShown = ui;
			sFan.uiFan = pcFans->Find(psShown->uiX, psShown->uiY, FN_Wall, (uint16)(psShown->uiLevel / LEVELS_IN_STOREY * LEVELS_IN_STOREY));
			sFan.uiPictures = FindInside(psShown->uiPicture, eSide, bUpper, fMiddle);
			if (sFan.uiFan != CITY_FAN_NONE)
			{
				masFans.Add(&sFan);
			}
			continue;
		}
		psProp = mpcStore->IsProp(psShown->uiPicture) ? mpcStore->GetProp(psShown->uiPicture) : NULL;
		if ((psProp == NULL) || !IsDrawnFan(psProp->uiProp))
		{
			continue;
		}
		sFan.uiShown = ui;
		sFan.uiFan = pcFans->Find(psShown->uiX, psShown->uiY, (uint8)((psProp->uiProp == PR_StandingFan) ? FN_Standing : FN_Street), psShown->uiLevel);
		sFan.uiPictures = (sFan.uiFan != CITY_FAN_NONE) ? FindPictures(psProp, mpcStore->GetPropPictures()->Find(psProp->uiProp, psProp->uiTurn)) : SIZE_MAX;
		if (sFan.uiPictures != SIZE_MAX)
		{
			masFans.Add(&sFan);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CRunPicture* CAreaFans::GetRuns(CCityArea* pcArea, SFanPictures* psPictures, int32 iSwing, int32 iSpin)
{
	SPropPicture*	psProp;
	CColourPicture	cColours;
	CDepthPicture	cDepths;
	int32			iMade;

	iMade = iSwing * FAN_SPINS + iSpin;
	if (!psPictures->abMade[iMade])
	{
		if (psPictures->uiPicture != SIZE_MAX)
		{
			cColours.Init();
			cColours.Copy(mpcStore->GetColours(psPictures->uiPicture));
			cDepths.Init();
			cDepths.Copy(pcArea->GetDepths()->GetPicture(psPictures->uiPicture));
			DrawFanInside(&cColours, &mcInside, psPictures->eSide, psPictures->bUpper, psPictures->fMiddle, iSpin);
		}
		else
		{
			psProp = mpcStore->GetPropPictures()->Get(mpcStore->GetPropPictures()->Find(psPictures->uiProp, psPictures->uiTurn));
			cColours.Init(psProp->cColours.GetWidth() + 2 * FAN_BESIDE, psProp->cColours.GetHeight() + 2 * FAN_BESIDE);
			cDepths.Init(cColours.GetWidth(), cColours.GetHeight());
			DrawFan(psProp, &psPictures->cDepths, &psPictures->sDisc, iSwing, iSpin, &cColours, &cDepths);
		}
		psPictures->acRuns[iMade].Init();
		psPictures->acRuns[iMade].Make(&cColours, &cDepths, NULL, 0, pcArea->GetDrawer()->IsBlueFirst());
		psPictures->abMade[iMade] = true;
		cDepths.Kill();
		cColours.Kill();
	}
	return &psPictures->acRuns[iMade];
}


//////////////////////////////////////////////////////////////////////////
//
// How they are when the area's next drawn.  A door that's open in the same picture is left as it is.
//
//////////////////////////////////////////////////////////////////////////
void CAreaFans::Choose(Ptr<CCityArea> pArea, CFansNow* pcNow, uint32 uiTick)
{
	SAreaFan*		psFan;
	SAreaLook*		psLook;
	SFanPictures*	psPictures;
	int32			iSwing;
	int32			iBeside;
	size			ui;

	for (ui = 0; ui < masFans.NumElements(); ui++)
	{
		psFan = masFans.Get(ui);
		psPictures = mapsPictures.GetPtr(psFan->uiPictures);
		psLook = pArea->GetDrawer()->GetLook(psFan->uiShown);
		if ((psPictures->uiPicture != SIZE_MAX) && (psLook->pcInstead != NULL) && (psLook->pcInstead != psFan->pcLast))
		{
			continue;
		}
		iSwing = (psPictures->sDisc.iNeck != 0) ? pcNow->GetSwing(psFan->uiFan, uiTick, FAN_SWINGS) : FAN_SWINGS / 2;
		psFan->pcLast = GetRuns(&pArea, psPictures, iSwing, pcNow->GetTurned(psFan->uiFan, uiTick) * FAN_SPINS / FAN_ROUND);
		psLook->pcInstead = psFan->pcLast;
		iBeside = (psPictures->uiPicture != SIZE_MAX) ? 0 : -FAN_BESIDE;
		psLook->sInstead.Init(iBeside, iBeside);
		psLook->iInstead = 0;
		psLook->bNearer = false;
	}
}

