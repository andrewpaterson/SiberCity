/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdio.h>
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/PointerFunctions.h"
#include "Models.h"
#include "NeonModels.h"
#include "CardRoomModels.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModels::Init(void)
{
	mapcModels.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModels::Kill(void)
{
	CModel*	pcModel;
	size	ui;

	for (ui = 0; ui < mapcModels.NumElements(); ui++)
	{
		pcModel = mapcModels.GetPtr(ui);
		SafeKill(pcModel);
	}
	mapcModels.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CModel* CModels::Add(const char* szName, int32 iWide, int32 iDeep, int32 iSides)
{
	CModel*	pcModel;

	pcModel = NewMalloc<CModel>();
	pcModel->Init(szName, iWide, iDeep, iSides);
	mapcModels.Add(pcModel);
	return pcModel;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CModels::NumModels(void) const
{
	return mapcModels.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CModel* CModels::Get(size ui)
{
	return mapcModels.GetPtr(ui);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CModel* CModels::Get(const char* szName)
{
	size	ui;

	for (ui = 0; ui < mapcModels.NumElements(); ui++)
	{
		if (mapcModels.GetPtr(ui)->mszName.Equals(szName))
		{
			return mapcModels.GetPtr(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CModels::HasAll(int32 iNames, char** aszNames)
{
	int32	i;

	for (i = 0; i < iNames; i++)
	{
		if (Get(aszNames[i]) == NULL)
		{
			printf("nothing's called %s\n", aszNames[i]);
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddEveryModel(CModels* pcModels)
{
	AddRoofModels(pcModels);
	AddYardModels(pcModels);
	AddCanalModels(pcModels);
	AddHomeModels(pcModels);
	AddOfficeModels(pcModels);
	AddShopModels(pcModels);
	AddWorksModels(pcModels);
	AddHungModels(pcModels);
	AddNeonModels(pcModels);
	AddWallModels(pcModels);
	AddSlumWallModels(pcModels);
	AddTreeModels(pcModels);
	AddParkModels(pcModels);
	AddBankModels(pcModels);
	AddGroundModels(pcModels);
	AddIndoorModels(pcModels);
	AddOutdoorModels(pcModels);
	AddTreasureModels(pcModels);
	AddMoneyModels(pcModels);
	AddDealerModels(pcModels);
	AddSlumModels(pcModels);
	AddBrokenModels(pcModels);
	AddPrisonModels(pcModels);
	AddAmbulanceModels(pcModels);
	AddHealingModels(pcModels);
	AddFarewellModels(pcModels);
	AddLawSign(pcModels);
	AddSmashedModels(pcModels);
	AddStoreModels(pcModels);
	AddFullBinModels(pcModels);
	AddStandingNeon(pcModels);
	AddCardRoomModels(pcModels);
	AddShopNeon(pcModels);
	AddFullRoomBin(pcModels);
	AddBacks(pcModels);
}

