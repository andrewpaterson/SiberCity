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


#define TURNING_DEGREES		30		//Between two of the twelve ways round of what turns.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddLegs(CModel* pcModel, float64 a, float64 b, float64 z, float64 fRadius)
{
	AddPole(pcModel, a, a, 0, z, fRadius, gsMid, FK_SteelGirder);
	AddPole(pcModel, a, b, 0, z, fRadius, gsMid, FK_SteelGirder);
	AddPole(pcModel, b, a, 0, z, fRadius, gsMid, FK_SteelGirder);
	AddPole(pcModel, b, b, 0, z, fRadius, gsMid, FK_SteelGirder);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddTanksAndCoolers(CModels* pcModels)
{
	CModel*	pcModel;
	CPaint	cBody;
	int32	i;

	pcModel = pcModels->Add("water tank", 2, 2, 1);
	AddLegs(pcModel, 3.5, 12.5, 8.4, .56);
	pcModel->Wire(SPoint(4, 12, 1), SPoint(12, 12, 7), Rgb(84, 100, 98));
	pcModel->Wire(SPoint(12, 12, 1), SPoint(4, 12, 7), Rgb(84, 100, 98));
	pcModel->Wire(SPoint(12, 12, 1), SPoint(12, 4, 7), gsMid);
	pcModel->Wire(SPoint(12, 4, 1), SPoint(12, 12, 7), gsMid);
	pcModel->Box(3, 3, 7.4, 13, 13, 8.2, gsDark, FK_SteelGirder);
	pcModel->Cylinder(2, 8, 8, 5.4, 8.2, 16.6, [](const SPoint& p, const SPoint& n)
	{
		if (fabs(n.z) > .5)
		{
			return Rgb(74, 88, 84);
		}
		if (PyLesser(PyLesser(fabs(p.z - 9.6), fabs(p.z - 12.4)), fabs(p.z - 15.2)) < .2)
		{
			return Rgb(40, 52, 54);
		}
		return ((int32)(atan2(p.y - 8, p.x - 8) * 6 + 40) % 2) ? Rgb(112, 116, 100) : Rgb(100, 106, 92);
	}, FK_CorrugatedSteel);
	pcModel->Cone(2, 8, 8, 5.8, .4, 16.6, 19.4, Rgb(70, 88, 90), FK_CorrugatedSteel);
	AddPole(pcModel, 13, 8.6, 0, 9, .3, gsCopper, FK_CoolingPipe);

	cBody = GrillePaint(gsSteel, .9, 2.2, 6.4, .8, 2, 14);
	pcModel = pcModels->Add("big cooler", 2, 2, 1);
	pcModel->Box(1.6, 2.6, 0, 14.4, 13.4, 1, gsDark, FK_SteelGirder);
	pcModel->Box(2, 3, 1, 14, 13, 7.6, cBody, FK_MachineRoomAirConditioner);
	pcModel->Cylinder(2, 5, 8, 2.7, 7.6, 8.5, FanPaint(5, 8, 2.7, gsMid), FK_VentGrille);
	pcModel->Cylinder(2, 11, 8, 2.7, 7.6, 8.5, FanPaint(11, 8, 2.7, gsMid), FK_VentGrille);
	pcModel->Cylinder(1, 4, 1.4, .6, 13, 15.6, gsCopper, FK_CoolingPipe);
	pcModel->Cylinder(1, 6, 1.4, .6, 13, 15.6, gsCopper, FK_CoolingPipe);

	const SPaint	asLamps[6] = {gsAmber, gsGreen, gsAmber, gsCyan, gsAmber, gsRed};
	CPaint			cBack = GrillePaint(Rgb(84, 92, 86), .8, 1, 3);

	pcModel = pcModels->Add("computer cabinet");
	pcModel->Box(1, 1.6, 0, 7, 6.5, 9.2, [cBack](const SPoint& p, const SPoint& n)
	{
		const float64	afReels[2] = {2.6, 5.4};
		float64			d;
		int32			i;

		if (n.y < .5)
		{
			return (fabs(n.z) > .5) ? Rgb(96, 104, 96) : cBack.Get(p, n);
		}
		for (i = 0; i < 2; i++)
		{
			d = PyHypot(p.x - afReels[i], p.z - 7.2);
			if (d < 1.1)
			{
				return (((.35 < d) && (d < .55)) || (d < .18)) ? Rgb(24, 30, 34) : Rgb(150, 150, 134);
			}
		}
		if ((4 < p.z) && (p.z < 5.4) && (1.4 < p.x) && (p.x < 6.6))
		{
			return Rgb(24, 30, 34);
		}
		if ((.8 < p.z) && (p.z < 3.4) && (1.4 < p.x) && (p.x < 6.6))
		{
			return (PyMod(p.z, .7) < .3) ? Rgb(62, 72, 70) : Rgb(92, 100, 92);
		}
		return Rgb(112, 116, 102);
	}, FK_MainframeCabinet);
	pcModel->Box(.8, 1.4, 9.2, 7.2, 6.7, 9.7, gsDark, FK_MainframeCabinet);
	for (i = 0; i < 6; i++)
	{
		pcModel->Box(1.7 + i * .8, 6.4, 4.4 + (i % 2) * .5, 2.0 + i * .8, 6.62, 4.75 + (i % 2) * .5, asLamps[i])->Keep();
	}
	pcModel->Wire(SPoint(7, 5.4, .3), SPoint(8, 6.4, .2), gsBlack, FK_Air, 2);
	pcModel->Wire(SPoint(7, 5, .3), SPoint(8, 4.6, .2), Rgb(70, 60, 48), FK_Air, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddNeon(CModels* pcModels, const char* szName, const char* szText, const SPaint& sColour)
{
	const float64	afPosts[3] = {1.4, 8, 14.6};
	CModel*			pcModel;
	int32			i;

	pcModel = pcModels->Add(szName, 2, 1, 4);
	for (i = 0; i < 3; i++)
	{
		AddPole(pcModel, afPosts[i], 5, 0, 4, .35, gsMid, FK_SteelGirder);
	}
	for (i = 0; i < 3; i++)
	{
		pcModel->Wire(SPoint(afPosts[i], 5, 3.6), SPoint(afPosts[i], 1.4, .2), gsDark, FK_SteelGirder);
	}
	pcModel->Picture(SPoint(.5, 5.2, 4), SPoint(15.5, 5.2, 4), SPoint(.5, 5.2, 13), [](float64 u, float64 v)
	{
		return ((PyMod(u + v, 1.6) < .22) || (PyMod(u - v, 1.6) < .22) || (v < .25) || (v > 8.7) || (u < .25) || (u > 14.7)) ? Rgb(30, 40, 46) : Open();
	}, FK_NeonSign);
	pcModel->Picture(SPoint(1.5, 5.6, 4.8), SPoint(14.5, 5.6, 4.8), SPoint(1.5, 5.6, 12.2), [=](float64 u, float64 v)
	{
		return GetLetters(szText, sColour, 13, 7.4, u, v);
	})->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddSkylightAndSigns(CModels* pcModels)
{
	const SPoint	aasSlopes[2][3] = {{SPoint(.6, 7, 1.4), SPoint(7.4, 7, 1.4), SPoint(.6, 4, 3.6)}, {SPoint(7.4, 1, 1.4), SPoint(.6, 1, 1.4), SPoint(7.4, 4, 3.6)}};
	const float64	afPosts[3] = {2, 8, 14};
	const float64	afTubes[3] = {3, 7.5, 12};
	CModel*			pcModel;
	int32			i;

	pcModel = pcModels->Add("skylight", 1, 1, 2);
	pcModel->Box(.4, .8, 0, 7.6, 7.2, 1.4, Rgb(78, 94, 92), FK_SteelGirder);
	for (i = 0; i < 2; i++)
	{
		pcModel->Picture(aasSlopes[i][0], aasSlopes[i][1], aasSlopes[i][2], [](float64 u, float64 v)
		{
			return ((PyMod(u, 2.33) < .28) || (PyMod(v, 1.9) < .22)) ? Open() : gsWarm;
		}, FK_LitGlassPane)->Keep();
		pcModel->Picture(aasSlopes[i][0], aasSlopes[i][1], aasSlopes[i][2], [](float64 u, float64 v)
		{
			return ((PyMod(u, 2.33) < .28) || (PyMod(v, 1.9) < .22)) ? Rgb(54, 68, 70) : Open();
		}, FK_LitGlassPane);
	}
	pcModel->Box(7.2, 1, 1.4, 7.4, 7, 1.5, gsMid);
	pcModel->Wire(SPoint(.6, 4, 3.6), SPoint(7.4, 4, 3.6), Rgb(112, 126, 118));
	pcModel->Wire(SPoint(7.4, 7, 1.4), SPoint(7.4, 4, 3.6), Rgb(112, 126, 118));
	pcModel->Wire(SPoint(7.4, 1, 1.4), SPoint(7.4, 4, 3.6), gsMid);

	AddNeon(pcModels, "roof neon", "ab", gsPink);
	AddNeon(pcModels, "roof neon cyan", "cde", gsCyan);

	pcModel = pcModels->Add("big billboard", 2, 1, 4);
	for (i = 0; i < 3; i++)
	{
		AddPole(pcModel, afPosts[i], 4.4, 0, 4, .4, gsMid, FK_SteelGirder);
	}
	for (i = 0; i < 3; i++)
	{
		pcModel->Wire(SPoint(afPosts[i], 4.4, 3.8), SPoint(afPosts[i], 1.2, .2), gsDark, FK_SteelGirder);
	}
	pcModel->Box(.2, 4.2, 4, 15.8, 5.2, 13, [](const SPoint& p, const SPoint& n)
	{
		if (n.y < .5)
		{
			return Rgb(34, 44, 50);
		}
		if ((.6 < p.x) && (p.x < 15.4) && (4.6 < p.z) && (p.z < 12.4))
		{
			return (p.x < 9) ? Rgb(26, 36, 44) : Rgb(120, 84, 60);
		}
		return Rgb(88, 104, 100);
	}, FK_RooftopBillboard);
	pcModel->Box(0, 5.2, 3.2, 16, 6.8, 3.5, Rgb(60, 76, 78), FK_CatwalkGrating);
	for (i = 0; i < 3; i++)
	{
		pcModel->Box(afTubes[i], 6.2, 3.5, afTubes[i] + 1, 6.9, 4.1, Rgb(250, 226, 160), FK_FluorescentTube)->Keep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those that turn, one way round, or all twelve and named after which.
//
//////////////////////////////////////////////////////////////////////////
void AddTurningModels(CModels* pcModels, int32 iTurns)
{
	CModel*	pcModel;
	CChars	szName;
	float64	fDegrees;
	int32	i;

	for (i = 0; i < Greater(iTurns, 1); i++)
	{
		fDegrees = TURNING_DEGREES * i;
		szName.Init("mesh dish");
		if (iTurns > 0)
		{
			szName.Append(" ")->Append(i);
		}
		pcModel = pcModels->Add(szName.Text());
		szName.Kill();
		pcModel->Cylinder(2, 4, 4, 1.9, 0, 1.6, gsDark, FK_SteelGirder);
		AddPole(pcModel, 4, 4, 1.6, 6, .6, gsSteel);
		pcModel->Box(3, 3, 4.4, 5, 5, 6, Rgb(78, 94, 92), FK_MicrowaveDish)->Turn(fDegrees, 4, 4);
		pcModel->Dish(SPoint(4, 7.6, 7), 5.0, SPoint(0, -1, -.06), 52, MeshPaint(Rgb(146, 160, 148), Rgb(58, 74, 76)), FK_MicrowaveDish)->Turn(fDegrees, 4, 4);
		pcModel->Wire(SPoint(4, 4, 5.6), SPoint(4, 7.4, 7), Rgb(120, 134, 126))->Turn(fDegrees, 4, 4);
		pcModel->Box(3.6, 6.9, 6.7, 4.4, 7.7, 7.4, Rgb(190, 160, 100), FK_MicrowaveDish)->Turn(fDegrees, 4, 4);

		szName.Init("bar scanner");
		if (iTurns > 0)
		{
			szName.Append(" ")->Append(i);
		}
		pcModel = pcModels->Add(szName.Text());
		szName.Kill();
		pcModel->Box(1.6, 1.6, 0, 6.4, 6.4, 1.6, GrillePaint(gsMid, .5, .4, 1.3), FK_SteelGirder);
		pcModel->Cone(2, 4, 4, 1.4, .8, 1.6, 4, gsSteel, FK_Pole);
		pcModel->Box(.1, 3.3, 4, 7.9, 4.7, 5.5, [](const SPoint& p, const SPoint& n)
		{
			if (fabs(p.x - 4) > 3.5)
			{
				return Rgb(180, 128, 72);
			}
			return ((p.y > 4.5) && (4.3 < p.z) && (p.z < 5.2) && (PyMod(p.x, .8) > .2)) ? Rgb(40, 52, 56) : Rgb(142, 154, 142);
		}, FK_MicrowaveDish)->Turn(fDegrees, 4, 4);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddBigDishes(CModels* pcModels)
{
	const float64	aafStays[4][3] = {{3, 12, 5}, {3, 4, 5}, {13, 12, 11}, {13, 4, 11}};
	const SPoint	asFeeds[3] = {SPoint(3.4, 8.4, 10), SPoint(13, 6.6, 10), SPoint(9, 11.6, 4.8)};
	CModel*			pcModel;
	int32			i;

	pcModel = pcModels->Add("cradle dish", 2, 2, 1);
	pcModel->Box(2.4, 3, 0, 13.6, 13, .8, gsDark, FK_Concrete);
	for (i = 0; i < 4; i++)
	{
		pcModel->Wire(SPoint(aafStays[i][0], aafStays[i][1], .8), SPoint(aafStays[i][2], 7, 7), Rgb(96, 114, 108), FK_SteelGirder, 2);
	}
	pcModel->Wire(SPoint(3, 12, .8), SPoint(13, 12, .8), gsSteel, FK_SteelGirder, 2);
	pcModel->Box(6, 5.2, .8, 10, 8, 5.4, PanelPaint(Rgb(74, 90, 88)), FK_SteelGirder);
	pcModel->Dish(SPoint(8 + 9 * .21, 6.8 + 9 * .64, 8 + 9 * .74), 9.2, SPoint(-.25, -.75, -.85), 44, [](const SPoint& p, const SPoint& n)
	{
		return (PyLesser(fabs(PyMod(atan2(p.y - 8, p.x - 8) * 8 / PI_MODEL, 1)), 1.0) < .08) ? Rgb(86, 100, 98) : Rgb(138, 150, 138);
	}, FK_MicrowaveDish);
	for (i = 0; i < 3; i++)
	{
		pcModel->Wire(asFeeds[i], SPoint(8 + 1.4, 6.8 + 4.2, 8 + 4.9), Rgb(112, 128, 120));
	}
	pcModel->Ball(SPoint(9.4, 11, 12.9), .8, Rgb(190, 160, 100), FK_MicrowaveDish);

	pcModel = pcModels->Add("radar dome", 2, 2, 1);
	pcModel->Cylinder(2, 8, 8, 4.8, 0, 3, PanelPaint(gsMid, 3), FK_Concrete);
	pcModel->Cylinder(2, 8, 8, 5.3, 3, 3.6, gsDark, FK_SteelGirder);
	pcModel->Dish(SPoint(8, 8, 8), 5.6, SPoint(0, 0, 1), 142, [](const SPoint& p, const SPoint& n)
	{
		return ((PyMod(atan2(p.y - 8, p.x - 8) * 10 / (2 * PI_MODEL) + ((int32)(p.z / 2.2) % 2) * .5, 1) < .07) || (PyMod(p.z / 2.2, 1) < .1)) ? Rgb(108, 122, 116) : Rgb(152, 162, 150);
	}, FK_MicrowaveDish);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddAerialsAndMasts(CModels* pcModels)
{
	const float64	aafWhips[5][3] = {{2, 2, 15}, {6, 2, 11}, {2, 6, 13}, {6, 6, 18}, {4, 4, 20}};
	const SPaint	asWhips[5] = {Rgb(120, 136, 128), Rgb(120, 136, 128), Rgb(150, 162, 150), Rgb(150, 162, 150), Rgb(134, 148, 138)};
	const float64	aafStays[4][2] = {{.4, .4}, {7.6, .4}, {.4, 7.6}, {7.6, 7.6}};
	CModel*			pcModel;
	CPaint			cDrum;
	float64			x;
	float64			y;
	int32			i;

	pcModel = pcModels->Add("whip aerials", 1, 1, 1);
	pcModel->Box(1.4, 1.4, 0, 6.6, 6.6, 1, gsDark, FK_Concrete);
	pcModel->Box(2.4, 2.4, 1, 5.6, 5.6, 3, PanelPaint(gsSteel, 3), FK_JunctionBox);
	for (i = 0; i < 5; i++)
	{
		pcModel->Wire(SPoint(aafWhips[i][0], aafWhips[i][1], 1), SPoint(aafWhips[i][0], aafWhips[i][1], aafWhips[i][2]), asWhips[i], FK_Aerial);
	}
	for (i = 0; i < 4; i++)
	{
		x = aafWhips[i][0];
		y = aafWhips[i][1];
		pcModel->Box(x - .4, y - .4, 1, x + .4, y + .4, 2.4, Rgb(180, 132, 76), FK_Insulator);
	}

	pcModel = pcModels->Add("comb aerial", 1, 1, 2);
	pcModel->Box(2.4, 2.4, 0, 5.6, 5.6, .8, gsDark, FK_Concrete);
	AddPole(pcModel, 4, 4, .8, 15, .3, gsSteel);
	AddYagi(pcModel, 4, 4, 14, 7.4, 8, 2.6);
	AddYagi(pcModel, 4, 4, 10, 6, 6, 1.8, Rgb(128, 142, 134), 90);
	for (i = 0; i < 4; i++)
	{
		pcModel->ThinWire(SPoint(4, 4, 9), SPoint(aafStays[i][0], aafStays[i][1], 0), Rgb(58, 74, 76));
	}
	pcModel->Box(3.4, 4, 3, 4.6, 5, 5, Rgb(112, 126, 118), FK_JunctionBox);

	pcModel = pcModels->Add("lattice mast", 1, 1, 1);
	AddLattice(pcModel, 4, 4, 1.9, 1.9, 0, 21, 3);

	pcModel = pcModels->Add("mast top");
	AddLattice(pcModel, 4, 4, 1.9, 1.0, 0, 12, 3);
	AddPole(pcModel, 4, 4, 12, 17, .25, gsSteel);
	AddLamp(pcModel, 4, 4, 17.4, .75);
	pcModel->Box(2.6, 2.6, 5.6, 5.4, 5.4, 6, gsDark, FK_CatwalkGrating);
	pcModel->Cylinder(1, 3.2, 8.4, 1.5, 5, 6.6, [](const SPoint& p, const SPoint& n) { return (n.y > .5) ? Rgb(150, 160, 148) : gsMid; }, FK_MicrowaveDish);
	pcModel->Cylinder(0, 3.4, 3.4, 1.2, 5, 6.4, [](const SPoint& p, const SPoint& n) { return (n.x > .5) ? Rgb(150, 160, 148) : gsMid; }, FK_MicrowaveDish);
	AddLamp(pcModel, 5.6, 5.6, 1, .5);
	for (i = -1; i <= 1; i += 2)
	{
		pcModel->ThinWire(SPoint(4, 4, 14), SPoint(4, 4 + 2.4 * i, 15 + 1), Rgb(120, 136, 128), FK_Aerial);
	}

	cDrum = CPaint([](const SPoint& p, const SPoint& n)
	{
		if (PyGreater(n.x, n.y) > .8)
		{
			return Rgb(156, 164, 150);
		}
		return (PyMod(p.z * 1.2, 1) < .2) ? Rgb(56, 72, 74) : Rgb(92, 108, 104);
	});
	pcModel = pcModels->Add("drum relay");
	pcModel->Box(2, 2, 0, 6, 6, .8, gsDark, FK_Concrete);
	AddPole(pcModel, 4, 4, .8, 15, .5, gsSteel);
	pcModel->Cylinder(1, 4, 9.5, 2.3, 4.6, 7.4, cDrum, FK_MicrowaveDish);
	pcModel->Cylinder(0, 3.4, 5, 1.9, 4.8, 7.4, cDrum, FK_MicrowaveDish);
	pcModel->Cylinder(1, 3, 13.4, 1.3, 4.4, 6.4, cDrum, FK_MicrowaveDish);
	pcModel->Box(3.2, 4.4, 2, 5, 5.6, 4, gsPale, FK_JunctionBox);
	AddLamp(pcModel, 4, 4, 15.5, .5);

	pcModel = pcModels->Add("dipole ring", 1, 1, 1);
	pcModel->Cylinder(2, 4, 4, 1.8, 0, 1, gsDark, FK_Concrete);
	AddPole(pcModel, 4, 4, 1, 12, .4, gsSteel);
	pcModel->Ring(SPoint(4, 4, 9), 3.6, Rgb(120, 134, 126), FK_Aerial);
	for (i = 0; i < 8; i++)
	{
		x = 4 + 3.6 * cos(i * PI_MODEL / 4);
		y = 4 + 3.6 * sin(i * PI_MODEL / 4);
		pcModel->Wire(SPoint(x, y, 7.2), SPoint(x, y, 11), Rgb(152, 164, 152), FK_Aerial);
	}
	for (i = 0; i < 8; i++)
	{
		pcModel->ThinWire(SPoint(4, 4, 9), SPoint(4 + 3.6 * cos(i * PI_MODEL / 4), 4 + 3.6 * sin(i * PI_MODEL / 4), 9), Rgb(74, 92, 92));
	}

	pcModel = pcModels->Add("home aerials");
	pcModel->Box(2.6, 1.6, 0, 5.6, 4.6, 1.2, Rgb(80, 76, 66), FK_CinderBlock);
	pcModel->Wire(SPoint(4, 3, 1), SPoint(4.6, 3.4, 13), Rgb(104, 100, 88), FK_Pole, 2);
	pcModel->Wire(SPoint(6.4, 6, 0), SPoint(6, 6, 9), Rgb(104, 100, 88), FK_Pole);
	AddYagi(pcModel, 4.5, 3.4, 11.6, 6, 6, 2, Rgb(128, 142, 134), 20);
	AddYagi(pcModel, 4.3, 3.3, 8.4, 5, 5, 1.5, Rgb(150, 130, 92), 70);
	AddYagi(pcModel, 6, 6, 8.4, 3.6, 4, 1.4, Rgb(128, 142, 134), -35);
	pcModel->Dish(SPoint(4.8, 8.6, 6), 3.4, SPoint(-.3, -1, -.3), 34, Rgb(150, 152, 134), FK_MicrowaveDish);
	pcModel->ThinWire(SPoint(4.6, 3.4, 12), SPoint(6, 6, 9), gsBlack);
	pcModel->ThinWire(SPoint(4.4, 3.3, 7), SPoint(7.8, 7.6, .2), gsBlack);
	pcModel->ThinWire(SPoint(4.2, 3.2, 4), SPoint(.6, 6.8, .2), gsBlack);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddHutAndPipes(CModels* pcModels)
{
	CModel*	pcModel;
	CPaint	cWalls;
	SPaint	sColour;
	int32	i;
	float64	x;

	cWalls = PanelPaint(Rgb(82, 96, 92), 4);
	pcModel = pcModels->Add("roof hut");
	pcModel->Box(.4, .4, 0, 7.6, 7, 10, [cWalls](const SPoint& p, const SPoint& n)
	{
		if ((n.y > .5) && (2 < p.x) && (p.x < 5.4) && (p.z < 8))
		{
			return ((2.3 < p.x) && (p.x < 5.1) && (p.z < 7.7)) ? Rgb(40, 52, 56) : Rgb(100, 116, 110);
		}
		return cWalls.Get(p, n);
	}, FK_Concrete);
	pcModel->Box(0, 0, 10, 8, 7.4, 10.7, Rgb(58, 72, 74), FK_CorrugatedSteel);
	pcModel->Box(2.6, 7, 8.5, 4.8, 7.5, 9.1, Rgb(250, 214, 140), FK_FluorescentTube)->Keep();
	AddPole(pcModel, 6.6, 1.4, 10.7, 14, .25, gsSteel);

	pcModel = pcModels->Add("roof pipes", 1, 1, 2);
	pcModel->TakeTiesByPlace();
	for (i = 0; i < 2; i++)
	{
		sColour = (i == 0) ? Rgb(104, 122, 116) : gsCopper;
		pcModel->Cylinder(0, (i == 0) ? 2.2 : 4.4, 1.5, .75, 0, 8, [sColour](const SPoint& p, const SPoint& n) { return (PyMod(p.x, 4) < .4) ? Times(sColour, .6) : sColour; }, FK_CoolingPipe);
	}
	for (i = 0; i < 2; i++)
	{
		x = (i == 0) ? 1.6 : 5.6;
		pcModel->Box(x, 1, 0, x + .6, 5.6, .8, gsDark, FK_SteelGirder);
	}

	pcModel = pcModels->Add("roof duct", 1, 1, 2);
	pcModel->Box(0, 1.6, 1, 8, 6.4, 5, [](const SPoint& p, const SPoint& n) { return (PyMod(p.x, 4) < .35) ? Rgb(62, 78, 80) : Rgb(104, 118, 112); }, FK_VentGrille);
	for (i = 0; i < 2; i++)
	{
		x = (i == 0) ? 1.4 : 5.8;
		pcModel->Box(x, 2, 0, x + .8, 6, 1, gsDark, FK_SteelGirder);
	}

	pcModel = pcModels->Add("roof cooler row");
	pcModel->Box(.6, .8, 0, 7.4, 7.2, .8, gsDark, FK_SteelGirder);
	for (i = 0; i < 2; i++)
	{
		x = (i == 0) ? .9 : 4.2;
		pcModel->Box(x, 1.2, .8, x + 2.9, 6.8, 6, [x](const SPoint& p, const SPoint& n)
		{
			float64	d;

			if (!(n.y > .5))
			{
				return Rgb(108, 122, 114);
			}
			d = PyHypot(p.x - x - 1.45, p.z - 3.8);
			return ((d < 1.15) && (PyMod(d, .5) < .3)) ? Rgb(26, 34, 38) : Rgb(122, 136, 126);
		}, FK_MachineRoomAirConditioner);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The machines, tanks, dishes and aerials on the roofs.
//
//////////////////////////////////////////////////////////////////////////
void AddRoofModels(CModels* pcModels)
{
	AddTanksAndCoolers(pcModels);
	AddSkylightAndSigns(pcModels);
	AddTurningModels(pcModels, 0);
	AddBigDishes(pcModels);
	AddAerialsAndMasts(pcModels);
	AddHutAndPipes(pcModels);
}
