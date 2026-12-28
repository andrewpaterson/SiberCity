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
#include "SiberCityLib/CityLayout.h"
#include "PythonMath.h"
#include "ModelPaints.h"
#include "ModelParts.h"
#include "Models.h"


const SPaint	gsVaultSteel = {128, 142, 148, false};
const SPaint	gsPostChrome = {176, 194, 204, false};
const SPaint	gsVaultWall = {60, 80, 94, false};
const SPaint	gsVaultDark = {58, 72, 80, false};
const SPaint	gsBankPanel = {50, 74, 88, false};
const SPaint	gsMoneyBrass = {196, 156, 84, false};
const SPaint	gsNotes = {116, 156, 116, false};
const SPaint	gsMoneyBag = {150, 138, 104, false};
const SPaint	gsMoneyCord = {168, 58, 66, false};


//////////////////////////////////////////////////////////////////////////
//
// Metal: light from above, dark under it.
//
//////////////////////////////////////////////////////////////////////////
static CPaint PlatePaint(const SPaint& sColour)
{
	return CPaint([=](const SPoint& p, const SPoint& n) { return Times(sColour, (n.z > .55) ? 1.3 : ((n.z < -.2) ? .6 : 1 + .2 * n.y - .15 * n.x)); });
}


//////////////////////////////////////////////////////////////////////////
//
// Plates of armour, each lit along its top, with rivets at its corners. How far across it is comes from whichever way it faces.
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetArmour(const SPoint& p, const SPoint& n, float64 fWide, float64 fTall, const SPaint& sColour)
{
	float64	fAcross;
	float64	fUp;
	float64	fShade;

	if (n.z > .5)
	{
		return Times(sColour, 1.5);
	}
	fShade = (n.y > .5) ? 1 : ((n.x > .5) ? .85 : ((n.y < -.5) ? .9 : 1.05));
	fAcross = PyMod((fabs(n.x) > .5) ? p.y : p.x, fWide);
	fUp = PyMod(p.z, fTall);
	if ((fAcross < .2) || (fUp < .2))
	{
		return Times(sColour, .5 * fShade);
	}
	if ((fUp > fTall - .25) || (fAcross < .4))
	{
		return Times(sColour, 1.55 * fShade);
	}
	if (((fAcross < .8) || (fAcross > fWide - .4)) && ((PyMod(fUp, 1.9) > .5) && (PyMod(fUp, 1.9) < .75)))
	{
		return Times(sColour, 1.9 * fShade);
	}
	return Times(sColour, fShade * (.95 + .12 * fUp / fTall));
}


//////////////////////////////////////////////////////////////////////////
//
// Turned steel, that shines in two bands from its middle, with rings cut in it.
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetTurnedSteel(const SPoint& p, const SPoint& n)
{
	float64	fFar;
	float64	fShine;

	if (n.y < .5)
	{
		return Times(gsVaultSteel, (n.z > .2) ? 1.3 : .6);
	}
	fFar = sqrt((p.x - 4) * (p.x - 4) + (p.z - 6) * (p.z - 6));
	fShine = cos(2 * (atan2(p.z - 6, p.x - 4) - 2.2));
	if (((fFar > 2.1) && (fFar < 2.35)) || ((fFar > 1.2) && (fFar < 1.4)))
	{
		return Times(gsVaultSteel, .5);
	}
	return Times(gsVaultSteel, ((fFar > 2.95) ? 1.25 : 1) + .32 * fShine * fabs(fShine));
}


//////////////////////////////////////////////////////////////////////////
//
// A teller's, behind glass with room under it to pass things through, and what they're serving lit over it.
//
//////////////////////////////////////////////////////////////////////////
static void MakeBankCounter(CModels* pcModels)
{
	const float64	afX[] = {0, 6.7};
	CModel*			pcModel;
	int32			i;

	pcModel = pcModels->Add("bank counter");
	AddShopsCounter(pcModel, 7, .8, 3.8, 4, gsBankPanel, gsGlowcyan);
	pcModel->Box(.6, 1, 4, 2.6, 2.2, 5.6, gsVaultDark, FK_Keyboard);
	pcModel->Box(.8, .95, 4.4, 2.4, 1, 5.4, gsGreenglow)->Keep();
	pcModel->Box(3.4, 1, 4, 5.8, 2.4, 4.8, PlatePaint(gsMoneyBrass), FK_Counter);
	for (i = 0; i < 3; i++)
	{
		pcModel->Box(3.6 + i * .75, 1.3, 4.8, 4.1 + i * .75, 2.1, 5.1, Times(gsNotes, 1 + .1 * i));
	}
	pcModel->Box(0, 3, 4.8, 7, 3.2, 8.6, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x + p.z, 3) > .5) ? Rgb(96, 132, 142) : Rgb(158, 204, 210); }, FK_GlassPane);
	for (i = 0; i < 2; i++)
	{
		pcModel->Box(afX[i], 2.9, 4, afX[i] + .3, 3.4, 8.6, PlatePaint(gsVaultSteel), FK_Counter);
	}
	pcModel->Box(0, 2.8, 8.6, 7, 3.5, 10, PlatePaint(gsVaultDark), FK_Counter);
	pcModel->Box(2, 3.5, 8.8, 5, 3.6, 9.8, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, 1) > .35) ? gsGlowamber : Rgb(70, 48, 30); }, FK_SevenSegmentLEDDisplay)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
