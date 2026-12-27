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
#include <string.h>
#include "PythonMath.h"
#include "ModelPaints.h"
#include "Clump.h"
#include "Models.h"


#define BANK_STRIPS		24
#define BANK_STRIP		(8.0 / BANK_STRIPS)
#define BANK_SKIN		.55		//How far over a bank's top its fine cells go.


//Banks against the foot of a drop.  They're in pieces of a game cell, each as high at its back as its name says in fine cells.
enum EBankShape
{
	BS_Bank,		//Down to its front.
	BS_Corner,		//Round the outside of a corner, its high one at its north west.
	BS_Nook,		//The inside of one.
	BS_Fill,		//Level: it goes under one that's farther up.

	BS_NumShapes
};


enum EBankFace
{
	BF_Grass,
	BF_Dry,
	BF_Rubble,
	BF_Concrete,

	BF_NumFaces
};


const char* const	gaszBankShapes[] = {"bank", "bank corner", "bank nook", "bank fill"};
const char* const	gaszBankFaces[] = {"grass", "dry", "rubble", "concrete"};
const uint16		gauiBankKinds[] = {FK_Grass, FK_Grass, FK_Earth, FK_Concrete};
const int32			gaiBankHeights[] = {2, 4, 6, 8};

const SPaint	gsBankGrass = {62, 92, 68, false};
const SPaint	gsBankDry = {104, 102, 66, false};
const SPaint	gsBankEarth = {74, 68, 58, false};
const SPaint	gsBankStone = {104, 116, 112, false};


//How high a bank is at a place.
struct SBank
{
	int32	iShape;
	int32	iHigh;

	float64	Get(float64 x, float64 y) const;
};


