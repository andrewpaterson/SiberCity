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
#include <math.h>
#include "SiberCityLib/CityNumbers.h"
#include "PythonMath.h"
#include "ModelPaints.h"
#include "ModelParts.h"
#include "Models.h"


#define TROLLEY_LEFT	2.4		//A trolley that's pushed, in its game cell: its basket's sides,
#define TROLLEY_RIGHT	5.6
#define TROLLEY_FRONT	1.0		//its nose, and
#define TROLLEY_BACK	6.0		//its end that whoever pushes it is at.
#define TROLLEY_FLOOR	2.0
#define TROLLEY_RIM		4.4


const SPaint	gsFoodRed = {186, 70, 52, false};
const SPaint	gsFoodGreen = {96, 142, 70, false};
const SPaint	gsFoodYellow = {208, 172, 78, false};
const SPaint	gsFoodOrange = {206, 118, 52, false};
const SPaint	gsToyBlue = {70, 120, 168, false};
const SPaint	gsToyRed = {190, 66, 58, false};
const SPaint	gsToyYellow = {216, 178, 72, false};
const SPaint	gsToyGreen = {88, 150, 88, false};
const SPaint	gsTin = {156, 168, 172, false};
const SPaint	gsBaseTeal = {44, 92, 98, false};


//////////////////////////////////////////////////////////////////////////
//
// A basket's side of chromed wire, that's seen through.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintMesh(float64 u, float64 v) { return ((PyMod(u, .8) < .24) || (PyMod(v, .8) < .24)) ? gsShopsChrome : Open(); }


