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


#define BANK_SKIN		.55		//How far over a bank's top its fine cells go.
#define BANK_SURFACES	2		//The most that its top is: a corner's and a nook's fold.
#define BANK_NEAR		.001	//How far apart two heights are that are the same.
#define BANK_SIDES		4
#define BANK_HEIGHTS	7
#define BANK_SIDE_LIGHT	.9		//Of its top's.


//Banks against the foot of a drop.  They're in pieces of a game cell, each as high at its back as its name says in fine cells.
enum EBankShape
{
	BS_Bank,		//Down to its front.
	BS_Corner,		//Round the outside of a corner, its high one at its north west.
	BS_Nook,		//The inside of one.
	BS_Fill,		//Level: it goes under one that's farther up.

	BS_NumShapes
};


enum EBankModelFace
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
const int32			gaiBankHeights[BANK_HEIGHTS] = {2, 3, 4, 5, 6, 7, 8};

const SPaint	gsBankGrass = {46, 78, 58, false};
const SPaint	gsBankDry = {82, 80, 53, false};
const SPaint	gsBankEarth = {74, 68, 58, false};
const SPaint	gsBankStone = {104, 116, 112, false};


//How high a bank is at a place.
struct SBank
{
	int32	iShape;
	int32	iHigh;

	float64	Get(float64 x, float64 y) const;
};


