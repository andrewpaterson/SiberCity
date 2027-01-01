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
#include "SiberCityLib/CityTraffic.h"
#include "SiberCityLib/PropPictures.h"
#include "SiberCityLib/Props.h"
#include "SiberCityLib/VehicleColours.h"
#include "SiberCityLib/VehiclePictures.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"


#define TEST_VEHICLE_PICTURES	".." _FS_ ".." _FS_ ".." _FS_ "Pictures"
#define TEST_LAMP_PIXELS		40		//At least so many of each lamp are seen.


//////////////////////////////////////////////////////////////////////////
//
// Each colour of a kind is picked by some of the chances, a taxi's by more
// than one car in five.
//
//////////////////////////////////////////////////////////////////////////
void TestVehicleColoursPicked(void)
{
	int32	aiPicked[VEHICLE_COLOURS];
	int32	iKind;
	int32	i;

	for (iKind = 0; iKind < VEHICLE_KINDS; iKind++)
	{
		for (i = 0; i < VEHICLE_COLOURS; i++)
		{
			aiPicked[i] = 0;
		}
		for (i = 0; i < 100; i++)
		{
			aiPicked[PickVehicleColour((uint8)iKind, i)]++;
		}
		for (i = 0; i < VEHICLE_COLOURS; i++)
		{
			AssertTrue(aiPicked[i] >= 20);
		}
	}
	AssertInt(0, PickVehicleColour(VK_Car, 0));
	AssertInt(TAXI_COLOUR, PickVehicleColour(VK_Car, 99));
}


