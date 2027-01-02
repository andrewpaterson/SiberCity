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
#ifndef __MODELS_H__
#define __MODELS_H__
#include "Model.h"


//Every prop that's made of solids, in the order the city numbers them.
class CModels
{
protected:
	CArrayTemplatePtr<CModel>	mapcModels;

public:
	void		Init(void);
	void		Kill(void);

	CModel*		Add(const char* szName, int32 iWide = 1, int32 iDeep = 1, int32 iSides = MODEL_TURNS);

	size		NumModels(void) const;
	CModel*		Get(size ui);
	CModel*		Get(const char* szName);		//NULL if none is called that.
	bool		HasAll(int32 iNames, char** aszNames);		//Says which isn't one.
};


void	AddEveryModel(CModels* pcModels);			//All of these, in that order.
void	AddRoofModels(CModels* pcModels);
void	AddYardModels(CModels* pcModels);
void	AddCanalModels(CModels* pcModels);
void	AddHomeModels(CModels* pcModels);
void	AddOfficeModels(CModels* pcModels);
void	AddShopModels(CModels* pcModels);
void	AddWorksModels(CModels* pcModels);
void	AddHungModels(CModels* pcModels);
void	AddNeonModels(CModels* pcModels);
void	AddWallModels(CModels* pcModels);
void	AddSlumWallModels(CModels* pcModels);
void	AddTreeModels(CModels* pcModels);
void	AddParkModels(CModels* pcModels);
void	AddBankModels(CModels* pcModels);
void	AddGroundModels(CModels* pcModels);
void	AddIndoorModels(CModels* pcModels);
void	AddOutdoorModels(CModels* pcModels);
void	AddTreasureModels(CModels* pcModels);
void	AddMoneyModels(CModels* pcModels);
void	AddDealerModels(CModels* pcModels);
void	AddSlumModels(CModels* pcModels);
void	AddPrisonModels(CModels* pcModels);
void	AddAmbulanceModels(CModels* pcModels);
void	AddHealingModels(CModels* pcModels);
void	AddFarewellModels(CModels* pcModels);
void	AddBrokenModels(CModels* pcModels);
void	AddSmashedModels(CModels* pcModels);
void	AddStoreModels(CModels* pcModels);
void	AddFullBinModels(CModels* pcModels);
void	AddFullRoomBin(CModels* pcModels);
void	AddBacks(CModels* pcModels);				//To those of them that would be plain from behind.
void	AddTurningModels(CModels* pcModels, int32 iTurns);
void	AddSwingModels(CModels* pcModels, int32 iWays);
void	AddRingModels(CModels* pcModels, int32 iWays);		//The brass rings, each of the ways they are to one another as they go round.
void	AddPlainModels(CModels* pcModels);			//Not among those.


#endif // __MODELS_H__