//A bank, with no bottom.
class CBankSolid : public CSolid
{
protected:
	SBank	msBank;

public:
			CBankSolid(const SBank& sBank, int32 iFace, uint16 uiKind);

protected:
	int32	Hits(SSolidHit* asHits, const SFloat64Vec3& o, const SFloat64Vec3& d) const override;
	void	AddTopHits(SSolidHit* asHits, int32* piHits, const SFloat64Vec3& o, const SFloat64Vec3& d) const;
	void	AddSideHits(SSolidHit* asHits, int32* piHits, const SFloat64Vec3& o, const SFloat64Vec3& d) const;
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
static SPaint GetBankFace(int32 iFace, const SPoint& p);
CBankSolid::CBankSolid(const SBank& sBank, int32 iFace, uint16 uiKind) : CSolid(CPaint([=](const SPoint& p, const SPoint& n) { return (n.z > 0) ? GetBankFace(iFace, p) : Times(GetBankFace(iFace, p), BANK_SIDE_LIGHT); }), uiKind)
{
	msBank = sBank;
}


//////////////////////////////////////////////////////////////////////////
//
// One surface goes down along y and the other along x.  Each is only the bank's top where that's as high as it is.
//
//////////////////////////////////////////////////////////////////////////
void CBankSolid::AddTopHits(SSolidHit* asHits, int32* piHits, const SFloat64Vec3& o, const SFloat64Vec3& d) const
{
	SFloat64Vec3	p;
	SFloat64Vec3	n;
	float64			fLength;
	float64			k;
	float64			t;
	int32			i;

	for (i = 0; i < ((msBank.iShape == BS_Corner) || (msBank.iShape == BS_Nook) ? BANK_SURFACES : 1); i++)
	{
		n.Init((i == 1) ? msBank.iHigh / 8.0 : 0, ((i == 0) && (msBank.iShape != BS_Fill)) ? msBank.iHigh / 8.0 : 0, 1);
		k = n.x * d.x + n.y * d.y + n.z * d.z;
		if (k == 0)
		{
			continue;
		}
		t = (msBank.iHigh - n.x * o.x - n.y * o.y - n.z * o.z) / k;
		p.Init(o.x + d.x * t, o.y + d.y * t, o.z + d.z * t);
		if ((p.x >= 0) && (p.x <= 8) && (p.y >= 0) && (p.y <= 8) && (fabs(p.z - msBank.Get(p.x, p.y)) < BANK_NEAR) && (*piHits < SOLID_HITS))
		{
			fLength = sqrt(n.x * n.x + n.y * n.y + n.z * n.z);
			asHits[*piHits].t = t;
			asHits[*piHits].n.Init(n.x / fLength, n.y / fLength, n.z / fLength);
			(*piHits)++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Up to where its top is.
//
//////////////////////////////////////////////////////////////////////////
void CBankSolid::AddSideHits(SSolidHit* asHits, int32* piHits, const SFloat64Vec3& o, const SFloat64Vec3& d) const
{
	SFloat64Vec3	p;
	float64			t;
	float64			fAt;
	float64			fAlong;
	int32			i;
	bool			bX;

	for (i = 0; i < BANK_SIDES; i++)
	{
		bX = i < 2;
		fAt = (i % 2 == 0) ? 0 : 8;
		if ((bX ? d.x : d.y) == 0)
		{
			continue;
		}
		t = bX ? ((fAt - o.x) / d.x) : ((fAt - o.y) / d.y);
		p.Init(bX ? fAt : (o.x + d.x * t), bX ? (o.y + d.y * t) : fAt, o.z + d.z * t);
		fAlong = bX ? p.y : p.x;
		if ((fAlong >= 0) && (fAlong <= 8) && (p.z >= 0) && (p.z <= msBank.Get(p.x, p.y)) && (*piHits < SOLID_HITS))
		{
			asHits[*piHits].t = t;
			asHits[*piHits].n.Init(bX ? ((fAt == 0) ? -1 : 1) : 0, bX ? 0 : ((fAt == 0) ? -1 : 1), 0);
			(*piHits)++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CBankSolid::Hits(SSolidHit* asHits, const SFloat64Vec3& o, const SFloat64Vec3& d) const
{
	int32	iHits;

	iHits = 0;
	AddTopHits(asHits, &iHits, o, d);
	AddSideHits(asHits, &iHits, o, d);
	return iHits;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBankSolid::IsInside(const SFloat64Vec3& p) const
{
	return (p.z <= msBank.Get(p.x, p.y) + BANK_SKIN) && (0 <= p.x) && (p.x <= 8) && (0 <= p.y) && (p.y <= 8);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBankSolid::GetBounds(SFloat64Vec3* psLow, SFloat64Vec3* psHigh) const
{
	psLow->Init(0, 0, 0);
	psHigh->Init(8, 8, msBank.iHigh);
}


//////////////////////////////////////////////////////////////////////////
//
// Grass from above, before LayPropTurf: a little browner in places.
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetTurf(const SPoint& p, const SPaint& sColour, int32 iSeed)
{
	float64	b;

	b = Dice(p.x * .7, p.y * .7 - p.z * .6, 9, iSeed);
	return (b > .9) ? Blend(sColour, gsBankEarth, .2) : ((b < .16) ? Blend(sColour, gsBankDry, .15) : sColour);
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
	pcParts->Add(new(malloc(sizeof(CBankSolid))) CBankSolid(sBank, iFace, gauiBankKinds[iFace]))->LeaveEdge();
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
static void AddBankSteps(CModels* pcModels, int32 iFace, const SBank& sBank)
{
	CModel*	pcModel;
	int32	h;
	int32	iSteps;
	int32	i;

	h = sBank.iHigh;
	iSteps = h + 1;
	pcModel = AddBankModel(pcModels, "bank steps", (iFace == BF_Grass) ? NULL : gaszBankFaces[iFace], h);
	AddBank(pcModel, iFace, sBank);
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
			for (i = 0; i < BANK_HEIGHTS; i++)
			{
				sBank.iHigh = gaiBankHeights[i];
				AddBank(AddBankModel(pcModels, gaszBankShapes[sBank.iShape], gaszBankFaces[iFace], sBank.iHigh), iFace, sBank);
			}
		}
	}
	sBank.iShape = BS_Bank;
	for (i = 0; i < BANK_HEIGHTS; i++)
	{
		sBank.iHigh = gaiBankHeights[i];
		AddBankSteps(pcModels, BF_Grass, sBank);
		AddBankSteps(pcModels, BF_Concrete, sBank);
		AddBankPath(pcModels, sBank);
	}
}