//////////////////////////////////////////////////////////////////////////
//
// The body changes, its shades still in order.  Grey glass, lamps and what
// isn't there don't.
//
//////////////////////////////////////////////////////////////////////////
void TestVehicleColoursBody(void)
{
	CColourPicture	cPicture;
	SColourHue		sLight;
	SColourHue		sDark;
	ARGB32			sBody;
	ARGB32			sShade;
	ARGB32			sGlass;
	ARGB32			sLamp;

	sBody = Set32BitColour((uint32)47, (uint32)78, (uint32)84, (uint32)255);
	sShade = Set32BitColour((uint32)24, (uint32)39, (uint32)42, (uint32)255);
	sGlass = Set32BitColour((uint32)40, (uint32)40, (uint32)40, (uint32)255);
	sLamp = Set32BitColour((uint32)240, (uint32)90, (uint32)60, (uint32)255);
	cPicture.Init(5, 1);
	cPicture.Fill(COLOUR_CLEAR);
	cPicture.Set(0, 0, sBody);
	cPicture.Set(1, 0, sShade);
	cPicture.Set(2, 0, sGlass);
	cPicture.Set(3, 0, sLamp);

	ColourVehicle(&cPicture, VK_Car, 0);
	AssertIntHex(sBody, cPicture.Get(0, 0));

	ColourVehicle(&cPicture, VK_Car, TAXI_COLOUR);
	sLight = GetColourHue(cPicture.Get(0, 0));
	sDark = GetColourHue(cPicture.Get(1, 0));
	AssertTrue((sLight.iHue > 20) && (sLight.iHue < 50));
	AssertTrue((sDark.iHue > 20) && (sDark.iHue < 50));
	AssertTrue(sLight.iBrightness > sDark.iBrightness + 20);
	AssertIntHex(sGlass, cPicture.Get(2, 0));
	AssertIntHex(sLamp, cPicture.Get(3, 0));
	AssertIntHex(COLOUR_CLEAR, cPicture.Get(4, 0));
	cPicture.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whichever has two blue ones: they're lit by turns and out together, and
// aren't red.
//
//////////////////////////////////////////////////////////////////////////
static void TestTwoBlueBeacons(uint8 uiKind)
{
	CPropTable			cProps;
	CPropPictures		cPictures;
	CVehiclePictures	cVehicles;
	CColourPicture*		pcOut;
	CColourPicture*		pcFirst;
	CColourPicture*		pcSecond;
	ARGB32				sOut;
	ARGB32				sFirst;
	ARGB32				sSecond;
	int32				aiLit[2];
	int32				iRed;
	int32				x;
	int32				y;
	uint8				uiHeading;

	cProps.Init();
	cPictures.Init(&cProps, TEST_VEHICLE_PICTURES);
	cVehicles.Init(&cProps, &cPictures, TEST_VEHICLE_PICTURES);
	for (uiHeading = 0; uiHeading < VEHICLE_HEADINGS; uiHeading++)
	{
		pcOut = &cVehicles.Get(uiKind, BEACON_OUT, uiHeading)->cColours;
		pcFirst = &cVehicles.Get(uiKind, BEACON_RED, uiHeading)->cColours;
		pcSecond = &cVehicles.Get(uiKind, BEACON_BLUE, uiHeading)->cColours;
		aiLit[0] = 0;
		aiLit[1] = 0;
		iRed = 0;
		for (y = 0; y < pcOut->GetHeight(); y++)
		{
			for (x = 0; x < pcOut->GetWidth(); x++)
			{
				sOut = pcOut->Get(x, y);
				sFirst = pcFirst->Get(x, y);
				sSecond = pcSecond->Get(x, y);
				AssertTrue((sFirst == sOut) || (sSecond == sOut));
				aiLit[0] += (sFirst != sOut) ? 1 : 0;
				aiLit[1] += (sSecond != sOut) ? 1 : 0;
				iRed += ((sFirst != sOut) && (Get8BitRedColour(sFirst) > 80) && (Get8BitRedColour(sFirst) > 2 * Get8BitBlueColour(sFirst)) && (Get8BitRedColour(sFirst) > 2 * Get8BitGreenColour(sFirst))) ? 1 : 0;
			}
		}
		AssertTrue(aiLit[0] > TEST_LAMP_PIXELS);
		AssertTrue(aiLit[1] > TEST_LAMP_PIXELS);
		AssertInt(0, iRed);
	}
	cVehicles.Kill();
	cPictures.Kill();
	cProps.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A good deal of a bakkie is another colour in each of them, and never its glass or all of it.
//
//////////////////////////////////////////////////////////////////////////
static void TestBakkieColours(void)
{
	CPropTable			cProps;
	CPropPictures		cPictures;
	CVehiclePictures	cVehicles;
	CColourPicture*		pcPainted;
	CColourPicture*		pcOther;
	ARGB32				sGlass;
	int32				iChanged;
	int32				iGlass;
	int32				x;
	int32				y;
	uint8				uiColour;
	uint8				uiHeading;

	sGlass = Set32BitColour((uint32)20, (uint32)28, (uint32)36, (uint32)255);
	cProps.Init();
	cPictures.Init(&cProps, TEST_VEHICLE_PICTURES);
	cVehicles.Init(&cProps, &cPictures, TEST_VEHICLE_PICTURES);
	for (uiColour = 1; uiColour < VEHICLE_COLOURS; uiColour++)
	{
		for (uiHeading = 0; uiHeading < VEHICLE_HEADINGS; uiHeading++)
		{
			pcPainted = &cVehicles.Get(VK_Bakkie, 0, uiHeading)->cColours;
			pcOther = &cVehicles.Get(VK_Bakkie, uiColour, uiHeading)->cColours;
			iChanged = 0;
			iGlass = 0;
			for (y = 0; y < pcPainted->GetHeight(); y++)
			{
				for (x = 0; x < pcPainted->GetWidth(); x++)
				{
					iChanged += (pcPainted->Get(x, y) != pcOther->Get(x, y)) ? 1 : 0;
					iGlass += ((pcPainted->Get(x, y) == sGlass) && (pcOther->Get(x, y) != sGlass)) ? 1 : 0;
				}
			}
			AssertTrue(iChanged * 3 > (int32)pcPainted->NumDrawn());
			AssertTrue(iChanged * 5 < (int32)pcPainted->NumDrawn() * 4);
			AssertInt(0, iGlass);
		}
	}
	AssertInt(0, PickVehicleColour(VK_Bakkie, 0));
	AssertInt(VEHICLE_COLOURS - 1, PickVehicleColour(VK_Bakkie, 99));
	cVehicles.Kill();
	cPictures.Kill();
	cProps.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Only a police car's and an ambulance's lamps change, and never what isn't
// a lamp.
//
//////////////////////////////////////////////////////////////////////////
void TestVehicleBeacons(void)
{
	CColourPicture	cPicture;
	ARGB32			sRed;
	ARGB32			sBlue;
	ARGB32			sTail;
	int32			iKind;

	AssertInt(0, PickVehicleColour(VK_Police, 0));
	AssertInt(BEACON_OUT, PickVehicleColour(VK_Police, 99));
	AssertInt(BEACON_OUT, PickVehicleColour(VK_Ambulance, BEACON_CALLS));
	AssertInt(0, PickVehicleColour(VK_Bus, 99));
	AssertInt(0, PickVehicleColour(VK_RubbishTruck, 99));
	AssertInt(BEACON_OUT, GetBeaconColour(BEACON_OUT, 5));
	AssertInt(BEACON_RED, GetBeaconColour(0, 0));
	AssertInt(BEACON_RED, GetBeaconColour(0, BEACON_TICKS - 1));
	AssertInt(BEACON_BLUE, GetBeaconColour(0, BEACON_TICKS));
	AssertInt(BEACON_RED, GetBeaconColour(0, BEACON_TICKS * 2));

	sRed = Set32BitColour((uint32)224, (uint32)74, (uint32)60, (uint32)255);
	sBlue = Set32BitColour((uint32)90, (uint32)176, (uint32)232, (uint32)255);
	sTail = Set32BitColour((uint32)206, (uint32)74, (uint32)62, (uint32)255);
	for (iKind = VEHICLE_KINDS; iKind < VK_Max; iKind++)
	{
		cPicture.Init(3, 1);
		cPicture.Set(0, 0, sRed);
		cPicture.Set(1, 0, sBlue);
		cPicture.Set(2, 0, sTail);
		ColourVehicle(&cPicture, (uint8)iKind, 0);
		AssertIntHex(sRed, cPicture.Get(0, 0));
		ColourVehicle(&cPicture, (uint8)iKind, BEACON_RED);
		if (HasBeacons((uint8)iKind))
		{
			AssertTrue(Get8BitRedColour(cPicture.Get(0, 0)) == 255);
			AssertTrue(Get8BitBlueColour(cPicture.Get(1, 0)) < 100);
		}
		else
		{
			AssertIntHex(sRed, cPicture.Get(0, 0));
			AssertIntHex(sBlue, cPicture.Get(1, 0));
		}
		AssertIntHex(sTail, cPicture.Get(2, 0));
		cPicture.Kill();
	}
	TestTwoBlueBeacons(VK_ArmouredVan);
	TestTwoBlueBeacons(VK_Police);
	TestBakkieColours();
}


//////////////////////////////////////////////////////////////////////////
//
// All of it is over where it stands, and there's as much of it whichever
// way the car goes.
//
//////////////////////////////////////////////////////////////////////////
void TestVehicleColoursSign(void)
{
	CColourPicture	cAlongX;
	CColourPicture	cAlongY;
	SInt32Vec2		sFoot;
	size			uiWhole;

	sFoot.Init(20, 30);
	cAlongX.Init(41, 41);
	cAlongX.Fill(COLOUR_CLEAR);
	cAlongY.Init(41, 41);
	cAlongY.Fill(COLOUR_CLEAR);
	DrawTaxiSign(&cAlongX, sFoot, 1.0f, 0.0f);
	DrawTaxiSign(&cAlongY, sFoot, 0.0f, 1.0f);
	AssertTrue(cAlongX.NumDrawn() > 100);
	AssertTrue(Absolute((int32)cAlongX.NumDrawn() - (int32)cAlongY.NumDrawn()) < 12);
	AssertIntHex(COLOUR_CLEAR, cAlongX.Get(20, 38));
	AssertIntHex(COLOUR_CLEAR, cAlongX.Get(20, 18));

	//At a picture's edge there's only some of it.
	uiWhole = cAlongX.NumDrawn();
	cAlongX.Fill(COLOUR_CLEAR);
	sFoot.Init(0, 20);
	DrawTaxiSign(&cAlongX, sFoot, 1.0f, 0.0f);
	AssertTrue(cAlongX.NumDrawn() > 0);
	AssertTrue(cAlongX.NumDrawn() < uiWhole);
	cAlongY.Kill();
	cAlongX.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestVehicleColoursProps(void)
{
	CPropTable	cProps;
	uint16		uiNose;
	int32		iKind;
	int32		iColour;

	cProps.Init();
	for (iKind = 0; iKind < VEHICLE_KINDS; iKind++)
	{
		for (iColour = 0; iColour < VEHICLE_COLOURS; iColour++)
		{
			uiNose = GetVehicleProp((uint8)iKind, (uint8)iColour);
			AssertTrue(IsVehicle(uiNose));
			AssertInt(iKind, GetVehicleKind(uiNose));
			AssertInt(iColour, GetVehicleColour(uiNose));
			AssertFalse(IsTail(uiNose));
			AssertInt(uiNose + 1, GetOtherHalf(uiNose));
			AssertTrue(IsVehicle(GetOtherHalf(uiNose)));
			AssertTrue(IsTail(GetOtherHalf(uiNose)));
			AssertInt(uiNose, GetOtherHalf(GetOtherHalf(uiNose)));
			AssertInt(iColour, GetVehicleColour(GetOtherHalf(uiNose)));
			AssertInt(cProps.Get(GetVehicleProp((uint8)iKind, 0))->asSizes[1].x, cProps.Get(uiNose)->asSizes[1].x);
			AssertInt(cProps.Get(GetVehicleProp((uint8)iKind, 0))->iHeight, cProps.Get(uiNose)->iHeight);
		}
	}
	AssertInt(PR_CarNose, GetVehicleProp(VK_Car, 0));
	AssertInt(PR_TruckNose, GetVehicleProp(VK_Truck, 0));
	AssertFalse(IsVehicle(PR_Tank));
	AssertFalse(IsVehicle(PR_Sign));
	cProps.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestVehicleColours(void)
{
	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	TestVehicleColoursPicked();
	TestVehicleColoursBody();
	TestVehicleColoursSign();
	TestVehicleBeacons();
	TestVehicleColoursProps();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}