//////////////////////////////////////////////////////////////////////////
//
// A counter with a belt that brings what's bought to the till: keys, a drawer and a display of segments.
//
//////////////////////////////////////////////////////////////////////////
static void MakeBeltTill(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("belt till");
	AddShopsCounter(pcModel, 8, .8, 3.8, 3.6, gsBaseTeal, gsAmber);
	pcModel->Box(.2, 1.1, 3.6, 4.6, 3.5, 3.8, [](const SPoint& p, const SPoint& n) { return ((n.z > .5) && (PyMod(p.x, 1.1) < .16)) ? Rgb(58, 66, 70) : Rgb(34, 40, 44); }, FK_Counter);
	pcModel->Box(.6, 1.6, 3.8, 1.5, 2.4, 5, gsFoodRed);
	pcModel->Box(1.9, 1.4, 3.8, 2.5, 2, 5.3, gsFoodYellow);
	pcModel->Box(2.1, 2.4, 3.8, 3.3, 3.1, 4.5, gsFoodGreen);
	pcModel->Cylinder(2, 3.9, 1.8, .4, 3.8, 4.9, Rgb(150, 168, 112));
	AddTill(pcModel, 5.2, 1, 3.6, gsAmber);
	pcModel->Wire(SPoint(7.7, 1, 3.6), SPoint(7.7, 1, 9.4), gsShopsChrome, FK_Pole);
	pcModel->Box(7, .8, 8.2, 8, 1.2, 9.6, gsAmber, FK_FluorescentTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
// Trolleys pushed into each other, between two rails, with their bars to the front.
//
//////////////////////////////////////////////////////////////////////////
static void MakeTrolleyBay(CModels* pcModels)
{
	const float64	afX[] = {.5, 4.3};
	CModel*			pcModel;
	int32			i;
	int32			j;
	float64			x;
	float64			y;

	pcModel = pcModels->Add("trolley bay");
	pcModel->Box(0, 0, 0, 8, .3, 5.8, gsSlate, FK_BikeRack);
	pcModel->Box(.4, .3, 4.6, 7.6, .4, 5.6, gsAmber, FK_FluorescentTube)->Keep();
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		for (j = 0; j < 4; j++)
		{
			y = .6 + j * 1.1;
			pcModel->Picture(SPoint(x, y + 1.8, TROLLEY_FLOOR), SPoint(x + 3.1, y + 1.8, TROLLEY_FLOOR), SPoint(x, y + 2, TROLLEY_RIM), PaintMesh, FK_BikeRack);
			pcModel->Wire(SPoint(x, y + 2.3, TROLLEY_RIM + .3), SPoint(x + 3.1, y + 2.3, TROLLEY_RIM + .3), gsToyRed, FK_BikeRack, 2);
			pcModel->Wire(SPoint(x + .1, y + 1.8, .5), SPoint(x + .1, y + 2, TROLLEY_RIM), gsShopsChrome);
			pcModel->Wire(SPoint(x + 3, y + 1.8, .5), SPoint(x + 3, y + 2, TROLLEY_RIM), gsShopsChrome);
		}
		pcModel->Picture(SPoint(x + 3.1, 6, TROLLEY_FLOOR), SPoint(x + 3.1, .6, TROLLEY_FLOOR), SPoint(x + 3.1, 6, TROLLEY_RIM), PaintMesh, FK_BikeRack);
		pcModel->Box(x, .6, TROLLEY_FLOOR - .3, x + 3.1, 5.8, TROLLEY_FLOOR, gsShopsGun, FK_BikeRack);
		pcModel->Cylinder(0, 5.4, .4, .4, x + .1, x + .4, gsBlack, FK_BikeRack);
		pcModel->Cylinder(0, 5.4, .4, .4, x + 2.7, x + 3, gsBlack, FK_BikeRack);
	}
	pcModel->Wire(SPoint(.1, .3, 2.6), SPoint(.1, 6.6, 2.6), gsAmber, FK_Pole, 2);
	pcModel->Wire(SPoint(7.8, .3, 2.6), SPoint(7.8, 6.6, 2.6), gsAmber, FK_Pole, 2);
	pcModel->Wire(SPoint(7.8, 6.6, 0), SPoint(7.8, 6.6, 2.6), gsAmber, FK_Pole, 2);
	pcModel->Wire(SPoint(.1, 6.6, 0), SPoint(.1, 6.6, 2.6), gsAmber, FK_Pole, 2);
}


//////////////////////////////////////////////////////////////////////////
//
// Taller than a corner shop's, with tins, packets and sacks on both sides.
//
//////////////////////////////////////////////////////////////////////////
static void MakeFoodShelves(CModels* pcModels)
{
	const float64	afX[] = {0, 7.75};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("food shelves", 1, 1, 2);
	pcModel->Box(0, 1.8, 0, 8, 2.2, 8, gsSlate, FK_Shelf);
	for (i = 0; i < 4; i++)
	{
		pcModel->Box(0, 0, i * 1.9, 8, 4, i * 1.9 + .25, gsTin, FK_Shelf);
		AddPacks(pcModel, .3, .3, i * 1.9 + .25, 7.8, 1.7, i * 5 + 31, SNumbers(1, 1.55), (i == 0) ? 1.5 : .75);
		AddPacks(pcModel, .3, 2.3, i * 1.9 + .25, 7.8, 3.7, i * 9 + 32, SNumbers(1, 1.55), (i == 0) ? 1.5 : .75);
		pcModel->Box(.2, 3.95, i * 1.9, 7.8, 4.05, i * 1.9 + .3, gsToyYellow);		//What each costs.
	}
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 0, 0, x + .25, 4, 8, gsBaseTeal, FK_Shelf);
	}
	pcModel->Box(.2, 1.7, 8, 7.8, 2.3, 8.35, gsIce, FK_FluorescentTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
// Three steps of crates, each of something else.
//
//////////////////////////////////////////////////////////////////////////
static void MakeVegetableStand(CModels* pcModels)
{
	const SPaint	asFood[] = {gsFoodRed, gsFoodGreen, gsFoodYellow, gsFoodOrange, Rgb(132, 78, 112), Rgb(150, 168, 96)};
	CModel*			pcModel;
	SPaint			sFood;
	int32			i;
	int32			j;
	int32			k;
	float64			x;
	float64			y;
	float64			z;

	pcModel = pcModels->Add("vegetable stand");
	pcModel->Box(0, 0, 0, 8, .4, 6.6, gsSlate, FK_Shelf);
	for (i = 0; i < 3; i++)
	{
		y = .4 + (2 - i) * 1.5;
		z = 1.6 + i * 1.4;
		pcModel->Box(0, y, 0, 8, y + 1.5, z - .4, (i == 0) ? gsBaseTeal : gsShopsGun, FK_Shelf);
		for (j = 0; j < 2; j++)
		{
			x = .1 + j * 4;
			sFood = asFood[(i * 2 + j) % 6];
			pcModel->Box(x, y + .05, z - .4, x + 3.8, y + 1.45, z, gsHomesWood, FK_CardboardBox);
			for (k = 0; k < 8; k++)
			{
				pcModel->Ball(SPoint(x + .5 + (k % 4) * .93, y + .45 + (k / 4) * .6, z + .1), .46, Times(sFood, .86 + ((k * 5 + i) % 4) * .1));
			}
		}
	}
	pcModel->Box(.2, .4, 6.2, 7.8, .7, 6.6, gsLamp, FK_FluorescentTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
// Open at its top, with cold air in it that's lit.
//
//////////////////////////////////////////////////////////////////////////
static void MakeFreezerChest(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("freezer chest");
	pcModel->Box(0, 0, 0, 8, 4, .5, gsShopsGun, FK_Fridge);
	pcModel->Box(0, 0, .5, 8, .4, 3.8, gsTin, FK_Fridge);
	pcModel->Box(0, 3.6, .5, 8, 4, 3.4, [](const SPoint& p, const SPoint& n) { return ((p.z > 2.2) && (p.z < 2.6)) ? gsToyBlue : gsTin; }, FK_Fridge);
	pcModel->Box(0, .4, .5, .4, 3.6, 3.6, gsTin, FK_Fridge);
	pcModel->Box(7.6, .4, .5, 8, 3.6, 3.6, gsTin, FK_Fridge);
	pcModel->Box(.4, .4, .5, 7.6, 3.6, 2.3, Rgb(120, 176, 186), FK_Fridge)->Keep();
	AddPacks(pcModel, .5, .6, 2.3, 7.5, 1.9, 41, SNumbers(.4, .9), 1.1);
	AddPacks(pcModel, .5, 2.1, 2.3, 7.5, 3.5, 47, SNumbers(.4, .8), 1.1);
	pcModel->Box(.3, .1, 3.8, 7.7, .4, 4.2, gsIce, FK_FluorescentTube)->Keep();
	pcModel->Box(5.8, 4, .8, 7.4, 4.05, 1.6, [](const SPoint& p, const SPoint& n) { return (PyMod(p.z, .4) < .2) ? gsBlack : gsShopsGun; });
}


//////////////////////////////////////////////////////////////////////////
//
// Of tin, wound up by the key in its back.
//
//////////////////////////////////////////////////////////////////////////
static void AddTinRobot(CSolids* pcParts, float64 x, float64 y, float64 z, float64 fBig, const SPaint& sColour)
{
	pcParts->Box(x - .4 * fBig, y - .25 * fBig, z, x - .1 * fBig, y + .3 * fBig, z + .6 * fBig, gsTin);
	pcParts->Box(x + .1 * fBig, y - .25 * fBig, z, x + .4 * fBig, y + .3 * fBig, z + .6 * fBig, gsTin);
	pcParts->Box(x - .5 * fBig, y - .3 * fBig, z + .6 * fBig, x + .5 * fBig, y + .3 * fBig, z + 1.5 * fBig, sColour);
	pcParts->Box(x - .75 * fBig, y - .15 * fBig, z + .7 * fBig, x - .5 * fBig, y + .15 * fBig, z + 1.45 * fBig, gsTin);
	pcParts->Box(x + .5 * fBig, y - .15 * fBig, z + .7 * fBig, x + .75 * fBig, y + .15 * fBig, z + 1.45 * fBig, gsTin);
	pcParts->Box(x - .35 * fBig, y - .25 * fBig, z + 1.5 * fBig, x + .35 * fBig, y + .25 * fBig, z + 2.1 * fBig, gsTin);
	pcParts->Box(x - .25 * fBig, y + .25 * fBig, z + 1.75 * fBig, x + .25 * fBig, y + .3 * fBig, z + 1.95 * fBig, gsAmber)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddDoll(CSolids* pcParts, float64 x, float64 y, float64 z, const SPaint& sDress)
{
	pcParts->Cone(2, x, y, .5, .2, z, z + .9, sDress);
	pcParts->Ball(SPoint(x, y, z + 1.15), .3, Rgb(206, 152, 118));
	pcParts->Ball(SPoint(x, y - .1, z + 1.3), .28, Rgb(96, 60, 40));
}


//////////////////////////////////////////////////////////////////////////
//
// Robots, dolls, balls, cars and boxes, a shelf of each.
//
//////////////////////////////////////////////////////////////////////////
static void MakeToyShelves(CModels* pcModels)
{
	const float64	afX[] = {0, 7.7};
	const SPaint	asColours[] = {gsToyRed, gsToyBlue, gsToyYellow, gsToyGreen, gsPink};
	CModel*			pcModel;
	int32			i;
	float64			x;

	pcModel = pcModels->Add("toy shelves");
	pcModel->Box(0, 0, 0, 8, .3, 9, gsBaseTeal, FK_Shelf);
	for (i = 0; i < 2; i++)
	{
		x = afX[i];
		pcModel->Box(x, 0, 0, x + .3, 2.6, 9, gsToyRed, FK_Shelf);
	}
	for (i = 0; i < 4; i++)
	{
		pcModel->Box(.3, .3, i * 2.25, 7.7, 2.6, i * 2.25 + .25, gsHomesEnamel, FK_Shelf);
	}
	for (i = 0; i < 4; i++)
	{
		pcModel->Ball(SPoint(1.2 + i * 1.8, 1.5, 1.05), .8, asColours[(i + 1) % 5]);
	}
	for (i = 0; i < 5; i++)
	{
		x = 1.1 + i * 1.45;
		pcModel->Box(x - .55, .9, 2.75, x + .55, 2.1, 3.15, asColours[i]);				//A car,
		pcModel->Box(x - .3, 1, 3.15, x + .3, 2, 3.5, gsIce);
		pcModel->Box(x - .55, 2.1, 2.6, x + .55, 2.2, 2.85, gsBlack);
		AddDoll(pcModel, x, 1.5, 4.75, asColours[(i + 2) % 5]);
	}
	for (i = 0; i < 4; i++)
	{
		AddTinRobot(pcModel, 1.3 + i * 1.8, 1.5, 7, .85, asColours[i]);
	}
	pcModel->Box(.3, .4, 9, 7.7, .8, 9.35, gsPink, FK_NeonTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
// Low, for children to play at: a train on its ring of rails, a tower of blocks and a big robot.
//
//////////////////////////////////////////////////////////////////////////
static void MakeToyTable(CModels* pcModels)
{
	const SPaint	asColours[] = {gsToyRed, gsToyYellow, gsToyBlue, gsToyGreen};
	CModel*			pcModel;
	int32			i;

	pcModel = pcModels->Add("toy table");
	AddLegs(pcModel, .6, .6, 7.4, 7.4, 1.9, gsToyRed, FK_Desk, .9);
	pcModel->Box(.4, .4, 1.9, 7.6, 7.6, 2.3, [](const SPoint& p, const SPoint& n) { return (n.z > .5) ? Rgb(76, 116, 84) : gsToyRed; }, FK_Desk);
	pcModel->Ring(SPoint(4, 4, 2.4), 2.9, gsTin, FK_Air, 24, false, 1);
	pcModel->Ring(SPoint(4, 4, 2.4), 2.4, gsTin, FK_Air, 24, false, 1);
	for (i = 0; i < 3; i++)
	{
		pcModel->Box(2.2 + i * 1.3, 6.2, 2.45, 3.3 + i * 1.3, 7, (i == 2) ? 3.5 : 3.15, (i == 2) ? gsBlack : asColours[i]);
	}
	pcModel->Cylinder(2, 5.6, 6.6, .2, 3.5, 4, gsToyYellow);
	for (i = 0; i < 4; i++)
	{
		pcModel->Box(2.6 + (i % 2) * .2, 3, 2.3 + i * .8, 3.4 + (i % 2) * .2, 3.8, 3.1 + i * .8, asColours[i]);
	}
	AddTinRobot(pcModel, 5, 3.8, 2.3, 1.2, gsToyBlue);
}


//////////////////////////////////////////////////////////////////////////
//
// As it's pushed: its bar's at the south, as a stretcher's is, and iFull of 2 is how much is in it.
//
//////////////////////////////////////////////////////////////////////////
static void MakePushedTrolley(CModels* pcModels, const char* szName, int32 iFull)
{
	const float64	afX[] = {TROLLEY_LEFT + .2, TROLLEY_RIGHT - .2};
	const float64	afY[] = {TROLLEY_FRONT + .6, TROLLEY_BACK - .4};
	CModel*			pcModel;
	int32			i;
	int32			j;

	pcModel = pcModels->Add(szName);
	for (i = 0; i < 2; i++)
	{
		for (j = 0; j < 2; j++)
		{
			pcModel->Cylinder(0, afY[j], .4, .4, afX[i] - .15, afX[i] + .15, gsBlack, FK_BikeRack);
			pcModel->Wire(SPoint(afX[i], afY[j], .6), SPoint(afX[i], TROLLEY_BACK - 1, TROLLEY_FLOOR), gsShopsChrome);
		}
		pcModel->Wire(SPoint(afX[i], TROLLEY_BACK, TROLLEY_RIM), SPoint(afX[i], TROLLEY_BACK + 1.2, TROLLEY_RIM + .9), gsShopsChrome);
	}
	pcModel->Box(TROLLEY_LEFT, TROLLEY_FRONT + .3, .9, TROLLEY_RIGHT, TROLLEY_BACK - .2, 1.1, gsShopsGun, FK_BikeRack);
	pcModel->Box(TROLLEY_LEFT, TROLLEY_FRONT, TROLLEY_FLOOR - .2, TROLLEY_RIGHT, TROLLEY_BACK, TROLLEY_FLOOR, gsShopsGun, FK_BikeRack);
	if (iFull >= 1)
	{
		pcModel->Box(TROLLEY_LEFT + .2, 1.4, TROLLEY_FLOOR, 4, 3, 3.3, gsFoodYellow);
		pcModel->Box(4.1, 1.6, TROLLEY_FLOOR, 5.4, 2.8, 3.6, gsFoodRed);
		pcModel->Box(TROLLEY_LEFT + .3, 3.2, TROLLEY_FLOOR, 3.6, 5.6, 3.1, Rgb(84, 146, 156));
		pcModel->Ball(SPoint(4.7, 4.2, 2.7), .7, gsFoodGreen);
	}
	if (iFull >= 2)
	{
		pcModel->Box(TROLLEY_LEFT + .3, 1.5, 3.3, 3.9, 2.8, 4.9, Rgb(188, 180, 156));
		pcModel->Box(TROLLEY_LEFT + .3, 3.4, 3.1, 4.3, 5.5, 4.7, gsFoodOrange);
		pcModel->Cylinder(2, 4.9, 3.4, .5, 3.3, 5.2, gsFoodGreen);
		pcModel->Ball(SPoint(4.9, 4.8, 4.2), .75, gsFoodRed);
	}
	pcModel->Picture(SPoint(TROLLEY_LEFT, TROLLEY_FRONT, TROLLEY_FLOOR), SPoint(TROLLEY_RIGHT, TROLLEY_FRONT, TROLLEY_FLOOR), SPoint(TROLLEY_LEFT, TROLLEY_FRONT - .2, TROLLEY_RIM), PaintMesh, FK_BikeRack);
	pcModel->Picture(SPoint(TROLLEY_LEFT, TROLLEY_BACK, TROLLEY_FLOOR), SPoint(TROLLEY_RIGHT, TROLLEY_BACK, TROLLEY_FLOOR), SPoint(TROLLEY_LEFT, TROLLEY_BACK, TROLLEY_RIM), PaintMesh, FK_BikeRack);
	pcModel->Picture(SPoint(TROLLEY_LEFT, TROLLEY_FRONT, TROLLEY_FLOOR), SPoint(TROLLEY_LEFT, TROLLEY_BACK, TROLLEY_FLOOR), SPoint(TROLLEY_LEFT, TROLLEY_FRONT, TROLLEY_RIM), PaintMesh, FK_BikeRack);
	pcModel->Picture(SPoint(TROLLEY_RIGHT, TROLLEY_FRONT, TROLLEY_FLOOR), SPoint(TROLLEY_RIGHT, TROLLEY_BACK, TROLLEY_FLOOR), SPoint(TROLLEY_RIGHT, TROLLEY_FRONT, TROLLEY_RIM), PaintMesh, FK_BikeRack);
	pcModel->Wire(SPoint(TROLLEY_LEFT, TROLLEY_BACK + 1.2, TROLLEY_RIM + .9), SPoint(TROLLEY_RIGHT, TROLLEY_BACK + 1.2, TROLLEY_RIM + .9), gsToyRed, FK_BikeRack, 2);
}


//////////////////////////////////////////////////////////////////////////
//
// A supermarket's and a toy shop's, and the trolley as it's pushed.
//
//////////////////////////////////////////////////////////////////////////
void AddStoreModels(CModels* pcModels)
{
	MakeBeltTill(pcModels);
	MakeTrolleyBay(pcModels);
	MakeFoodShelves(pcModels);
	MakeVegetableStand(pcModels);
	MakeFreezerChest(pcModels);
	MakeToyShelves(pcModels);
	MakeToyTable(pcModels);
	MakePushedTrolley(pcModels, "pushed trolley", 0);
	MakePushedTrolley(pcModels, "pushed trolley part full", 1);
	MakePushedTrolley(pcModels, "pushed trolley full", 2);
}

