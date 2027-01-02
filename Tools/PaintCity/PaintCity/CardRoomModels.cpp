/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#include "PythonMath.h"
#include "ModelPaints.h"
#include "ModelParts.h"
#include "Models.h"
#include "CardRoomModels.h"


#define WHEEL_X			1.9		//A roulette wheel's middle.
#define WHEEL_Y			2.2
#define WHEEL_RIM		1.5
#define WHEEL_POCKETS	12


static const SPaint	gsCloth = {38, 98, 76, false};
static const SPaint	gsBrass = {190, 146, 72, false};
static const SPaint	gsMahogany = {104, 50, 40, false};
static const SPaint	gsIvory = {226, 220, 196, false};
static const SPaint	gsBlackPocket = {34, 34, 40, false};
static const SPaint	gsRedPocket = {176, 48, 46, false};


//////////////////////////////////////////////////////////////////////////
//
// The pockets and the cone that they're round.
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetWheelPaint(const SPoint& p, const SPoint& n)
{
	float64	fOut;
	float64	fRound;

	fOut = PyHypot(p.x - WHEEL_X, p.y - WHEEL_Y);
	if ((n.z < .5) || (fOut > 1.25))
	{
		return gsBrass;
	}
	if (fOut < .5)
	{
		return gsMahogany;
	}
	fRound = (atan2(p.y - WHEEL_Y, p.x - WHEEL_X) + PI_MODEL) / (2 * PI_MODEL) * WHEEL_POCKETS;
	return (((int32)fRound & 1) != 0) ? gsRedPocket : gsBlackPocket;
}


//////////////////////////////////////////////////////////////////////////
//
// The squares that are staked on: three rows, red and black by turns.
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetLayoutPaint(const SPoint& p, const SPoint& n)
{
	int32	iAcross;
	int32	iDown;

	if ((n.z < .5) || (p.x < 3.9) || (p.x > 6.3) || (p.y < .8) || (p.y > 3.5))
	{
		return gsCloth;
	}
	iAcross = (int32)((p.x - 3.9) / .6);
	iDown = (int32)((p.y - .8) / .9);
	if ((PyMod(p.x - 3.9, .6) < .1) || (PyMod(p.y - .8, .9) < .14))
	{
		return gsIvory;
	}
	return (((iAcross + iDown) & 1) != 0) ? gsRedPocket : gsBlackPocket;
}


