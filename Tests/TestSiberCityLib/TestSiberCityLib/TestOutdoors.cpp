/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestSiberCityLib

Codaphela TestSiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestSiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestSiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/IntegerHelper.h"
#include "SiberCityLib/AreaGlow.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/FootPaths.h"
#include "SiberCityLib/LineBuilder.h"
#include "SiberCityLib/NeonDesigns.h"
#include "SiberCityLib/OpenGround.h"
#include "SiberCityLib/TableRows.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define VEHICLE_TOP		14	//Fine cells over a road that something may drive under.
#define HEDGE_KINDS		6
#define SHRUB_KINDS		4


//////////////////////////////////////////////////////////////////////////
//
// The best air first, and nothing's worse off for more of it.
//
//////////////////////////////////////////////////////////////////////////
void TestPlantHealth(void)
{
	int32	iAir;
	int32	aiHealths[PH_Max];

	memset(aiHealths, 0, sizeof(aiHealths));
	for (iAir = 0; iAir <= 200; iAir++)
	{
		aiHealths[COpenGround::GetHealthIn(iAir)]++;
		AssertTrue(COpenGround::GetHealthIn(iAir + 1) <= COpenGround::GetHealthIn(iAir));
	}
	AssertInt(PH_Dead, COpenGround::GetHealthIn(0));
	AssertInt(PH_Lush, COpenGround::GetHealthIn(200));
	for (iAir = 0; iAir < PH_Max; iAir++)
	{
		AssertTrue(aiHealths[iAir] > 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each design is of one thing that's plain itself.
//
//////////////////////////////////////////////////////////////////////////
void TestPropDesigns(void)
{
	uint16	uiProp;
	int32	iPick;
	int32	iDesigns;

	iDesigns = 0;
	for (uiProp = 0; uiProp < PR_Max; uiProp++)
	{
		AssertInt(GetPlainProp(uiProp), GetPlainProp(GetPlainProp(uiProp)));
		AssertInt(GetPlainProp(uiProp), GetPropDesign(GetPlainProp(uiProp), 0));
		iDesigns += (GetPlainProp(uiProp) != uiProp) ? 1 : 0;
		for (iPick = 0; iPick < 7; iPick++)
		{
			AssertInt(GetPlainProp(uiProp), GetPlainProp(GetPropDesign(GetPlainProp(uiProp), iPick)));
		}
	}
	AssertInt(41, iDesigns);		//The second game cells of a shelter, a stall and a bed with them.
	for (iPick = 0; iPick < 7; iPick++)
	{
		//A television looks the same once it breaks.
		AssertInt(GetPropDesign(PR_Television, iPick) == PR_Television ? 0 : GetPropDesign(PR_Television, iPick) - PR_Television2 + 1,
			GetPropDesign(PR_BrokenTelevision, iPick) - PR_BrokenTelevision);
	}
	AssertInt(PR_LampPost, GetPlainProp(PR_LampPost3));
	AssertInt(PR_LampPost2, GetPropDesign(PR_LampPost, 1));
	AssertInt(PR_LampPost3, GetPropDesign(PR_LampPost, 5));
	AssertInt(PR_Hydrant, GetPropDesign(PR_Hydrant, 5));
	AssertTrue(IsNeon(PR_NeonTotem));
	AssertTrue(IsNeon(PR_NeonTotem2));
	AssertFalse(IsNeon(PR_MapStand));
}


//////////////////////////////////////////////////////////////////////////
//
// All of what's out of doors is somewhere, and what floats is on water.
//
//////////////////////////////////////////////////////////////////////////
void TestOutdoorThings(CCity* pcCity)
{
	SCityProp*	psProp;
	size		uiProps;
	int32		aiProps[PR_Max];
	int32		iNone;
	int32		iDry;
	int32		iWet;
	int32		x;
	int32		y;
	int32		i;
	bool		bWater;
	bool		bFloats;

	memset(aiProps, 0, sizeof(aiProps));
	iDry = 0;
	iWet = 0;
	for (y = 0; y < pcCity->GetGrid()->GetDepth(); y++)
	{
		for (x = 0; x < pcCity->GetGrid()->GetWidth(); x++)
		{
			bWater = IsCanalWater(pcCity->GetLayout(), x, y);
			for (uiProps = pcCity->GetGrid()->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				aiProps[psProp->uiProp]++;
				if ((psProp->uiProp >= PR_LampPost2) && (psProp->uiProp <= PR_BarrelTable))
				{
					bFloats = ((psProp->uiProp >= PR_RowingBoat) && (psProp->uiProp < PR_MooringPost)) || ((psProp->uiProp >= PR_LockGate) && (psProp->uiProp < PR_SteelPipes));
					iDry += (bFloats && !bWater) ? 1 : 0;
					iWet += (!bFloats && bWater && (pcCity->GetGrid()->GetPropPlace(x, y, psProp).z < pcCity->GetGrid()->GetGroundHeight(x, y) + 2 * PATTERN_SIZE)) ? 1 : 0;	//A bridge may be over it.
				}
			}
		}
	}
	AssertInt(0, iDry);
	AssertInt(0, iWet);
	iNone = 0;
	for (i = PR_LampPost2; i <= PR_BarrelTable; i++)
	{
		iNone += (aiProps[i] == 0) ? 1 : 0;
	}
	AssertInt(0, iNone);

	//Each street has one kind of lamp or another.
	AssertTrue(aiProps[PR_LampPost] > 100);
	AssertTrue(aiProps[PR_LampPost2] > 100);
	AssertTrue(aiProps[PR_LampPost3] > 100);
}


//////////////////////////////////////////////////////////////////////////
//
// A street light on one arm is out over the road and not over the pavement, whichever way it's turned.
//
//////////////////////////////////////////////////////////////////////////
void TestLampsOverRoads(CCity* pcCity)
{
	SCityProp*	psProp;
	SInt32Vec2	sRoad;
	SInt32Vec2	sFine;
	SInt32Vec3	sPlace;
	size		uiProps;
	int32		iLamps;
	int32		iLit;
	int32		iAway;
	int32		i;
	int32		iIn;
	int32		x;
	int32		y;
	int32		z;

	iLamps = 0;
	iLit = 0;
	iAway = 0;
	for (y = 0; y < pcCity->GetGrid()->GetDepth(); y++)
	{
		for (x = 0; x < pcCity->GetGrid()->GetWidth(); x++)
		{
			for (uiProps = pcCity->GetGrid()->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				if (((psProp->uiProp != PR_LampPost) && (psProp->uiProp != PR_LampPost2)) || (pcCity->GetLayout()->GetGround(x, y) != CG_Pavement))
				{
					continue;
				}
				sRoad = GetBeside(x, y, (ECitySide)GetPropTurn(psProp));
				if (pcCity->GetLayout()->GetGround(sRoad.x, sRoad.y) > CG_Street)
				{
					continue;
				}
				iLamps++;
				sPlace = pcCity->GetGrid()->GetPropPlace(x, y, psProp);
				for (i = 0; i < PATTERN_SIZE * PATTERN_SIZE; i++)
				{
					iIn = i / PATTERN_SIZE;
					GetSidePlace((ECitySide)GetPropTurn(psProp), i % PATTERN_SIZE, iIn, &sFine.x, &sFine.y);
					for (z = 0; z < pcCity->GetGrid()->GetPropTable()->Get(psProp->uiProp)->iHeight; z++)
					{
						if (pcCity->GetGrid()->GetPropKind(x * PATTERN_SIZE + sFine.x, y * PATTERN_SIZE + sFine.y, sPlace.z + z) == FK_StreetLamp)
						{
							iLit += (iIn < PATTERN_SIZE / 2 - 1) ? 1 : 0;
							iAway += (iIn < PATTERN_SIZE / 2 - 1) ? 0 : 1;
						}
					}
				}
			}
		}
	}
	AssertTrue(iLamps > 200);
	AssertTrue(iLit >= iLamps * 2);
	AssertInt(0, iAway);
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing's in the way of trains and vehicles, up to the height of those.
//
//////////////////////////////////////////////////////////////////////////
void TestLinesAreClear(CCity* pcCity)
{
	SLayoutLine*	psLine;
	SInt32Vec2		sFine;
	size			ui;
	int32			iBase;
	int32			iWidth;
	int32			iLength;
	int32			iAcross;
	int32			iAlong;
	int32			iFirst;
	int32			iBlocked;
	int32			iLines;
	int32			z;

	iBlocked = 0;
	iLines = 0;
	for (ui = 0; ui < pcCity->GetLayout()->GetLines()->NumElements(); ui++)
	{
		psLine = pcCity->GetLayout()->GetLines()->Get(ui);
		if (psLine->eKind == LK_Canal)
		{
			continue;
		}
		iLines++;
		iFirst = (LINE_LANE_WIDTH + ((psLine->eKind == LK_Motorway) ? SLIP_WIDTH : 0)) * PATTERN_SIZE;
		iWidth = gasLineKinds[psLine->eKind].iWidth * PATTERN_SIZE - 2 * iFirst;
		iLength = (psLine->bAlongX ? psLine->cRect.GetWidth() : psLine->cRect.GetHeight()) * PATTERN_SIZE;
		iBase = GROUND_LOWEST + gasLineKinds[psLine->eKind].iHeight;
		for (iAlong = 0; iAlong < iLength; iAlong++)
		{
			for (iAcross = 4; iAcross < iWidth - 4; iAcross++)
			{
				sFine.x = psLine->cRect.GetLeft() * PATTERN_SIZE + (psLine->bAlongX ? iAlong : iFirst + iAcross);
				sFine.y = psLine->cRect.GetTop() * PATTERN_SIZE + (psLine->bAlongX ? iFirst + iAcross : iAlong);
				for (z = 3; z < VEHICLE_TOP; z++)
				{
					iBlocked += (pcCity->GetGrid()->GetPropKind(sFine.x, sFine.y, iBase + z) != FK_Air) ? 1 : 0;
				}
			}
		}
	}
	AssertInt(2, iLines);
	AssertInt(0, iBlocked);
}


//////////////////////////////////////////////////////////////////////////
//
// Every park of any size has trees and what else grows.
//
//////////////////////////////////////////////////////////////////////////
void TestParksAreGreen(CCity* pcCity)
{
	SLayoutLot*	psLot;
	SCityProp*	psProp;
	size		uiProps;
	size		ui;
	int32		iParks;
	int32		iBare;
	int32		iPlants;
	int32		x;
	int32		y;

	iParks = 0;
	iBare = 0;
	for (ui = 0; ui < pcCity->GetLayout()->GetLots()->NumElements(); ui++)
	{
		psLot = pcCity->GetLayout()->GetLots()->Get(ui);
		if ((psLot->eUse != LU_Park) || (psLot->cRect.GetWidth() < 12) || (psLot->cRect.GetHeight() < 12))
		{
			continue;
		}
		iPlants = 0;
		for (y = psLot->cRect.GetTop(); y < psLot->cRect.GetBottom(); y++)
		{
			for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight(); x++)
			{
				for (uiProps = pcCity->GetGrid()->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
				{
					iPlants += ((psProp->uiProp >= PR_PlaneLush) && (psProp->uiProp < PR_RugStripes)) ? 1 : 0;
				}
			}
		}
		iParks++;
		iBare += (iPlants < 8) ? 1 : 0;
	}
	AssertTrue(iParks > 3);
	AssertInt(0, iBare);
}


//////////////////////////////////////////////////////////////////////////
//
// None's on earth, which is shown as a broken concrete floor in places.
//
//////////////////////////////////////////////////////////////////////////
void TestTreesHaveGrass(CCity* pcCity)
{
	SCityProp*	psProp;
	size		uiProps;
	uint16		uiKind;
	int32		iGrass;
	int32		iEarth;
	int32		x;
	int32		y;
	int32		z;

	iGrass = 0;
	iEarth = 0;
	for (y = 0; y < pcCity->GetGrid()->GetDepth(); y++)
	{
		for (x = 0; x < pcCity->GetGrid()->GetWidth(); x++)
		{
			for (uiProps = pcCity->GetGrid()->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				if ((psProp->uiProp < PR_PlaneLush) || (psProp->uiProp > PR_SaplingDead))
				{
					continue;
				}
				for (z = pcCity->GetGrid()->GetGroundHeight(x, y) + 1; z > 0; z--)
				{
					uiKind = pcCity->GetGrid()->GetPatternKind(x * PATTERN_SIZE + PATTERN_SIZE / 2, y * PATTERN_SIZE + PATTERN_SIZE / 2, z);
					if (uiKind != FK_Air)
					{
						iGrass += ((uiKind == FK_Grass) || (uiKind == FK_PatchyGrass) || (uiKind == FK_DryGrass)) ? 1 : 0;
						iEarth += (uiKind == FK_Earth) ? 1 : 0;
						break;
					}
				}
			}
		}
	}
	AssertTrue(iGrass > 1000);
	AssertInt(0, iEarth);
}


//////////////////////////////////////////////////////////////////////////
//
// Some parks have a court that's lower, and it can be walked down to.
//
//////////////////////////////////////////////////////////////////////////
void TestSunkenParks(CCity* pcCity)
{
	SLayoutLot*	psLot;
	size		ui;
	int32		iSunken;
	int32		iSteep;
	int32		iOwn;
	int32		iLow;
	int32		x;
	int32		y;

	iSunken = 0;
	iSteep = 0;
	for (ui = 0; ui < pcCity->GetLayout()->GetLots()->NumElements(); ui++)
	{
		psLot = pcCity->GetLayout()->GetLots()->Get(ui);
		x = psLot->cRect.GetLeft() + psLot->cRect.GetWidth() / 2;
		y = psLot->cRect.GetTop() + psLot->cRect.GetHeight() / 2;
		iOwn = pcCity->GetGrid()->GetGroundHeight(psLot->cRect.GetLeft(), psLot->cRect.GetTop());
		iLow = pcCity->GetGrid()->GetGroundHeight(x, y);
		if ((psLot->eUse != LU_Park) || (iLow != iOwn - 6))
		{
			continue;
		}
		iSunken++;
		for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight() - 1; x++)
		{
			iSteep += (abs(pcCity->GetGrid()->GetGroundHeight(x + 1, y) - pcCity->GetGrid()->GetGroundHeight(x, y)) > 2) ? 1 : 0;
		}
	}
	AssertTrue(iSunken > 0);
	AssertInt(0, iSteep);
}


//////////////////////////////////////////////////////////////////////////
//
// Weeds, shrubs, hedges and saplings have ground to grow out of.  Where it's paved, only weeds do, and the paving's broken under them.  Bare earth is shown
// as broken concrete in places, so there too it's only weeds.  A planter has
// a tree or a shrub that stands on its earth, and what's for a planter is in one.
//
//////////////////////////////////////////////////////////////////////////
static void TestPlantsHaveGround(CCity* pcCity)
{
	SCityProp*	psProp;
	size		uiProps;
	uint16		uiProp;
	int32		iPlants;
	uint16		uiGround;
	int32		iBroken;
	int32		iPlanters;
	int32		iOnEarth;
	int32		iWrong;
	int32		iPits;
	int32		iBeds;
	uint16		uiHolder;		//A planter, a square of earth or a flower bed there, or PR_Max.
	int32		iTop;			//Where what's in it stands.
	int32		x;
	int32		y;
	bool		bBroken;

	iPlants = 0;
	iBroken = 0;
	iPlanters = 0;
	iPits = 0;
	iBeds = 0;
	iOnEarth = 0;
	iWrong = 0;
	for (y = 0; y < pcCity->GetGrid()->GetDepth(); y++)
	{
		for (x = 0; x < pcCity->GetGrid()->GetWidth(); x++)
		{
			bBroken = false;
			iTop = 0;
			uiHolder = PR_Max;
			uiGround = pcCity->GetGrid()->GetGroundKind(x, y);
			for (uiProps = pcCity->GetGrid()->GetProps(x, y, &psProp); uiProps > 0; uiProps--)
			{
				uiProp = GetPlainProp(psProp->uiProp);
				bBroken = bBroken || (uiProp == PR_BrokenPaving);
				if ((uiProp == PR_Planter) || (uiProp == PR_TreePit) || (uiProp == PR_FlowerBed))
				{
					iPlanters += (uiProp == PR_Planter) ? 1 : 0;
					iPits += (uiProp == PR_TreePit) ? 1 : 0;
					iBeds += (uiProp == PR_FlowerBed) ? 1 : 0;
					iWrong++;		//Until it has its plant, which is drawn after it.
					uiHolder = uiProp;
					iTop = pcCity->GetGrid()->GetPropPlace(x, y, psProp).z + ((uiProp != PR_TreePit) ? pcCity->GetGrid()->GetPropTable()->Get(uiProp)->iHeight : 0);
				}
				else if (uiHolder != PR_Max)
				{
					iWrong -= ((GetPlantHolder(uiProp) == uiHolder) && (pcCity->GetGrid()->GetPropPlace(x, y, psProp).z == iTop + ((uiProp == PR_BoxShrubDead) ? 1 : 0))) ? 1 : 0;		//Its trunk's too thin to count.
				}
				else if (GetPlantHolder(uiProp) != PR_Max)
				{
					iWrong++;
				}
				else if (IsRooted(uiProp))
				{
					iPlants++;
					iOnEarth += ((uiGround == FK_Earth) && !IsWeed(uiProp)) ? 1 : 0;
					if (IsHardGround(uiGround))
					{
						iBroken += bBroken ? 1 : 0;
						iWrong += (bBroken && (uiProp == PR_Weeds)) ? 0 : 1;
					}
				}
				psProp++;
			}
		}
	}
	AssertInt(0, iWrong);
	AssertInt(0, iOnEarth);
	AssertTrue(iPlanters > 20);
	AssertTrue(iPits > 5);
	AssertTrue(iBeds > 5);
	AssertTrue(iPlants > 1000);
	AssertTrue(iBroken > 40);
}


//////////////////////////////////////////////////////////////////////////
//
// Counts a plant if it's one of a row of kinds that begins at uiFirst and has a prop for each health, and adds its kind to those that its lot has.
//
//////////////////////////////////////////////////////////////////////////
static void CountPlant(uint16 uiProp, uint16 uiFirst, int32 iKinds, int32* piLotKinds, int32* piCounts)
{
	if ((uiProp >= uiFirst) && (uiProp < uiFirst + iKinds * PH_Max))
	{
		*piLotKinds |= 1 << ((uiProp - uiFirst) / PH_Max);
		piCounts[uiProp - uiFirst]++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int32 CountKinds(int32 iLotKinds)
{
	int32	iKinds;

	for (iKinds = 0; iLotKinds != 0; iLotKinds &= iLotKinds - 1)
	{
		iKinds++;
	}
	return iKinds;
}


//////////////////////////////////////////////////////////////////////////
//
// The city has every kind of hedge and shrub, each lush somewhere.  A lot's hedge is one kind all round it, and a lot has 2 kinds of shrubs at the most.
//
//////////////////////////////////////////////////////////////////////////
static void TestHedgesAndShrubs(CCity* pcCity)
{
	CArrayTemplate<int32>	aiHedges;		//The kinds that each lot has, a bit for each.
	CArrayTemplate<int32>	aiShrubs;
	CArrayLayoutLot*		pasLots;
	SLayoutLot*				psLot;
	SCityProp*				psProp;
	size					uiProps;
	size					ui;
	int32					aiHedgeCounts[HEDGE_KINDS * PH_Max];
	int32					aiShrubCounts[SHRUB_KINDS * PH_Max];
	int32					iMixed;
	int32					x;
	int32					y;
	int32					i;

	pasLots = pcCity->GetLayout()->GetLots();
	aiHedges.Init();
	aiHedges.Resize(pasLots->NumElements());
	aiHedges.Zero();
	aiShrubs.Init();
	aiShrubs.Resize(pasLots->NumElements());
	aiShrubs.Zero();
	memset(aiHedgeCounts, 0, sizeof(aiHedgeCounts));
	memset(aiShrubCounts, 0, sizeof(aiShrubCounts));
	for (y = 0; y < pcCity->GetGrid()->GetDepth(); y++)
	{
		for (x = 0; x < pcCity->GetGrid()->GetWidth(); x++)
		{
			psLot = pcCity->GetLayout()->GetLotAt(x, y);
			if (psLot != NULL)
			{
				ui = (size)(psLot - pasLots->GetData());
				for (uiProps = pcCity->GetGrid()->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
				{
					CountPlant(psProp->uiProp, PR_BoxHedgeLush, HEDGE_KINDS, aiHedges.Get(ui), aiHedgeCounts);
					if (psProp->uiProp != PR_PlumbagoShrubThin)		//A thicket has one, whatever its lot's kinds are.
					{
						CountPlant(psProp->uiProp, PR_PlumbagoShrubLush, SHRUB_KINDS, aiShrubs.Get(ui), aiShrubCounts);
					}
				}
			}
		}
	}

	iMixed = 0;
	for (ui = 0; ui < pasLots->NumElements(); ui++)
	{
		iMixed += ((CountKinds(*aiHedges.Get(ui)) > 1) || (CountKinds(*aiShrubs.Get(ui)) > 2)) ? 1 : 0;
	}
	AssertInt(0, iMixed);
	for (i = 0; i < HEDGE_KINDS; i++)
	{
		AssertTrue(aiHedgeCounts[i * PH_Max + PH_Lush] > 0);
	}
	for (i = 0; i < SHRUB_KINDS; i++)
	{
		AssertTrue(aiShrubCounts[i * PH_Max + PH_Lush] > 0);
	}
	aiShrubs.Kill();
	aiHedges.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A bank up from paving to paving is concrete.  A straight one's as high as the ground behind it, so that none of that shows over it.
//
//////////////////////////////////////////////////////////////////////////
static void TestPavedBanks(CCity* pcCity)
{
	SCityProp*	psProp;
	SInt32Vec2	sStep;
	SInt32Vec2	sBefore;
	size		uiProps;
	uint8		uiTurn;
	int32		iShape;
	int32		iWay;		//Up it: 0 for steps on grass, 1 for steps on concrete.
	int32		iBehind;	//Steps that go up towards whoever's looking.
	int32		iSteps;
	int32		iConcrete;
	int32		iOthers;
	int32		iWrong;
	int32		iRise;
	int32		iHigh;
	int32		iLow;		//Lower than what's behind them.
	int32		x;
	int32		y;
	bool		bHard;

	iBehind = 0;
	iSteps = 0;
	iConcrete = 0;
	iOthers = 0;
	iWrong = 0;
	iLow = 0;
	for (y = 0; y < pcCity->GetGrid()->GetDepth(); y++)
	{
		for (x = 0; x < pcCity->GetGrid()->GetWidth(); x++)
		{
			for (uiProps = pcCity->GetGrid()->GetProps(x, y, &psProp); uiProps > 0; uiProps--)
			{
				if ((psProp->uiProp >= PR_BankGrass2) && (psProp->uiProp <= PR_BankPath8))
				{
					uiTurn = psProp->uiPlace >> PROP_TURN_SHIFT;
					sStep = GetSideStep((ECitySide)uiTurn);
					sBefore = GetSideStep(GetSideBefore(uiTurn));
					iShape = (psProp->uiProp < PR_BankSteps2) ? (psProp->uiProp - PR_BankGrass2) / (PR_BankCornerGrass2 - PR_BankGrass2) % 4 : 0;
					bHard = IsHardGround(pcCity->GetGrid()->GetGroundKind(x, y));
					bHard = bHard && ((iShape == 1) || IsHardGround(pcCity->GetGrid()->GetGroundKind(x + sStep.x, y + sStep.y)));
					bHard = bHard && ((iShape != 2) || IsHardGround(pcCity->GetGrid()->GetGroundKind(x + sBefore.x, y + sBefore.y)));
					bHard = bHard && ((iShape != 1) || IsHardGround(pcCity->GetGrid()->GetGroundKind(x + sStep.x + sBefore.x, y + sStep.y + sBefore.y)));
					iWay = (psProp->uiProp >= PR_BankSteps2) ? (psProp->uiProp - PR_BankSteps2) % 3 : 2;
					iHigh = 2 + ((psProp->uiProp < PR_BankSteps2) ? (psProp->uiProp - PR_BankGrass2) % (PR_BankCornerGrass2 - PR_BankGrass2) : (psProp->uiProp - PR_BankSteps2) / 3);
					iRise = pcCity->GetGrid()->GetGroundHeight(x + sStep.x, y + sStep.y) - pcCity->GetGrid()->GetGroundHeight(x, y);
					iLow += ((iShape == 0) && (iHigh != Lesser(iRise, 8))) ? 1 : 0;
					iBehind += ((iWay != 2) && (uiTurn != CS_North) && (uiTurn != CS_West)) ? 1 : 0;
					iSteps += (iWay == 1) ? 1 : 0;
					if (((psProp->uiProp >= PR_BankConcrete2) && (psProp->uiProp < PR_BankSteps2)) || (iWay == 1))
					{
						iConcrete++;
					}
					else
					{
						iOthers++;
						iWrong += (bHard && (iShape != 3)) ? 1 : 0;		//What fills a hole goes up to whatever's round it.
					}
				}
				psProp++;
			}
		}
	}
	AssertInt(0, iWrong);
	AssertInt(0, iLow);
	AssertInt(0, iBehind);
	AssertTrue(iSteps > 5);
	AssertTrue(iConcrete > 200);
	AssertTrue(iOthers > 200);
}


//////////////////////////////////////////////////////////////////////////
//
// The bridge over a pond goes from the one bank to the other.  Going along the path round the pond instead is at least 4 game cells further, and
// nobody walks on the water.
//
//////////////////////////////////////////////////////////////////////////
void TestPondBridges(CCity* pcCity)
{
	CArrayTemplate<SInt32Vec2>	asWay;
	CFootPaths					cPaths;
	SCityProp*					psProp;
	SInt32Vec2					sAlong;
	SInt32Vec2					sFar;
	size						uiProps;
	int32						iBridges;
	int32						iWet;
	int32						iLong;
	int32						iRound;
	int32						x;
	int32						y;
	int32						i;
	bool						bBridge;
	bool						bEnd;

	asWay.Init();
	cPaths.Init();
	cPaths.Make(pcCity->GetLayout(), pcCity->GetGrid());
	iBridges = 0;
	iWet = 0;
	for (y = 0; y < pcCity->GetGrid()->GetDepth(); y++)
	{
		for (x = 0; x < pcCity->GetGrid()->GetWidth(); x++)
		{
			bBridge = false;
			bEnd = false;
			for (uiProps = pcCity->GetGrid()->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				bBridge = bBridge || (psProp->uiProp == PR_FootBridgeEnd) || (psProp->uiProp == PR_FootBridgeMiddle);
				if (psProp->uiProp == PR_FootBridgeEnd)
				{
					sAlong = ((GetPropTurn(psProp) & 1) == (GetSideOver(true, false) & 1)) ? SInt32Vec2(1, 0) : SInt32Vec2(0, 1);
					bEnd = pcCity->GetGrid()->GetGroundKind(x - sAlong.x, y - sAlong.y) != FK_Water;	//Of the two ends, the one that's come to first.
				}
			}
			iWet += (!bBridge && (pcCity->GetGrid()->GetGroundKind(x, y) == FK_Water) && cPaths.IsWalkable(x, y)) ? 1 : 0;
			if (!bEnd)
			{
				continue;
			}
			for (iLong = 0; pcCity->GetGrid()->GetGroundKind(x + sAlong.x * iLong, y + sAlong.y * iLong) == FK_Water; iLong++)
			{
				AssertTrue(cPaths.IsWalkable(x + sAlong.x * iLong, y + sAlong.y * iLong));
			}
			sFar.Init(x + sAlong.x * iLong, y + sAlong.y * iLong);
			AssertTrue(cPaths.FindWay(&asWay, SInt32Vec2(x - sAlong.x, y - sAlong.y), sFar));
			AssertInt(iLong + 2, (int32)asWay.NumElements());

			//The water's this far to each side of the middle.
			for (iRound = 0; pcCity->GetGrid()->GetGroundKind(x + sAlong.x * (iLong / 2) + sAlong.y * iRound, y + sAlong.y * (iLong / 2) + sAlong.x * iRound) == FK_Water; iRound++)
			{
			}
			i = iLong / 2 + 1;
			AssertTrue(iRound >= i);
			AssertTrue(i * 4 + (iRound - i) * 10 >= 20);
			iBridges++;
		}
	}
	AssertTrue(iBridges > 0);
	AssertInt(0, iWet);
	cPaths.Kill();
	asWay.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's a wall, a hedge or a fence along that side of a game cell.  A hedge fills a corner, so it's along both sides of one.
//
//////////////////////////////////////////////////////////////////////////
static bool HasEdge(CCityGrid* pcGrid, SInt32Vec2 sCell, ECitySide eSide)
{
	SCityProp*	psProp;
	size		uiProps;
	bool		bCorner;

	for (uiProps = pcGrid->GetProps(sCell.x, sCell.y, &psProp); uiProps > 0; uiProps--, psProp++)
	{
		bCorner = (psProp->uiProp == PR_LowWallCorner) || (psProp->uiProp == PR_ParkRailingCorner) || (psProp->uiProp == PR_RazorFenceCorner);
		if (((psProp->uiProp >= PR_LowWall) && (psProp->uiProp <= PR_TornFence)) && ((GetPropTurn(psProp) == eSide) || IsHedge(psProp->uiProp) || (bCorner && (GetSideAfter(eSide) == GetPropTurn(psProp)))))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What's along that side of a game cell right round a park: -1 where nothing's needed, as it's a path or a bank, or as a building's there.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountParkSide(CCity* pcCity, SInt32Vec2 sCell, ECitySide eSide)
{
	CCityGrid*	pcGrid;
	SCityProp*	psProp;
	SInt32Vec2	sBeside;
	SInt32Vec2	sWall;
	size		uiProps;
	int32		z;

	pcGrid = pcCity->GetGrid();
	sBeside = GetBeside(sCell.x, sCell.y, eSide);
	if (!pcCity->GetLayout()->IsInside(sBeside.x, sBeside.y) || (pcCity->GetLayout()->GetLotAt(sBeside.x, sBeside.y) == pcCity->GetLayout()->GetLotAt(sCell.x, sCell.y)))
	{
		return -1;
	}
	if (HasEdge(pcGrid, sCell, eSide) || HasEdge(pcGrid, sBeside, GetOppositeSide(eSide)))
	{
		return 1;
	}
	for (uiProps = pcGrid->GetProps(sCell.x, sCell.y, &psProp); uiProps > 0; uiProps--, psProp++)
	{
		if (IsBank(psProp->uiProp))
		{
			return -1;
		}
	}
	for (uiProps = pcGrid->GetProps(sBeside.x, sBeside.y, &psProp); uiProps > 0; uiProps--, psProp++)
	{
		if (IsStepBank(psProp->uiProp))
		{
			return -1;
		}
	}
	sWall.Init(sBeside.x * PATTERN_SIZE + PATTERN_SIZE / 2, sBeside.y * PATTERN_SIZE + PATTERN_SIZE / 2);
	sWall.x += (eSide == CS_East) ? -PATTERN_SIZE / 2 : ((eSide == CS_West) ? PATTERN_SIZE / 2 - 1 : 0);
	sWall.y += (eSide == CS_South) ? -PATTERN_SIZE / 2 : ((eSide == CS_North) ? PATTERN_SIZE / 2 - 1 : 0);
	for (z = 1; z < LEVELS_IN_STOREY * PATTERN_SIZE; z++)
	{
		if (pcGrid->GetPatternKind(sWall.x, sWall.y, pcGrid->GetGroundHeight(sCell.x, sCell.y) + z) != FK_Air)
		{
			return -1;
		}
	}
	return (pcGrid->GetGroundKind(sCell.x, sCell.y) == FK_PavingSlab) ? -1 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A park that has a fence has it all the way round, corners and all, but for its paths and its banks, and every park can be walked into.
//
//////////////////////////////////////////////////////////////////////////
static void TestParkFences(CCity* pcCity)
{
	CFootPaths	cPaths;
	SLayoutLot*	psLot;
	SCityProp*	psProp;
	SInt32Vec2	sBeside;
	size		uiProps;
	size		ui;
	int32		aiSides[2];		//Those of a park without anything along them, and with.
	int32		iFenced;
	int32		iFences;
	int32		iGaps;
	int32		iShut;
	int32		iWays;
	int32		iCorners;
	int32		iKind;
	int32		iSide;
	int32		x;
	int32		y;

	InitTestPaths(&cPaths, pcCity);
	iFenced = 0;
	iFences = 0;
	iGaps = 0;
	iShut = 0;
	iCorners = 0;
	for (ui = 0; ui < pcCity->GetLayout()->GetLots()->NumElements(); ui++)
	{
		psLot = pcCity->GetLayout()->GetLots()->Get(ui);
		if (psLot->eUse != LU_Park)
		{
			continue;
		}
		aiSides[0] = 0;
		aiSides[1] = 0;
		iWays = 0;
		for (y = psLot->cRect.GetTop(); y < psLot->cRect.GetBottom(); y++)
		{
			for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight(); x++)
			{
				for (iSide = 0; IsParkEdge(pcCity->GetLayout(), x, y) && (iSide < CS_Max); iSide++)
				{
					iKind = CountParkSide(pcCity, SInt32Vec2(x, y), (ECitySide)iSide);
					if (iKind >= 0)
					{
						aiSides[iKind]++;
					}
					sBeside = GetBeside(x, y, (ECitySide)iSide);
					if (pcCity->GetLayout()->IsInside(sBeside.x, sBeside.y) && (pcCity->GetLayout()->GetLotAt(sBeside.x, sBeside.y) != psLot))
					{
						iWays += (cPaths.IsWalkable(x, y) && cPaths.IsWalkable(sBeside.x, sBeside.y) && cPaths.CanStep(sBeside.x, sBeside.y, x, y)) ? 1 : 0;
					}
				}
				for (uiProps = pcCity->GetGrid()->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
				{
					iCorners += ((psProp->uiProp == PR_ParkRailingCorner) || (psProp->uiProp == PR_LowWallCorner)) ? 1 : 0;
				}
			}
		}
		iShut += (iWays == 0) ? 1 : 0;
		if (aiSides[1] > aiSides[0])
		{
			iFenced++;
			iFences += aiSides[1];
			iGaps += aiSides[0];
		}
	}
	gcLogger.Info2(IntToString(iFenced), " parks with a fence, along ", IntToString(iFences), " sides of game cells, with ", IntToString(iGaps), " gaps and ", IntToString(iCorners), " corners", NULL);
	AssertTrue(iFenced > 10);
	AssertTrue(iCorners > 10);
	AssertTrue(iGaps * 50 <= iFences);
	AssertInt(0, iShut);
	cPaths.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A square has its planters in a block in the middle, three by three, with two or three kinds of tree in them.
//
//////////////////////////////////////////////////////////////////////////
static void TestSquares(CCity* pcCity)
{
	CArrayTemplate<int32>	aiKinds;
	SLayoutLot*				psLot;
	SCityProp*				psProp;
	CInt32Rect				cBlock;
	size					uiProps;
	size					ui;
	int32					iHealths;
	int32					iPlanters;
	int32					iSquares;
	int32					iKind;
	int32					x;
	int32					y;

	iSquares = 0;
	iHealths = PR_StreetGinkgoLush - PR_StreetPlaneLush;
	for (ui = 0; ui < pcCity->GetLayout()->GetLots()->NumElements(); ui++)
	{
		psLot = pcCity->GetLayout()->GetLots()->Get(ui);
		if (psLot->eUse != LU_Park)
		{
			continue;
		}
		aiKinds.Init();
		iPlanters = 0;
		for (y = psLot->cRect.GetTop(); y < psLot->cRect.GetBottom(); y++)
		{
			for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight(); x++)
			{
				for (uiProps = pcCity->GetGrid()->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
				{
					if ((psProp->uiProp < PR_StreetPlaneLush) || (psProp->uiProp > PR_StreetKareeDead))
					{
						continue;
					}
					iKind = (psProp->uiProp - PR_StreetPlaneLush) / iHealths;
					if (!aiKinds.Contains(&iKind))
					{
						aiKinds.Add(&iKind);
					}
					if (iPlanters == 0)
					{
						cBlock.Init(x, y, x + 1, y + 1);
					}
					cBlock.GrowToContain(x, y);
					iPlanters++;
				}
			}
		}
		if (iPlanters > 0)
		{
			iSquares++;
			AssertTrue(iPlanters <= 9);
			AssertTrue((cBlock.GetWidth() <= 7) && (cBlock.GetHeight() <= 7));
			AssertTrue((iPlanters < 7) || (aiKinds.NumElements() >= 2));
			AssertTrue(aiKinds.NumElements() <= 3);
		}
		aiKinds.Kill();
	}
	AssertTrue(iSquares > 3);
}


//////////////////////////////////////////////////////////////////////////
//
// The neon that isn't on a wall: a park's is all of one colour and by its paths, with no more than one arch, which people walk through, and a car
// park has one sign at most.
//
//////////////////////////////////////////////////////////////////////////
static void TestStandingNeon(CCity* pcCity)
{
	CFootPaths		cPaths;
	SLayoutLot*		psLot;
	SCityProp*		psProp;
	SInt32Vec2		sBeside;
	size			uiProps;
	size			ui;
	int32			aiKinds[PR_ShackTubeAmber - PR_ParkNeonTreePink + 1];
	int32			iParks;
	int32			iLit;
	int32			iSigns;
	int32			iArches;
	int32			iColour;
	int32			iOthers;		//Of another colour than the park's first.
	int32			iAlone;			//With no path beside them.
	int32			iShut;			//Arches that nobody can walk to.
	int32			iCarParks;
	int32			x;
	int32			y;
	int32			i;
	bool			bPath;

	cPaths.Init();
	cPaths.Make(pcCity->GetLayout(), pcCity->GetGrid());
	memset(aiKinds, 0, sizeof(aiKinds));
	iParks = 0;
	iLit = 0;
	iOthers = 0;
	iAlone = 0;
	iShut = 0;
	iCarParks = 0;
	for (y = 0; y < pcCity->GetGrid()->GetDepth(); y++)
	{
		for (x = 0; x < pcCity->GetGrid()->GetWidth(); x++)
		{
			for (uiProps = pcCity->GetGrid()->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				if ((psProp->uiProp >= PR_ParkNeonTreePink) && (psProp->uiProp <= PR_ShackTubeAmber))
				{
					aiKinds[psProp->uiProp - PR_ParkNeonTreePink]++;
				}
			}
		}
	}
	for (ui = 0; ui < pcCity->GetLayout()->GetLots()->NumElements(); ui++)
	{
		psLot = pcCity->GetLayout()->GetLots()->Get(ui);
		iSigns = 0;
		iArches = 0;
		iColour = -1;
		for (y = psLot->cRect.GetTop(); y < psLot->cRect.GetBottom(); y++)
		{
			for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight(); x++)
			{
				for (uiProps = pcCity->GetGrid()->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
				{
					if ((psProp->uiProp < PR_ParkNeonTreePink) || (psProp->uiProp >= PR_ShackTubePink))
					{
						continue;
					}
					if (psProp->uiProp == PR_CarParkNeon)
					{
						AssertInt(LU_CarPark, psLot->eUse);
						iSigns++;
					}
					if (psProp->uiProp > PR_ParkNeonArchAmber)
					{
						continue;
					}
					AssertInt(LU_Park, psLot->eUse);
					i = (psProp->uiProp - PR_ParkNeonTreePink) % STANDING_COLOURS;
					iColour = (iColour < 0) ? i : iColour;
					iOthers += (i != iColour) ? 1 : 0;
					iSigns++;
					if (psProp->uiProp >= PR_ParkNeonArchPink)
					{
						iArches++;
						iShut += cPaths.IsWalkable(x, y) ? 0 : 1;
						continue;
					}
					bPath = false;
					for (i = 0; i < CS_Max; i++)
					{
						sBeside = GetBeside(x, y, (ECitySide)i);
						bPath = bPath || cPaths.IsWalkable(sBeside.x, sBeside.y);
					}
					iAlone += bPath ? 0 : 1;
				}
			}
		}
		if (psLot->eUse == LU_Park)
		{
			iParks++;
			iLit += (iSigns > 0) ? 1 : 0;
			AssertTrue(iSigns <= 4);
			AssertTrue(iArches <= 1);
		}
		else if (psLot->eUse == LU_CarPark)
		{
			iCarParks += (iSigns > 0) ? 1 : 0;
			AssertTrue(iSigns <= 1);
		}
	}
	gcLogger.Info2(IntToString(iLit), " of ", IntToString(iParks), " parks have neon, and ", IntToString(iCarParks), " car parks", NULL);
	AssertInt(0, iOthers);
	AssertInt(0, iAlone);
	AssertInt(0, iShut);
	AssertTrue(iLit * 10 >= iParks * 7);
	AssertTrue(iCarParks > 5);
	for (i = 0; i < (int32)NUM_ROWS(aiKinds); i++)
	{
		AssertTrue(aiKinds[i] > 0);
	}
	cPaths.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestOutdoors(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();

	TestPlantHealth();
	TestPropDesigns();
	cCity.Init();
	MakeCity(&cCity, 1);		//One whose canal has a lock.
	TestOutdoorThings(&cCity);
	TestLampsOverRoads(&cCity);
	TestLinesAreClear(&cCity);
	TestParksAreGreen(&cCity);
	TestTreesHaveGrass(&cCity);
	TestSunkenParks(&cCity);
	TestPlantsHaveGround(&cCity);
	TestHedgesAndShrubs(&cCity);
	TestPavedBanks(&cCity);
	TestPondBridges(&cCity);
	TestParkFences(&cCity);
	TestSquares(&cCity);
	TestStandingNeon(&cCity);
	cCity.Kill();

	ObjectsKill();
	TestStatistics();
}

