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
#include "Models.h"


#define WALL_DOORS_ACROSS	7
#define WALL_DOORS_UP		9
#define WALL_DOORS			(WALL_DOORS_ACROSS * WALL_DOORS_UP)
#define WALL_DOORS_STEP		25		//It goes through all of them before it's back at the first.
#define WALL_DOOR_WIDE		1.05
#define WALL_DOOR_HIGH		1.2
#define WALL_LOWEST			1.6


const SPaint	gsWallSteel = {66, 78, 82, false};
const SPaint	gsWallDoor = {92, 98, 92, false};
const SPaint	gsWallDark = {40, 48, 52, false};


//////////////////////////////////////////////////////////////////////////
//
// Rows of small doors, each for somebody who's died, and lit when somebody's behind it.  Those that are lit in one are lit in the next.
// Its back's to a wall at the north.
//
//////////////////////////////////////////////////////////////////////////
static void MakeWallOfLights(CModels* pcModels, const char* szName, int32 iLit)
{
	static const SModelBox	asCells[] = {{0, 0, 0, 8, 2, 14, FK_Shelf}};
	CModel*					pcModel;
	SPaint					sLight;
	float64					x;
	float64					z;
	int32					i;
	bool					bLit;

	pcModel = pcModels->Add(szName);
	pcModel->Box(0, 0, 0, 8, 1.3, 13.4, gsWallSteel, FK_Shelf);
	pcModel->Box(0, 0, 0, 8, 1.9, 1.1, gsWallDark, FK_Shelf);
	pcModel->Box(0, 0, 13, 8, 1.7, 13.5, Times(gsWallSteel, 1.25), FK_Shelf);
	for (i = 0; i < WALL_DOORS; i++)
	{
		x = .32 + i % WALL_DOORS_ACROSS * WALL_DOOR_WIDE;
		z = WALL_LOWEST + i / WALL_DOORS_ACROSS * WALL_DOOR_HIGH;
		bLit = i * WALL_DOORS_STEP % WALL_DOORS < iLit;
		sLight = (i % 3 == 0) ? Rgb(255, 206, 122) : Rgb(244, 170, 84);
		pcModel->Box(x, 1.3, z, x + WALL_DOOR_WIDE - .18, 1.4, z + WALL_DOOR_HIGH - .2, gsWallDoor);
		pcModel->Box(x + .16, 1.4, z + .2, x + WALL_DOOR_WIDE - .34, 1.44, z + WALL_DOOR_HIGH - .4, bLit ? sLight : gsWallDark)->Keep(bLit);
	}
	pcModel->TakeCells(asCells, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Two bunches in paper, laid on the ground with their heads to the south.
//
//////////////////////////////////////////////////////////////////////////
static void MakeFlowers(CModels* pcModels)
{
	static const SModelBox	asCells[] = {{2, 2, 0, 7, 7, 1, FK_Moss}};
	const SPaint			asBlooms[] = {Rgb(214, 128, 164), Rgb(226, 220, 214), Rgb(150, 122, 200)};
	CModel*					pcModel;
	float64					x;
	int32					i;
	int32					j;

	pcModel = pcModels->Add("flowers");
	for (i = 0; i < 2; i++)
	{
		x = 3.5 + i * 1.7;
		pcModel->Cone(1, x, .5, .14, .5, 2.6 + i * .4, 4.6 + i * .4, (i == 0) ? Rgb(150, 158, 150) : Rgb(120, 134, 142));
		for (j = 0; j < 7; j++)
		{
			pcModel->Ball(SPoint(x - .6 + j % 4 * .4, 4.8 + i * .4 + j / 4 * .45, .35 + j % 2 * .3), .27, (j % 5 == 4) ? Rgb(62, 98, 74) : asBlooms[(i + j) % 3]);
		}
	}
	pcModel->TakeCells(asCells, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// In glasses, but for two that stand in their own wax.
//
//////////////////////////////////////////////////////////////////////////
static void MakeGroundCandles(CModels* pcModels)
{
	static const SModelBox	asCells[] = {{2, 2, 0, 6, 6, 2, FK_PilotLight}};
	static const SPoint		asCandles[] = {SPoint(2.8, 2.8, 1.1), SPoint(4.2, 2.6, 1.5), SPoint(5.3, 3.3, .8), SPoint(3.4, 4, .7), SPoint(4.7, 4.5, 1), SPoint(3, 5.2, .6)};
	CModel*					pcModel;
	int32					i;

	pcModel = pcModels->Add("ground candles");
	i = 0;
	for (const SPoint& s : asCandles)
	{
		pcModel->Cylinder(2, s.x, s.y, .34, 0, s.z, (i % 3 == 1) ? Rgb(206, 196, 164) : ((i % 2 == 0) ? Rgb(150, 74, 60) : Rgb(86, 112, 116)));
		if (i % 3 == 1)
		{
			pcModel->Cylinder(2, s.x, s.y, .55, 0, .14, Rgb(176, 166, 138));
		}
		pcModel->Ball(SPoint(s.x, s.y, s.z + .28), .2, Rgb(255, 214, 120))->Keep();
		i++;
	}
	pcModel->TakeCells(asCells, 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddFarewellModels(CModels* pcModels)
{
	MakeWallOfLights(pcModels, "wall of lights", 8);
	MakeWallOfLights(pcModels, "wall half lit", WALL_DOORS / 2);
	MakeWallOfLights(pcModels, "wall all lit", WALL_DOORS);
	MakeFlowers(pcModels);
	MakeGroundCandles(pcModels);
}