//////////////////////////////////////////////////////////////////////////
//
// It turns its own wheel, so that nobody has to stand by it.
//
//////////////////////////////////////////////////////////////////////////
static void MakeRoulette(CModels* pcModels)
{
	const struct {float64 x; float64 y; float64 h; SPaint sColour;}	asChips[] = {{4.2, 1.2, .4, gsRed}, {5.4, 2.1, .6, gsIvory}, {6, 3, .3, gsCyan}, {4.8, 3.9, .7, gsRed}, {5.6, 3.9, .4, gsIvory}};
	CModel*	pcModel;
	size	ui;

	pcModel = pcModels->Add("roulette table");
	pcModel->Box(1, 1.2, 0, 6, 3.2, 2.6, gsMahogany, FK_Desk);
	pcModel->Box(0, 0, 2.6, 7, 4.4, 3.4, [](const SPoint& p, const SPoint& n) { return (n.z > .5) ? gsMahogany : Times(gsMahogany, (PyMod(p.x + p.y, 1.4) < .2) ? 1.5 : 1); }, FK_Desk);
	pcModel->Box(.3, .3, 3.4, 6.7, 4.1, 3.44, CPaint(GetLayoutPaint), FK_Desk);
	pcModel->Cylinder(2, WHEEL_X, WHEEL_Y, WHEEL_RIM, 3.44, 3.8, CPaint(GetWheelPaint), FK_Desk);
	pcModel->Cylinder(2, WHEEL_X, WHEEL_Y, .22, 3.8, 4.5, gsBrass);
	pcModel->Ball(SPoint(WHEEL_X + .8, WHEEL_Y + .5, 3.95), .17, gsIvory);
	for (ui = 0; ui < sizeof(asChips) / sizeof(asChips[0]); ui++)
	{
		pcModel->Cylinder(2, asChips[ui].x, asChips[ui].y, .24, 3.44, 3.44 + asChips[ui].h, asChips[ui].sColour);
	}
	pcModel->Box(.4, 4.4, 2.8, 6.6, 4.46, 3.05, gsPink, FK_NeonTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
// The fruit on a reel: a cherry, a bell, a seven and a plum, in no order.
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetReelPaint(const SPoint& p, const SPoint& n)
{
	static const SPaint	asFruit[] = {{206, 52, 50, false}, {220, 170, 60, false}, {64, 110, 170, false}, {120, 62, 130, false}};
	float64				fAcross;
	float64				fDown;
	int32				iFruit;

	fAcross = PyMod(p.x - .5, .8);
	fDown = PyMod(p.z - 4.6, .8);
	if ((fAcross < .1) || (fAcross > .72))
	{
		return gsBlackPocket;
	}
	if ((fDown < .16) || (fDown > .64) || (fAcross < .24) || (fAcross > .6))
	{
		return gsIvory;
	}
	iFruit = (int32)((p.x - .5) / .8) * 3 + (int32)((p.z - 4.6) / .8) * 2;
	return asFruit[iFruit % 4];
}


//////////////////////////////////////////////////////////////////////////
//
// A one-armed bandit, all levers and springs: a tray for the winnings, three reels behind glass and its arm.
//
//////////////////////////////////////////////////////////////////////////
static void MakeBandit(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("one armed bandit");
	pcModel->Box(0, 0, 0, 3.4, 2.4, 2.8, [](const SPoint& p, const SPoint& n) { return (n.y > .5) && (PyMod(p.x, .7) < .2) ? gsBrass : gsMahogany; }, FK_ArcadeCabinet);
	pcModel->Box(0, 0, 2.8, 3.4, 2, 6.6, [](const SPoint& p, const SPoint& n) { return (n.y > .5) ? gsShopsChrome : Times(gsShopsChrome, .7); }, FK_ArcadeCabinet);
	pcModel->Cylinder(1, 1.7, 6.6, 1.7, 0, 1.8, [](const SPoint& p, const SPoint& n) { return (n.y > .5) ? gsRedPocket : gsShopsChrome; }, FK_ArcadeCabinet);
	pcModel->Cylinder(1, 1.7, 7, .7, 1.8, 1.9, Rgb(255, 206, 110), FK_ArcadeCabinet)->Keep();
	pcModel->Box(.5, 2, 4.6, 2.9, 2.08, 6.2, CPaint(GetReelPaint), FK_ArcadeCabinet)->Keep();
	pcModel->Box(.4, 2, 2.9, 3, 3, 3.3, gsBrass, FK_ArcadeCabinet);
	pcModel->Box(.7, 2.2, 3.3, 2.2, 2.8, 3.45, gsIvory);
	pcModel->Box(1.4, 2, 3.8, 2, 2.1, 4.2, Rgb(255, 120, 70), FK_CoinSlot)->Keep();
	pcModel->Wire(SPoint(3.7, 1.1, 3.8), SPoint(3.7, 1.5, 6.4), gsShopsChrome, FK_Air, 2);
	pcModel->Ball(SPoint(3.7, 1.5, 6.6), .34, gsRed);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a place is in a suit that's as big as from -1 to 1 each way: a heart, or a spade if it's black.
//
//////////////////////////////////////////////////////////////////////////
static bool IsInSuit(bool bBlack, float64 x, float64 z)
{
	if (bBlack)
	{
		return ((z < -.3) && (fabs(x) < .14)) || ((z < 0) ? (PyHypot(fabs(x) - .45, z + .1) < .5) : (fabs(x) < .93 - z * .95));
	}
	return (z > .2) ? (PyHypot(fabs(x) - .45, z - .3) < .5) : (fabs(x) < .77 + z * .9);
}


//////////////////////////////////////////////////////////////////////////
//
// Two of a pack's suits, lit, on a board high up.
//
//////////////////////////////////////////////////////////////////////////
static void MakeNeonSuits(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("neon suits");
	pcModel->Box(0, 0, 5.3, 7, .4, 8.7, gsSlate, FK_NeonTube);
	pcModel->Box(.1, .4, 5.4, 6.9, .48, 8.6, [](const SPoint& p, const SPoint& n)
	{
		bool	bBlack;

		bBlack = p.x > 3.5;
		if (!IsInSuit(bBlack, (p.x - (bBlack ? 5.15 : 1.85)) / 1.5, (p.z - 7) / 1.5))
		{
			return Rgb(26, 24, 34);
		}
		return bBlack ? gsCyan : gsPink;
	}, FK_NeonTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
// A horse that somebody won with once, in a frame.
//
//////////////////////////////////////////////////////////////////////////
static void MakeRacePicture(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("race picture");
	pcModel->Box(0, 0, 5, 4.6, .4, 8, [](const SPoint& p, const SPoint& n)
	{
		float64	x;
		float64	z;

		x = p.x - 2.3;
		z = p.z - 6.5;
		if ((n.y < .5) || (fabs(x) > 1.95) || (fabs(z) > 1.15))
		{
			return gsBrass;
		}
		if ((PyHypot(x * .55, z - .05) < .42) || ((x > .5) && (x < 1.5) && (fabs(z - .1 - (x - .5) * .7) < .24)))
		{
			return gsMahogany;			//Its body, its neck and its head.
		}
		if ((z < 0) && (z > -.8) && ((fabs(fabs(x - .05) - .62) < .13) || (fabs(fabs(x - .05) - .3) < .1)))
		{
			return gsMahogany;
		}
		return (z < -.55) ? Rgb(84, 112, 68) : Rgb(172, 168, 138);
	}, FK_Poster);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDartBoard(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("dart board");
	pcModel->Box(0, 0, 4.4, 4.4, .2, 8.4, gsMahogany, FK_Poster);
	pcModel->Cylinder(1, 2.2, 6.4, 1.7, .2, .45, [](const SPoint& p, const SPoint& n)
	{
		float64	fOut;
		float64	fRound;
		bool	bOdd;

		fOut = PyHypot(p.x - 2.2, p.z - 6.4);
		fRound = (atan2(p.z - 6.4, p.x - 2.2) + PI_MODEL) / (2 * PI_MODEL) * 10;
		bOdd = ((int32)fRound & 1) != 0;
		if ((fOut > 1.4) || (n.y < .5))
		{
			return gsBlackPocket;
		}
		if (fOut < .25)
		{
			return gsRed;
		}
		if ((fOut > 1.15) || ((fOut > .6) && (fOut < .8)))
		{
			return bOdd ? gsRedPocket : Rgb(52, 110, 74);
		}
		return bOdd ? gsBlackPocket : gsIvory;
	}, FK_Poster);
	pcModel->Wire(SPoint(2.6, .5, 6.9), SPoint(2.7, .9, 7), gsCyan, FK_Air, 2);
	pcModel->Wire(SPoint(1.8, .5, 6.1), SPoint(1.9, .9, 6.2), gsRed, FK_Air, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddCardRoomModels(CModels* pcModels)
{
	MakeRoulette(pcModels);
	MakeBandit(pcModels);
	MakeNeonSuits(pcModels);
	MakeRacePicture(pcModels);
	MakeDartBoard(pcModels);
}

