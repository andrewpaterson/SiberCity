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
#include <stdlib.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityTraffic.h"
#include "SiberCityLib/FootPaths.h"
#include "SiberCityLib/PropPictures.h"
#include "SiberCityLib/ServiceParking.h"
#include "SiberCityLib/VehiclePictures.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_PARKED_PICTURES	"Output" _FS_ "Parked"


//////////////////////////////////////////////////////////////////////////
//
// The vehicle of the lot that's over the pavement from something parked at
// a kerb, which is on its left.  VK_Max if there's no lot there.
//
//////////////////////////////////////////////////////////////////////////
static uint8 GetServiceBeside(CCityLayout* pcLayout, SInt32Vec2 sCell, ECitySide eTurn)
{
	SInt32Vec2	sStep;
	uint16		uiLot;
	int32		i;

	sStep = GetSideStep((ECitySide)((eTurn + 3) & 3));
	for (i = 1; i <= PAVEMENT_MOST; i++)
	{
		if (!pcLayout->IsInside(sCell.x + i * sStep.x, sCell.y + i * sStep.y))
		{
			return VK_Max;
		}
		uiLot = pcLayout->GetCell(sCell.x + i * sStep.x, sCell.y + i * sStep.y)->uiLot;
		if (uiLot != CITY_NONE)
		{
			return GetServiceVehicle(pcLayout->GetLots()->Get(uiLot)->eUse);
		}
	}
	return VK_Max;
}


/** The police's cars are at police stations or at the kerb before them and nowhere else, and so on: whole, on the level, and out of the way. **/
static void TestServiceVehicles(void)
{
	CCity		cCity;
	CFootPaths	cPaths;
	SCityProp*	psProp;
	SCityProp*	psTail;
	SInt32Vec2	sBehind;
	SInt32Vec2	sDoor;
	size		uiLot;
	uint8		uiKind;
	int32		aiKinds[VK_Max];
	int32		iInLots;
	int32		iWrong;
	int32		iTurn;
	int32		iStreet;
	int32		iBefore;
	int32		iInTheWay;
	int32		x;
	int32		y;

	cCity.Init();
	MakeCity(&cCity, 2, 256, 256);
	InitTestPaths(&cPaths, &cCity);
	memset(aiKinds, 0, sizeof(aiKinds));
	iInLots = 0;
	iWrong = 0;
	iStreet = 0;
	iBefore = 0;
	iInTheWay = 0;
	for (y = 0; y < 256; y++)
	{
		for (x = 0; x < 256; x++)
		{
			//Nothing's put before them on the pavement, but for what lies flat.
			if ((cCity.GetLayout()->GetGround(x, y) == CG_Pavement) && IsBeforeServiceVehicle(cCity.GetLayout(), cCity.GetGrid(), x, y))
			{
				iBefore++;
				iInTheWay += cCity.GetGrid()->HasSolid(x * PATTERN_SIZE + PATTERN_SIZE / 2, y * PATTERN_SIZE + PATTERN_SIZE / 2, cCity.GetGrid()->GetGroundHeight(x, y) + PROP_FOOT + 1, 3) ? 1 : 0;
			}
			if ((cCity.GetGrid()->GetProps(x, y, &psProp) == 0) || !IsOwnVehicle(psProp->uiProp) || IsTail(psProp->uiProp))
			{
				continue;
			}
			uiKind = GetVehicleKind(psProp->uiProp);
			aiKinds[uiKind]++;
			iTurn = psProp->uiPlace >> PROP_TURN_SHIFT;
			sBehind = GetSideStep(GetOppositeSide((ECitySide)iTurn));
			iWrong += ((cCity.GetGrid()->GetProps(x + sBehind.x, y + sBehind.y, &psTail) > 0) && (psTail->uiProp == GetOtherHalf(psProp->uiProp)) && (psTail->uiLevel == psProp->uiLevel)) ? 0 : 1;
			iWrong += (cCity.GetGrid()->GetGroundLevel(x + sBehind.x, y + sBehind.y) == cCity.GetGrid()->GetGroundLevel(x, y)) ? 0 : 1;
			uiLot = cCity.GetLayout()->GetCell(x, y)->uiLot;
			if (uiLot == CITY_NONE)
			{
				iStreet++;
				iWrong += (GetServiceBeside(cCity.GetLayout(), SInt32Vec2(x, y), (ECitySide)iTurn) == uiKind) ? 0 : 1;
				iWrong += (uiKind != VK_RubbishTruck) ? 0 : 1;
				continue;
			}
			iInLots++;
			iWrong += (GetServiceVehicle(cCity.GetLayout()->GetLots()->Get(uiLot)->eUse) == uiKind) ? 0 : 1;
			iWrong += (iTurn == (int32)cCity.GetLayout()->GetLots()->Get(uiLot)->eFront) ? 0 : 1;
		}
	}
	AssertInt(0, iWrong);
	AssertInt((int32)cCity.GetMade()->uiServiceVehicles, iInLots);
	AssertTrue(iBefore > 0);
	AssertInt(0, iInTheWay);
	AssertTrue(iStreet > 0);
	AssertTrue(aiKinds[VK_Police] > 0);
	AssertTrue(aiKinds[VK_Ambulance] > 0);

	//Everybody can still get to the doors of the lots that have them.
	for (uiLot = 0; uiLot < cCity.GetRecords()->NumLots(); uiLot++)
	{
		if (GetServiceVehicle((ELotUse)cCity.GetRecords()->GetLot(uiLot)->uiUse) != VK_Max)
		{
			sDoor.Init(cCity.GetRecords()->GetLot(uiLot)->uiDoorX, cCity.GetRecords()->GetLot(uiLot)->uiDoorY);
			iWrong += cPaths.IsWalkable(sDoor.x, sDoor.y) ? 0 : 1;
		}
	}
	AssertInt(0, iWrong);
	cPaths.Kill();
	cCity.Kill();
}


