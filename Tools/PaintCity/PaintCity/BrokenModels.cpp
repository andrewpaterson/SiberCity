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


//////////////////////////////////////////////////////////////////////////
//
// What a thing is once it breaks: it stands where the working one did, in
// its cells, and has nothing lit.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintCrackedScreen(float64 u, float64 v)		//Both from 0 to 1.
{
	const float64	afAngles[] = {.75, 2.3, 3.6, 5.2};
	float64			fAcross;
	float64			fUp;
	int32			i;

	fAcross = u - .58;
	fUp = v - .55;
	if (fAcross * fAcross + fUp * fUp < .02)
	{
		return Rgb(8, 12, 14);
	}
	for (i = 0; i < 4; i++)
	{
		if ((fAcross * cos(afAngles[i]) + fUp * sin(afAngles[i]) > 0) && (fabs(fAcross * sin(afAngles[i]) - fUp * cos(afAngles[i])) < .055))
		{
			return Rgb(158, 182, 186);
		}
	}
	return (u + v > 1.5) ? Rgb(40, 52, 56) : Rgb(24, 32, 36);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddBrokenTv(CModel* pcModel, float64 x0, float64 y0, float64 z, float64 w, float64 h, float64 d, const SPaint& sCase)
{
	float64	y;

	y = y0 + d + .17;
	AddTv(pcModel, x0, y0, z, w, h, d, sCase, Rgb(24, 32, 36));
	pcModel->Picture(SPoint(x0 + .35, y, z + .4), SPoint(x0 + w - 1.3, y, z + .4), SPoint(x0 + .35, y, z + h - .4), [=](float64 u, float64 v) { return PaintCrackedScreen(u / (w - 1.65), v / (h - .8)); });
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBrokenTelevisions(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("broken television");
	pcModel->TakeCellsOf(pcModels->Get("television"));
	pcModel->Box(0, .1, .8, 4.6, 2.3, 1.4, gsWalnut, FK_Shelf);
	AddLegs(pcModel, .1, .2, 4.5, 2.2, .8, gsDark, FK_Shelf);
	AddBrokenTv(pcModel, .2, 0, 1.4, 4.2, 3, 2, gsWalnut);

	pcModel = pcModels->Add("broken television 2");
	pcModel->TakeCellsOf(pcModels->Get("television"));
	pcModel->Box(0, .1, .8, 4.6, 2.3, 1.4, gsPale, FK_Shelf);
	AddLegs(pcModel, .1, .2, 4.5, 2.2, .8, gsPale, FK_Shelf);
	AddBrokenTv(pcModel, .2, 0, 1.4, 4.2, 3, 2, Rgb(170, 84, 56));

	pcModel = pcModels->Add("broken television 3");
	pcModel->TakeCellsOf(pcModels->Get("television"));
	pcModel->Box(0, .1, 0, 4.6, 2.3, 1.4, Rgb(72, 84, 88), FK_Shelf);
	AddBrokenTv(pcModel, .2, 0, 1.4, 4.2, 3, 2, Rgb(150, 150, 136));
	pcModel->Box(.4, .4, 4.4, 2, 1.4, 4.9, gsInk);

	pcModel = pcModels->Add("broken television crate");
	pcModel->TakeCellsOf(pcModels->Get("television crate"));
	AddHomesCrate(pcModel, 0, 0, 0, 3.4, 2.4, 2, Rgb(81, 92, 90));
	AddBrokenTv(pcModel, .2, .1, 2, 3, 2.3, 1.8, Rgb(112, 112, 98));

	pcModel = pcModels->Add("broken big television");
	pcModel->TakeCellsOf(pcModels->Get("big television"));
	pcModel->Box(0, 0, 0, 7, 2.6, 1, gsWalnut, FK_Shelf);
	AddBrokenTv(pcModel, .2, 0, 1, 6.6, 4.4, 2.3, Rgb(56, 70, 72));
}


//////////////////////////////////////////////////////////////////////////
//
// The hole behind a panel that's off, with what's inside it, and its wires
// hanging out of it.
//
//////////////////////////////////////////////////////////////////////////
static void AddOpenPanel(CModel* pcModel, float64 x0, float64 x1, float64 y, float64 z0, float64 z1)
{
	const CPaint	cInside([=](const SPoint& p, const SPoint& n)
	{
		if ((p.x - x0 < .25) || (x1 - p.x < .25) || (p.z - z0 < .25) || (z1 - p.z < .25))
		{
			return gsShopsChrome;
		}
		return ((PyMod(p.x - x0, 1) < .4) && (PyMod(p.z - z0, .8) < .4)) ? Rgb(86, 96, 78) : Rgb(14, 18, 20);
	});

	pcModel->Box(x0, y, z0, x1, y + .08, z1, cInside)->Keep();
	pcModel->ThinWire(SPoint(x0 + .6, y + .1, z0 + .6), SPoint(x0 + .3, y + .3, z0 - 1.3), gsRed);
	pcModel->ThinWire(SPoint(x0 + 1, y + .1, z0 + .5), SPoint(x0 + 1.3, y + .3, z0 - 1.7), gsAmber);
	pcModel->ThinWire(SPoint(x1 - .7, y + .1, z0 + .6), SPoint(x1 - .5, y + .3, z0 - 1), gsPale);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBrokenStampingPress(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("broken stamping press");
	pcModel->TakeCellsOf(pcModels->Get("stamping press"));
	pcModel->Box(0, 0, 0, 6, 5, 1.6, StripedPaint(), FK_WorksPanel);
	pcModel->Box(0, 0, 1.6, 1.4, 4.6, 9, gsRig, FK_WorksPanel);
	pcModel->Box(4.6, 0, 1.6, 6, 4.6, 9, gsRig, FK_WorksPanel);
	pcModel->Box(1.4, 0, 1.6, 4.6, .6, 9, gsShopsGun, FK_WorksPanel);
	pcModel->Box(0, 0, 9, 6, 4.8, 11.4, ShopsRibbedPaint(gsRig), FK_WorksPanel);
	pcModel->Box(1.4, .8, 1.6, 4.6, 4.2, 2.8, gsBrushed, FK_WorksPanel);
	pcModel->Box(1.5, .8, 3, 4.5, 4.2, 4.6, gsShopsChrome, FK_WorksPanel);		//The ram has come down and stays there.
	pcModel->Cylinder(2, 2.2, 2.5, .4, 4.6, 9, gsShopsChrome);
	pcModel->Cylinder(2, 3.8, 2.5, .4, 4.6, 9, gsShopsChrome);
	AddOpenPanel(pcModel, 1, 5, 4.8, 9.3, 11.1);
	pcModel->Box(4.7, 4.6, 1.7, 5.9, 4.8, 4.6, ShopsRibbedPaint(gsRig, .6));	//The panel, that leans on the leg.
	pcModel->Box(.3, 4.6, 5.6, 1.1, 4.68, 6.8, gsAmber)->Keep();				//A notice that says so.
	pcModel->Box(.5, 4.68, 5.9, .9, 4.72, 6.5, gsInk)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBrokenLathe(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("broken lathe");
	pcModel->TakeCellsOf(pcModels->Get("lathe"));
	pcModel->Box(0, .4, 0, 2, 3, 2.6, ShopsRibbedPaint(gsRig), FK_WorksPanel);
	pcModel->Box(5, .4, 0, 7, 3, 2.6, ShopsRibbedPaint(gsRig), FK_WorksPanel);
	pcModel->Box(0, .4, 2.6, 7, 3, 3.2, gsShopsChrome, FK_WorksPanel);
	pcModel->Box(0, .4, 3.2, 2.2, 2.8, 5.6, gsRig, FK_WorksPanel);
	pcModel->Cylinder(0, 1.7, 4.4, .8, 2.2, 2.8, gsShopsChrome, FK_WorksPanel);
	pcModel->Box(5.4, 1, 3.2, 6.6, 2.4, 4.9, gsShopsGun, FK_WorksPanel);
	pcModel->Box(3.4, 1.6, 3.2, 4.6, 3.3, 3.9, gsBrushed, FK_WorksPanel);
	pcModel->Cylinder(1, 4, 3, .4, 3.3, 3.6, gsShopsChrome);
	AddOpenPanel(pcModel, .1, 2.1, 2.8, 3.8, 5.5);
	pcModel->Box(2.2, 3, 0, 3.8, 3.3, 2.2, ShopsRibbedPaint(gsRig, .6));		//The panel, that leans on the bed.
	pcModel->Box(5.6, 3, .9, 6.4, 3.08, 2.1, gsAmber)->Keep();					//A notice that says so.
	pcModel->Box(5.8, 3.08, 1.2, 6.2, 3.12, 1.8, gsInk)->Keep();
	pcModel->Wire(SPoint(6.6, .8, 3.2), SPoint(6.6, .8, 7), gsShopsChrome, FK_Air, 2);
	pcModel->Wire(SPoint(6.6, .8, 7), SPoint(4.6, 1.4, 5.2), gsShopsChrome, FK_Air, 2);
	pcModel->Cylinder(2, 4.4, 1.5, .6, 4.6, 5.2, gsShopsGun);					//Its lamp hangs, and is out.
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddBrokenModels(CModels* pcModels)
{
	MakeBrokenTelevisions(pcModels);
	MakeBrokenStampingPress(pcModels);
	MakeBrokenLathe(pcModels);
}


//////////////////////////////////////////////////////////////////////////
//
// A shop's, that a gang has been at: caved in half way along, with what
// was on it thrown about.
//
//////////////////////////////////////////////////////////////////////////
void AddSmashedModels(CModels* pcModels)
{
	const CPaint	cBody = ShopsRibbedPaint(gsShopsGun);
	const CPaint	cTop([](const SPoint& p, const SPoint& n) { return (n.z > .5) ? gsShopsChrome : Times(gsShopsChrome, .7); });
	const SPaint	sInside = {12, 16, 20, false};
	const SPaint	sSplit = {150, 160, 152, false};
	CModel*			pcModel;

	pcModel = pcModels->Add("smashed till counter");
	pcModel->TakeCellsOf(pcModels->Get("till counter"));
	pcModel->Box(0, .8, 0, 2.3, 3.4, 3.4, cBody, FK_Counter);
	pcModel->Box(5, .8, 0, 7, 3.4, 3.4, cBody, FK_Counter);
	pcModel->Box(2.3, 1, 0, 5, 3.2, .3, sInside);
	pcModel->Box(2.3, .8, 0, 5, 1, 1.5, cBody);
	pcModel->Box(2.3, .8, 1.5, 3, 1, 2.4, cBody);
	pcModel->Box(2.3, 3.2, 0, 5, 3.4, .9, cBody);
	pcModel->Box(2.3, 3.2, .9, 2.9, 3.4, 2.2, cBody);
	pcModel->Box(4.3, 3.2, .9, 5, 3.4, 1.7, cBody);
	pcModel->Box(2.3, 1, .3, 2.34, 3.2, 3.4, sInside);
	pcModel->Box(4.96, 1, .3, 5, 3.2, 3.4, sInside);
	pcModel->Box(0, .6, 3.4, 2, 3.8, 3.8, cTop, FK_Counter);
	pcModel->Box(2, .6, 3.4, 2.7, 1.7, 3.8, cTop);
	pcModel->Box(2, 2.6, 3.4, 2.5, 3.8, 3.8, cTop);
	pcModel->Box(5.3, .6, 3.4, 7, 3.8, 3.8, cTop, FK_Counter);
	pcModel->Box(4.8, 1.5, 3.4, 5.3, 3, 3.8, cTop);
	pcModel->Picture(SPoint(2.5, 3.3, 3.5), SPoint(2.5, 1.7, 3.5), SPoint(3.9, 3, 1.1), [=](float64 u, float64 v) { return (PyMod(u * 1.7 + v, 1.1) < .18) ? sSplit : Times(gsShopsChrome, .85); });
	pcModel->Picture(SPoint(5, .9, 3.4), SPoint(5, 2.4, 3.2), SPoint(3.9, 1.1, 1.3), [=](float64 u, float64 v) { return (PyMod(u + v * 1.4, 1) < .2) ? sSplit : Times(gsShopsChrome, .7); });
	pcModel->Box(.2, 3.4, 2.8, 1.9, 3.6, 3.2, gsCyan)->Keep();
	pcModel->Box(5.5, 3.4, 2.8, 6.8, 3.6, 3.2, gsCyan)->Keep();
	pcModel->Box(5.2, 1.2, 3.8, 6.6, 2.7, 4.7, gsSlate);		//The till, on its back with its drawer out.
	pcModel->Box(5.4, 2.7, 3.8, 6.4, 3.3, 4.1, gsShopsGun);
	pcModel->Box(5.5, 2.8, 4.1, 6.3, 3.2, 4.12, Rgb(196, 176, 112));
	pcModel->Box(.3, 2.4, 3.8, 1, 3, 4.7, Rgb(176, 60, 56));
	pcModel->Box(1.1, 1.4, 3.8, 1.9, 2.2, 4.2, Rgb(74, 124, 132));
	pcModel->Box(.4, 1.1, 3.8, .8, 1.9, 4.1, Rgb(190, 152, 84));
}