// A round one in a steel wall of its own, shut, with a wheel to open it and bolts about its edge.
//
//////////////////////////////////////////////////////////////////////////
static void MakeVaultDoor(CModels* pcModels)
{
	CModel*	pcModel;
	float64	fAngle;
	int32	i;

	pcModel = pcModels->Add("vault door");
	pcModel->Box(0, 0, 0, 8, 1.6, 12, [](const SPoint& p, const SPoint& n) { return GetArmour(p, n, (fabs(n.x) > .5) ? 1.6 : 4, 4, gsVaultWall); }, FK_FilingCabinet);
	pcModel->Cylinder(1, 4, 6, 3.7, 1.6, 2.1, Times(gsVaultSteel, .6), FK_FilingCabinet);
	pcModel->Cylinder(1, 4, 6, 3.2, 2.1, 2.6, [](const SPoint& p, const SPoint& n) { return GetTurnedSteel(p, n); }, FK_FilingCabinet);
	for (i = 0; i < 10; i++)
	{
		fAngle = i * 2 * PI_MODEL / 10;
		pcModel->Cylinder(1, 4 + 2.75 * cos(fAngle), 6 + 2.75 * sin(fAngle), .28, 2.6, 2.85, gsMoneyBrass);
	}
	for (i = 0; i < 3; i++)
	{
		fAngle = i * PI_MODEL / 3 + .4;
		pcModel->Wire(SPoint(4 - 1.5 * cos(fAngle), 3.1, 6 - 1.5 * sin(fAngle)), SPoint(4 + 1.5 * cos(fAngle), 3.1, 6 + 1.5 * sin(fAngle)), gsMoneyBrass, FK_Air, 2);
	}
	pcModel->Cylinder(1, 4, 6, .5, 2.6, 3.3, Times(gsMoneyBrass, 1.2));
	pcModel->Box(6.9, 1.6, 6.6, 7.6, 1.9, 8.4, gsSlate);
	pcModel->Box(7, 1.9, 7.6, 7.5, 1.95, 8.2, gsRed)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
// A wall of little numbered doors, each with its lock.
//
//////////////////////////////////////////////////////////////////////////
static void MakeDepositBoxes(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("deposit boxes");
	pcModel->Room(0, 0, 11, 8, 1, 12, FK_FilingCabinet);		//It has a front and a back.
	pcModel->Box(0, 0, 0, 8, 2.4, .5, gsDark, FK_FilingCabinet);
	pcModel->Box(0, 0, .5, 8, 2.4, 10.5, [](const SPoint& p, const SPoint& n)
	{
		float64	fAcross;
		float64	fUp;

		if (n.y < .5)
		{
			return GetArmour(p, n, (fabs(n.x) > .5) ? 2.4 : 4, 5.25, gsVaultWall);
		}
		fAcross = PyMod(p.x, 1.6);
		fUp = PyMod(p.z - .5, 1.25);
		if ((fAcross < .2) || (fUp < .2))
		{
			return Times(gsVaultDark, .6);
		}
		if ((fAcross > 1.05) && (fAcross < 1.3) && (fUp > .55) && (fUp < .8))
		{
			return gsMoneyBrass;
		}
		if (fUp > 1.03)
		{
			return Times(gsVaultSteel, 1.4);
		}
		return Times(gsVaultSteel, ((fUp < .42) ? .72 : .95) + .05 * PyMod(floor(p.x / 1.6) * 3 + floor((p.z - .5) / 1.25), 4));
	}, FK_FilingCabinet);
	pcModel->Box(0, 0, 10.5, 8, 2.6, 10.9, PlatePaint(gsVaultDark), FK_FilingCabinet);
}


//////////////////////////////////////////////////////////////////////////
//
// Bags and bundles of notes, on their way to the vault.
//
//////////////////////////////////////////////////////////////////////////
static void MakeCashTrolley(CModels* pcModels)
{
	const float64	afX[] = {.3, 5.1};
	const float64	afY[] = {.3, 3.1};
	CModel*			pcModel;
	int32			i;
	int32			j;

	pcModel = pcModels->Add("cash trolley");
	pcModel->Room(0, 0, 0, 6, 4, 5, FK_Shelf);		//Its wheels, and the bar it's pushed by.
	pcModel->Room(0, 0, 5, 1, 4, 7, FK_Shelf);
	for (i = 0; i < 2; i++)
	{
		for (j = 0; j < 2; j++)
		{
			pcModel->Ball(SPoint(afX[i] + .15, afY[j] + .15, .4), .4, gsRubber);
			pcModel->Box(afX[i], afY[j], .7, afX[i] + .3, afY[j] + .3, (i == 0) ? 6.4 : 4.2, PlatePaint(gsVaultSteel), FK_Shelf);
		}
	}
	pcModel->Box(.3, .3, .9, 5.4, 3.4, 1.3, PlatePaint(gsVaultSteel), FK_Shelf);
	pcModel->Box(.3, .3, 3.4, 5.4, 3.4, 3.8, PlatePaint(gsVaultSteel), FK_Shelf);
	pcModel->Wire(SPoint(.45, .45, 6.3), SPoint(.45, 3.25, 6.3), gsVaultSteel, FK_Air, 2);
	pcModel->Ball(SPoint(1.9, 1.8, 2.2), 1, gsMoneyBag);
	pcModel->Ball(SPoint(3.9, 1.8, 2.2), 1, Times(gsMoneyBag, .85));
	for (i = 0; i < 4; i++)
	{
		for (j = 0; j < 2; j++)
		{
			pcModel->Box(1 + i * 1.05, .8 + j * 1.2, 3.8, 1.85 + i * 1.05, 1.8 + j * 1.2, 4.5 + .35 * ((i + j) % 2), [=](const SPoint& p, const SPoint& n) { return (PyMod(p.y, 1.2) < .35) ? gsCream : Times(gsNotes, (n.z > .5) ? 1.15 : .8); });
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Two with a cord between them, that a queue's kept in line by.
//
//////////////////////////////////////////////////////////////////////////
static void MakeRopePosts(CModels* pcModels)
{
	const float64	afX[] = {.8, 7.2};
	CModel*			pcModel;
	int32			i;

	pcModel = pcModels->Add("rope posts", 1, 1, 2);
	pcModel->Room(0, 0, 0, 8, 2, 5, FK_Pole);		//Nobody steps over the cord.
	for (i = 0; i < 2; i++)
	{
		pcModel->Cylinder(2, afX[i], 1, .75, 0, .4, PlatePaint(gsVaultDark), FK_Pole);
		pcModel->Cylinder(2, afX[i], 1, .28, .4, 4.4, PlatePaint(gsPostChrome), FK_Pole);
		pcModel->Ball(SPoint(afX[i], 1, 4.7), .45, PlatePaint(Times(gsPostChrome, 1.15)));
	}
	pcModel->Wire(SPoint(.9, 1, 4.1), SPoint(2.6, 1, 3.2), gsMoneyCord, FK_Air, 2);
	pcModel->Wire(SPoint(2.6, 1, 3.2), SPoint(5.4, 1, 3.2), gsMoneyCord, FK_Air, 2);
	pcModel->Wire(SPoint(5.4, 1, 3.2), SPoint(7.1, 1, 4.1), gsMoneyCord, FK_Air, 2);
}


//////////////////////////////////////////////////////////////////////////
//
// Stood at to fill in a slip, with a lamp and pens on chains.
//
//////////////////////////////////////////////////////////////////////////
static void MakeSlipDesk(CModels* pcModels)
{
	CModel*	pcModel;
	int32	i;

	pcModel = pcModels->Add("slip desk");
	pcModel->Box(.4, .4, 0, 6.6, 2.2, .4, gsDark, FK_Desk);
	pcModel->Box(2.6, .8, .4, 4.4, 1.8, 4.4, PlatePaint(gsBankPanel), FK_Desk);
	pcModel->Box(0, 0, 4.4, 7, 2.8, 4.9, [](const SPoint& p, const SPoint& n) { return (n.z > .5) ? Times(gsVaultSteel, 1.05) : Times(gsVaultSteel, .7); }, FK_Desk);
	pcModel->Box(0, 0, 4.9, 7, .5, 6.4, PlatePaint(gsBankPanel), FK_Desk);
	for (i = 0; i < 4; i++)
	{
		pcModel->Box(.5 + i * 1.6, .5, 5.1, 1.6 + i * 1.6, .6, 6.1, (i == 1) ? Rgb(196, 150, 136) : ((i == 3) ? Rgb(136, 172, 180) : gsCream));
	}
	pcModel->Box(1, 1.2, 4.9, 2.2, 2.3, 5, gsCream);
	pcModel->Box(4.8, 1.4, 4.9, 6, 2.4, 5, gsCream);
	pcModel->Wire(SPoint(3.4, .6, 4.9), SPoint(3.4, 1.8, 5), gsMoneyBrass);
	pcModel->Box(.6, .1, 6.4, 6.4, .5, 6.9, gsVaultDark, FK_FluorescentTube);
	pcModel->Box(.8, .5, 6.45, 6.2, .55, 6.8, gsLamp)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
// In banks.
//
//////////////////////////////////////////////////////////////////////////
void AddMoneyModels(CModels* pcModels)
{
	MakeBankCounter(pcModels);
	MakeVaultDoor(pcModels);
	MakeDepositBoxes(pcModels);
	MakeCashTrolley(pcModels);
	MakeRopePosts(pcModels);
	MakeSlipDesk(pcModels);
}