/** Each has its number, its halves and its kind, and is painted as it is when it's driving. **/
static void TestServiceProps(void)
{
	static const uint8	auiKinds[] = {VK_Police, VK_Ambulance, VK_RubbishTruck};
	CPropTable			cProps;
	CPropPictures		cPictures;
	CColourPicture		cSheet;
	CFileUtil			cFileUtil;
	SPropPicture*		psPicture;
	uint16				uiNose;
	uint8				uiTurn;
	size				ui;
	uint16				uiProp;
	bool				bMiddle;
	int32				iPainted;
	int32				iWrong;
	int32				x;
	int32				y;

	cProps.Init();
	for (ui = 0; ui < sizeof(auiKinds); ui++)
	{
		uiNose = GetVehicleProp(auiKinds[ui], 0);
		AssertTrue(IsVehicle(uiNose));
		AssertFalse(IsTail(uiNose));
		AssertTrue(IsTail((uint16)(uiNose + 1)));
		AssertInt(uiNose + 1, GetOtherHalf(uiNose));
		AssertInt(uiNose, GetOtherHalf((uint16)(uiNose + 1)));
		AssertInt(auiKinds[ui], GetVehicleKind(uiNose));
		AssertInt(auiKinds[ui], GetVehicleKind((uint16)(uiNose + 1)));
		AssertInt(0, GetVehicleColour(uiNose));
		AssertTrue(cProps.Get(uiNose)->iHeight > 4);
	}
	AssertTrue(cProps.Find("ambulance tail", &uiProp));
	AssertInt(PR_AmbulanceTail, uiProp);
	AssertFalse(IsVehicle(PR_Sign));

	//They're painted from the sheets of those that are driving.
	cPictures.Init(&cProps, NULL);
	AssertFalse(cPictures.Get(cPictures.Find(PR_AmbulanceNose, CS_East))->bFinished);
	cPictures.Kill();
	AssertTrue(cFileUtil.RemoveDir(TEST_PARKED_PICTURES));
	AssertTrue(cFileUtil.TouchDir(TEST_PARKED_PICTURES _FS_ "Vehicles"));
	cSheet.Init(VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_DOWN * VEHICLE_WHOLE_BOX);
	for (y = 0; y < cSheet.GetHeight(); y++)
	{
		for (x = 0; x < cSheet.GetWidth(); x++)
		{
			//No more than the middle of each, as no vehicle fills its box.
			bMiddle = (abs(x % VEHICLE_WHOLE_BOX - VEHICLE_WHOLE_BOX_X) < 24) && (abs(y % VEHICLE_WHOLE_BOX - VEHICLE_WHOLE_BOX_Y + 12) < 24);
			cSheet.Set(x, y, !bMiddle ? COLOUR_CLEAR : Set32BitColour((uint32)(10 + (x / VEHICLE_WHOLE_BOX + y / VEHICLE_WHOLE_BOX * VEHICLE_SHEET_ACROSS) * 10), (uint32)20, (uint32)30, (uint32)255));
		}
	}
	AssertTrue(cSheet.Save(TEST_PARKED_PICTURES _FS_ "Vehicles" _FS_ "ambulance.png"));
	cSheet.Kill();
	cPictures.Init(&cProps, TEST_PARKED_PICTURES);
	for (uiTurn = 0; uiTurn < CS_Max; uiTurn++)
	{
		for (ui = 0; ui < 2; ui++)
		{
			//Its tail is turned the other way.
			psPicture = cPictures.Get(cPictures.Find((uint16)(PR_AmbulanceNose + ui), (uint8)((uiTurn + ui * 2) & 3)));
			AssertTrue(psPicture->bFinished);
			iPainted = 0;
			iWrong = 0;
			for (y = 0; y < psPicture->cColours.GetHeight(); y++)
			{
				for (x = 0; x < psPicture->cColours.GetWidth(); x++)
				{
					if ((psPicture->cColours.Get(x, y) & 0xffff00) == (Set32BitColour((uint32)0, (uint32)20, (uint32)30, (uint32)255) & 0xffff00))
					{
						iPainted++;
						iWrong += (psPicture->cColours.Get(x, y) == Set32BitColour((uint32)(10 + uiTurn * 30), (uint32)20, (uint32)30, (uint32)255)) ? 0 : 1;
					}
				}
			}
			AssertTrue(iPainted > 100);
			AssertInt(0, iWrong);
		}
	}
	AssertFalse(cPictures.Get(cPictures.Find(PR_PoliceCarNose, CS_East))->bFinished);
	cPictures.Kill();
	cProps.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestServiceParking(void)
{
	BeginTests();
	ObjectsInit();

	TestServiceProps();
	TestServiceVehicles();

	ObjectsKill(false);
	TestStatistics();
}