//A bank's fine cells, with nothing to see.
class CBankFill : public CSolid
{
protected:
	SBank	msBank;

public:
			CBankFill(const SBank& sBank, uint16 uiKind);

protected:
	int32	Hits(SSolidHit* asHits, const SFloat64Vec3& o, const SFloat64Vec3& d) const override;
	bool	IsInside(const SFloat64Vec3& p) const override;
	void	GetBounds(SFloat64Vec3* psLow, SFloat64Vec3* psHigh) const override;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 SBank::Get(float64 x, float64 y) const
{
	if (iShape == BS_Bank)
	{
		return iHigh * (1 - y / 8);
	}
	if (iShape == BS_Corner)
	{
		return iHigh * (1 - PyGreater(x, y) / 8);
	}
	if (iShape == BS_Nook)
	{
		return iHigh * (1 - PyLesser(x, y) / 8);
	}
	return iHigh;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBankFill::CBankFill(const SBank& sBank, uint16 uiKind) : CSolid(Rgb(0, 0, 0), uiKind)
{
	msBank = sBank;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CBankFill::Hits(SSolidHit* asHits, const SFloat64Vec3& o, const SFloat64Vec3& d) const
{
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBankFill::IsInside(const SFloat64Vec3& p) const
{
	return (p.z <= msBank.Get(p.x, p.y) + BANK_SKIN) && (0 <= p.x) && (p.x <= 8) && (0 <= p.y) && (p.y <= 8);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBankFill::GetBounds(SFloat64Vec3* psLow, SFloat64Vec3* psHigh) const
{
	psLow->Init(0, 0, 0);
	psHigh->Init(8, 8, msBank.iHigh);
}


//////////////////////////////////////////////////////////////////////////
//
// Grass from above: tufts, and bare places.
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetTurf(const SPoint& p, const SPaint& sColour, int32 iSeed)
{
	const float64	afLight[] = {.8, .92, 1, 1.05, 1.18};
	SPaint			c;
	float64			a;
	float64			b;

	a = Dice(p.x * 1.9, p.y * 1.9 - p.z * 1.7, 5, iSeed);
	b = Dice(p.x * .7, p.y * .7 - p.z * .6, 9, iSeed);
	c = (b > .9) ? Blend(sColour, gsBankEarth, .55) : ((b < .16) ? Blend(sColour, gsBankDry, .2) : sColour);
	return Times(c, afLight[(int32)(a * 5)]);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetRubble(const SPoint& p, int32 iSeed)
{
	float64	a;
	float64	b;

	a = Dice(p.x * 1.3, p.y * 1.3 - p.z * 1.2, 3, iSeed);
	b = Dice(p.x * 3, p.y * 3 - p.z * 2.7, 4, iSeed);
	return Times((a > .86) ? Rgb(92, 94, 88) : ((a > .78) ? Rgb(64, 70, 70) : gsBankEarth), .8 + .36 * b);
}


//////////////////////////////////////////////////////////////////////////
//
// Slabs with stains that run down from their seams.
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetSlabs(const SPoint& p, int32 iSeed)
{
	float64	u;
	float64	v;
	float64	a;
	float64	b;

	u = p.x;
	v = PyHypot(p.y, p.z);
	if ((PyMod(u, 4) < .16) || (PyMod(v, 4) < .18))
	{
		return Rgb(52, 64, 66);
	}
	a = Dice(u * 1.6, iSeed, 2);
	b = Dice(p.x * 2.4, p.y * 2.4, p.z * 2.4, iSeed);
	return Times(gsBankStone, (((a < .3) && (PyMod(v, 4) < 1 + a * 9)) ? .84 : 1) * (.94 + .12 * b));
}


//////////////////////////////////////////////////////////////////////////
//
// A bank's top is all painted as if it's level.
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetBankFace(int32 iFace, const SPoint& p)
{
	if (iFace == BF_Grass)
	{
		return GetTurf(p, gsBankGrass, 1);
	}
	if (iFace == BF_Dry)
	{
		return GetTurf(p, gsBankDry, 2);
	}
	if (iFace == BF_Rubble)
	{
		return GetRubble(p, 3);
	}
	return GetSlabs(p, 4);
}


//////////////////////////////////////////////////////////////////////////
//
// As light as the slope is, whichever side of a strip of it is seen.
//
//////////////////////////////////////////////////////////////////////////
static CPaint SlopePaint(int32 iFace, const SBank& sBank, float64 x, float64 y)
{
	const float64	e = .05;
	float64			dx;
	float64			dy;
	float64			fLength;
	float64			fLight;

	dx = (sBank.Get(x + e, y) - sBank.Get(x - e, y)) / (2 * e);
	dy = (sBank.Get(x, y + e) - sBank.Get(x, y - e)) / (2 * e);
	fLength = sqrt(dx * dx + dy * dy + 1);
	fLight = GetBrightness(SPoint(-dx / fLength, -dy / fLength, 1 / fLength));
	return CPaint([=](const SPoint& p, const SPoint& n) { return Times(GetBankFace(iFace, p), fLight / PyGreater(.3, GetBrightness(n))); });
}


//////////////////////////////////////////////////////////////////////////
//
// The top, in strips too fine to be seen as such.
//
//////////////////////////////////////////////////////////////////////////
static void AddBankTop(CSolids* pcParts, int32 iFace, const SBank& sBank)
{
	const float64	q = BANK_STRIP;
	float64			x;
	float64			y;
	float64			h;
	int32			i;
	int32			j;

	for (i = 0; i < BANK_STRIPS; i++)
	{
		for (j = 0; j < BANK_STRIPS; j++)
		{
			x = i * q;
			y = j * q;
			h = sBank.Get(x + q / 2, y + q / 2);
			if (h > .05)
			{
				pcParts->Box(x, y, PyGreater(0, h - .75), x + q, y + q, h, SlopePaint(iFace, sBank, x + q / 2, y + q / 2));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Down each side, where the bank isn't at the ground.
//
//////////////////////////////////////////////////////////////////////////
static void AddBankSides(CSolids* pcParts, int32 iFace, const SBank& sBank)
{
	const CPaint	cSide([=](const SPoint& p, const SPoint& n) { return Times(GetBankFace(iFace, p), .9); });
	const float64	q = BANK_STRIP;
	float64			a;
	float64			afHigh[4];
	int32			i;

	for (i = 0; i < BANK_STRIPS; i++)
	{
		a = i * q;
		afHigh[0] = sBank.Get(8, a + q / 2);
		afHigh[1] = sBank.Get(a + q / 2, 8);
		afHigh[2] = sBank.Get(0, a + q / 2);
		afHigh[3] = sBank.Get(a + q / 2, 0);
		if (afHigh[0] > .4)
		{
			pcParts->Box(7.9, a, 0, 8, a + q, afHigh[0] - .1, cSide);
		}
		if (afHigh[1] > .4)
		{
			pcParts->Box(a, 7.9, 0, a + q, 8, afHigh[1] - .1, cSide);
		}
		if (afHigh[2] > .4)
		{
			pcParts->Box(0, a, 0, .1, a + q, afHigh[2] - .1, cSide);
		}
		if (afHigh[3] > .4)
		{
			pcParts->Box(a, 0, 0, a + q, .1, afHigh[3] - .1, cSide);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddTufts(CSolids* pcParts, int32 iFace, const SBank& sBank)
{
	CPythonRandom	cRandom;
	CChars			szSeed;
	SPoint			a;
	SPoint			b;
	int32			i;

	szSeed.Init(gaszBankFaces[iFace]);
	szSeed.Append(sBank.iHigh);
	cRandom.Init(szSeed.Text());
	szSeed.Kill();
	for (i = 0; i < 12; i++)
	{
		a.x = cRandom.Uniform(.5, 7.5);
		a.y = cRandom.Uniform(.5, 7.5);
		a.z = sBank.Get(a.x, a.y);
		b.x = a.x + cRandom.Uniform(-.3, .3);
		b.y = a.y;
		b.z = a.z + cRandom.Uniform(.4, 1);
		pcParts->ThinWire(a, b, Times((iFace == BF_Grass) ? gsBankGrass : gsBankDry, cRandom.Uniform(.9, 1.5)));
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddLumps(CSolids* pcParts, const SBank& sBank)
{
	CPythonRandom	cRandom;
	float64			x;
	float64			y;
	float64			h;
	float64			w;
	int32			i;

	cRandom.Init((uint32)(sBank.iHigh + 5));
	for (i = 0; i < 6; i++)
	{
		x = cRandom.Uniform(1, 7);
		y = cRandom.Uniform(1, 7);
		h = sBank.Get(x, y);
		w = cRandom.Uniform(.3, .7);
		pcParts->Box(x - w, y - w, h - .3, x + w, y + w, h + w, Times(Rgb(96, 104, 100), cRandom.Uniform(.7, 1.1)));
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddBank(CSolids* pcParts, int32 iFace, const SBank& sBank)
{
	pcParts->Add(new(malloc(sizeof(CBankFill))) CBankFill(sBank, gauiBankKinds[iFace]));
	AddBankTop(pcParts, iFace, sBank);
	AddBankSides(pcParts, iFace, sBank);
	if ((sBank.iShape != BS_Fill) && ((iFace == BF_Grass) || (iFace == BF_Dry)))
	{
		AddTufts(pcParts, iFace, sBank);
	}
	if (iFace == BF_Rubble)
	{
		AddLumps(pcParts, sBank);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddBankRail(CSolids* pcParts, float64 x, int32 h)
{
	pcParts->ThinWire(SPoint(x, .2, h), SPoint(x, .2, h + 3), Rgb(104, 122, 116), FK_Air, 2);
	pcParts->ThinWire(SPoint(x, 7.6, .3), SPoint(x, 7.6, 3.4), Rgb(104, 122, 116), FK_Air, 2);
	pcParts->ThinWire(SPoint(x, .2, h + 3), SPoint(x, 7.6, 3.4), Rgb(150, 166, 156), FK_Air, 2);
	pcParts->ThinWire(SPoint(x, .2, h + 1.6), SPoint(x, 7.6, 1.9), Rgb(96, 112, 108));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CModel* AddBankModel(CModels* pcModels, const char* szShape, const char* szFace, int32 iHigh)
{
	CModel*	pcModel;
	CChars	szName;

	szName.Init(szShape);
	szName.Append(" ");
	if (szFace)
	{
		szName.Append(szFace);
		szName.Append(" ");
	}
	szName.Append(iHigh);
	pcModel = pcModels->Add(szName.Text());
	szName.Kill();
	return pcModel;
}


//////////////////////////////////////////////////////////////////////////
//
// Steps up a bank, with a rail.
//
//////////////////////////////////////////////////////////////////////////
static void AddBankSteps(CModels* pcModels, const SBank& sBank)
{
	CModel*	pcModel;
	int32	h;
	int32	iSteps;
	int32	i;

	h = sBank.iHigh;
	iSteps = h + 1;
	pcModel = AddBankModel(pcModels, "bank steps", NULL, h);
	AddBank(pcModel, BF_Grass, sBank);
	for (i = 0; i < iSteps; i++)
	{
		pcModel->Box(2, 8 - (i + 1) * 8 / (float64)iSteps, 0, 6, 8 - i * 8 / (float64)iSteps, PyLesser(h, (i + 1) * h / (float64)iSteps + .15), [](const SPoint& p, const SPoint& n) { return Times(Rgb(116, 126, 120), (n.z > .5) ? 1.12 : .8); });
	}
	AddBankRail(pcModel, 2, h);
	AddBankRail(pcModel, 6, h);
}


//////////////////////////////////////////////////////////////////////////
//
// A path that feet have made up one.
//
//////////////////////////////////////////////////////////////////////////
static void AddBankPath(CModels* pcModels, const SBank& sBank)
{
	CModel*	pcModel;
	float64	x;
	float64	y;
	float64	z;
	int32	h;
	int32	i;

	h = sBank.iHigh;
	pcModel = AddBankModel(pcModels, "bank path", NULL, h);
	AddBank(pcModel, BF_Grass, sBank);
	for (i = 0; i < 6; i++)
	{
		x = sin(i) * .7;
		y = 8 - (i + 1) * 8 / 6.0;
		z = h * (i + 1) / 6.0 + .12;
		pcModel->Picture(SPoint(3 + x, y, z), SPoint(5.4 + x, y, z), SPoint(3 + x, 8 - i * 8 / 6.0, h * i / 6.0 + .12), [](float64 u, float64 v) { return Times(Rgb(106, 94, 76), .8 + .35 * Dice(u * 2, v * 2, 7)); });
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddBankModels(CModels* pcModels)
{
	SBank	sBank;
	int32	iFace;
	int32	i;

	for (iFace = 0; iFace < BF_NumFaces; iFace++)
	{
		for (sBank.iShape = 0; sBank.iShape < BS_NumShapes; sBank.iShape++)
		{
			for (i = 0; i < 4; i++)
			{
				sBank.iHigh = gaiBankHeights[i];
				AddBank(AddBankModel(pcModels, gaszBankShapes[sBank.iShape], gaszBankFaces[iFace], sBank.iHigh), iFace, sBank);
			}
		}
	}
	sBank.iShape = BS_Bank;
	for (i = 0; i < 4; i++)
	{
		sBank.iHigh = gaiBankHeights[i];
		AddBankSteps(pcModels, sBank);
		AddBankPath(pcModels, sBank);
	}
}

