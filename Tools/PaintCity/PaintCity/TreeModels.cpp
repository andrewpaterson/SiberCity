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
#include "SiberCityLib/CityNumbers.h"
#include "PythonMath.h"
#include "ModelPaints.h"
#include "Clump.h"
#include "GrownPlants.h"
#include "TreeModels.h"


#define TREE_MIDDLE		8.0
#define TREE_ROUND		6.283


//A kind of tree.
struct STreeKind
{
	const char*	szName;
	int32		iSeeds;			//How many of it there are, each grown from a seed and in TREE_SIZES.
	float64		fBole;			//How high its trunk is before it forks, and how thick.
	float64		fThick;
	int32		iForks;			//How many, and how far they lean.
	float64		fLean;
	float64		fLong;			//A branch, and how much of that the next has.
	float64		fLess;
	int32		iDeep;
	float64		fClump;			//How big a clump of leaves is, and how flat.
	float64		fFlat;
	SPaint		sBark;
	SPaint		sLeaf;
	SPaint		sSick;			//Its leaves when it's dying.
	float64		fHigh;
	float64		fWide;
};


const STreeKind	gasTreeKinds[] =
{
	{"plane", 2, 6.4, .85, 4, .62, 4.6, .66, 3, 2.5, .8, {86, 88, 80, false}, {62, 104, 74, false}, {132, 104, 58, false}, 20.5, 7.4},
	{"poplar", 1, 3.0, .6, 3, .16, 6.6, .76, 3, 1.7, 1.3, {92, 98, 92, false}, {66, 112, 86, false}, {140, 122, 62, false}, 21.5, 3.4},
	{"willow", 1, 5.6, .95, 5, .8, 4.4, .6, 2, 2.1, .8, {72, 70, 60, false}, {88, 122, 78, false}, {136, 118, 66, false}, 17.5, 7.4},
	{"pine", 1, 20.0, .6, 0, 0, 0, 0, 0, 0, 0, {80, 62, 52, false}, {40, 84, 74, false}, {122, 78, 52, false}, 21.8, 5.4},
	{"birch", 2, 6.8, .5, 4, .45, 4.6, .7, 3, 1.7, 1, {170, 178, 170, false}, {104, 138, 82, false}, {158, 132, 62, false}, 20.5, 5.4},
	{"oak", 2, 4.0, 1.3, 5, .95, 4.6, .7, 3, 2.5, .72, {64, 60, 54, false}, {54, 88, 62, false}, {120, 84, 50, false}, 17.0, 7.6},
	{"ginkgo", 1, 6.0, .6, 4, .45, 4.2, .7, 3, 1.9, .95, {88, 86, 78, false}, {206, 166, 66, false}, {142, 108, 52, false}, 20.0, 5.4},
	{"cherry", 1, 4.4, .7, 5, .78, 4.2, .68, 3, 2.0, .75, {66, 52, 54, false}, {212, 126, 160, false}, {134, 92, 84, false}, 15.5, 7.2},
	{"jacaranda", 1, 4.6, .7, 4, .7, 4.8, .7, 3, 2.1, .7, {104, 90, 74, false}, {134, 106, 196, false}, {138, 116, 84, false}, 16.5, 7.6},
	{"stinkwood", 1, 3.4, .75, 5, .75, 4.4, .68, 3, 2.1, .8, {154, 148, 136, false}, {92, 134, 52, false}, {138, 116, 84, false}, 15.0, 7.6},
	{"hook thorn", 1, 2.4, .7, 5, .95, 4.0, .66, 3, 1.9, .6, {66, 54, 48, false}, {112, 142, 66, false}, {138, 116, 84, false}, 11.5, 7.6},
	{"canary pine", 1, 20.0, .6, 0, 0, 0, 0, 0, 0, 0, {156, 104, 74, false}, {72, 112, 58, false}, {138, 116, 84, false}, 21.8, 4.4},
	{"viburnum", 1, 1.2, .5, 5, .95, 2.6, .66, 3, 2.0, .7, {86, 72, 60, false}, {44, 84, 32, false}, {138, 116, 84, false}, 8.0, 6.4},
	{"lilly pilly", 1, 2.0, .5, 4, .45, 3.2, .7, 3, 2.0, 1, {86, 72, 60, false}, {58, 88, 38, false}, {138, 116, 84, false}, 12.0, 5.6},
	{"laurel", 1, 2.0, .5, 4, .55, 2.8, .7, 3, 2.0, .9, {86, 72, 60, false}, {62, 92, 44, false}, {138, 116, 84, false}, 10.5, 5.8},
	{"hackberry", 1, 3.6, .8, 5, .75, 4.6, .68, 3, 2.3, .8, {136, 128, 118, false}, {58, 100, 44, false}, {138, 116, 84, false}, 16.5, 7.6},
	{"karee", 1, 2.8, .75, 5, .9, 4.0, .66, 3, 2.0, .7, {84, 70, 58, false}, {82, 108, 50, false}, {138, 116, 84, false}, 12.5, 7.6},
};


static const char* const	gaszShrubs[] = {"plumbago shrub", "num num shrub", "barberry shrub", "hibiscus shrub", "box shrub"};
const char* const	gaszTreeStages[] = {"lush", "well", "thin", "dying", "dead"};


struct SLimb
{
	SPoint	sFrom;
	SPoint	sTo;
	float64	fFrom;			//How thick it is at each end.
	float64	fTo;
	int32	iDeep;			//How many forks it's from the trunk.
};


//Where there are leaves, if it still has them.
struct SLeaves
{
	SPoint	sMiddle;
	float64	fSize;
};


//A tree's limbs and where its leaves are, as they'd be when it's well.
struct SGrowth
{
	const STreeKind*			psKind;
	CPythonRandom				cRandom;
	CArrayTemplate<SLimb>		asLimbs;
	CArrayTemplate<SLeaves>		asLeaves;
};


//How a tree is in one of its stages.
struct STreeLook
{
	const STreeKind*	psKind;
	int32				iStage;
	int32				iSeed;
	CPaint				cBark;
	SPaint				sLeaf;
	float64				fKeep;		//How many of its leaves it still has.
	float64				fHole;		//How open they are.
	float64				fSize;
	SPoint				sCrown;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* GetTreeStageName(int32 iStage)
{
	return gaszTreeStages[iStage];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPoint GetPart(const SPoint& sFrom, const SPoint& sTo, float64 f)
{
	return SPoint(sFrom.x + (sTo.x - sFrom.x) * f, sFrom.y + (sTo.y - sFrom.y) * f, sFrom.z + (sTo.z - sFrom.z) * f);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CPaint BarkPaint(const SPaint& sColour, int32 iSeed)
{
	return CPaint([=](const SPoint& p, const SPoint& n)
	{
		float64	k;

		k = Dice((p.x - p.y) * 2.6, p.z * .35 + Dice((p.x - p.y) * 2.6, iSeed) * 3, iSeed);
		return Times(sColour, (k < .3) ? .7 : ((k > .8) ? 1.2 : 1));
	});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CPaint BirchPaint(const SPaint& sColour, int32 iSeed)
{
	return CPaint([=](const SPoint& p, const SPoint& n) { return (Dice((p.x - p.y) * 1.6, p.z * 2.4, iSeed) < .2) ? Rgb(40, 42, 42) : sColour; });
}


//////////////////////////////////////////////////////////////////////////
//
// A branch, or a length of trunk: round and solid if it's thick enough to be.
//
//////////////////////////////////////////////////////////////////////////
static void AddLimb(CSolids* pcParts, const SPoint& a, const SPoint& b, float64 fFrom, float64 fTo, const CPaint& cBark)
{
	int32	iBalls;
	int32	i;

	if (PyGreater(fFrom, fTo) < .3)
	{
		pcParts->Wire(a, b, Times(cBark.Get(SPoint(0, 0, 0), SPoint(1, 0, 0)), .95), FK_TreeTrunk, (fFrom > .17) ? 2 : 1);
		return;
	}
	if (a.z < .1)
	{
		pcParts->Cone(2, a.x, a.y, fFrom * 1.35, fFrom, 0, .9, cBark, FK_TreeTrunk);
		AddLimb(pcParts, SPoint(a.x, a.y, .7), b, fFrom, fTo, cBark);
		return;
	}
	iBalls = Greater(2, (int32)(PyDist(a, b) / (PyGreater(fTo, .28) * .55)));
	for (i = 0; i <= iBalls; i++)
	{
		pcParts->Ball(SPoint(a.x + (b.x - a.x) * i / iBalls, a.y + (b.y - a.y) * i / iBalls, a.z + (b.z - a.z) * i / iBalls), fFrom + (fTo - fFrom) * i / iBalls, cBark, FK_TreeTrunk);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddLimbTo(SGrowth* psGrowth, const SPoint& a, const SPoint& b, float64 fFrom, float64 fTo, int32 iDeep)
{
	SLimb*	psLimb;

	psLimb = psGrowth->asLimbs.Add();
	psLimb->sFrom = a;
	psLimb->sTo = b;
	psLimb->fFrom = fFrom;
	psLimb->fTo = fTo;
	psLimb->iDeep = iDeep;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddLeavesTo(SGrowth* psGrowth, const SPoint& sMiddle, float64 fSize)
{
	SLeaves*	psLeaves;

	psLeaves = psGrowth->asLeaves.Add();
	psLeaves->sMiddle = sMiddle;
	psLeaves->fSize = fSize;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a branch that's fLong gets to, no higher or farther out than its kind of tree does. psWay becomes its own.
//
//////////////////////////////////////////////////////////////////////////
static SPoint GetBranchEnd(const STreeKind* psKind, const SPoint& sAt, SPoint* psWay, float64 fRound, float64 fLean, float64 fLong, int32 iDeep)
{
	SPoint	d;
	SPoint	b;
	float64	fLength;
	float64	fOut;
	float64	fMost;

	d = SPoint(psWay->x + cos(fRound) * fLean, psWay->y + sin(fRound) * fLean, psWay->z * ((iDeep == 1) ? 1 : .8) + .1);
	fLength = sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
	*psWay = SPoint(d.x / fLength, d.y / fLength, d.z / fLength);
	b = SPoint(sAt.x + psWay->x * fLong, sAt.y + psWay->y * fLong, sAt.z + psWay->z * fLong);
	b.z = PyLesser(b.z, psKind->fHigh - psKind->fClump * .7);
	fOut = PyHypot(b.x - TREE_MIDDLE, b.y - TREE_MIDDLE);
	fMost = psKind->fWide - psKind->fClump * .55;
	if (fOut > fMost)
	{
		b.x = TREE_MIDDLE + (b.x - TREE_MIDDLE) * fMost / fOut;
		b.y = TREE_MIDDLE + (b.y - TREE_MIDDLE) * fMost / fOut;
	}
	return b;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void Fork(SGrowth* psGrowth, const SPoint& sAt, const SPoint& sWay, float64 fLong, float64 fThick, int32 iDeep)
{
	const int32			aiForks[] = {2, 2, 3};
	const STreeKind*	psKind;
	CPythonRandom*		pcRandom;
	SPoint				sOn;
	SPoint				b;
	float64				fTurn;
	float64				fRound;
	float64				fLean;
	int32				iForks;
	int32				i;

	psKind = psGrowth->psKind;
	pcRandom = &psGrowth->cRandom;
	iForks = (iDeep == 1) ? psKind->iForks : aiForks[pcRandom->Below(3)];
	fTurn = pcRandom->Uniform(0, 6.28);
	for (i = 0; i < iForks; i++)
	{
		fRound = fTurn + 6.28 * i / iForks + pcRandom->Uniform(-.35, .35);
		fLean = psKind->fLean * pcRandom->Uniform(.7, 1.25);
		sOn = sWay;
		b = GetBranchEnd(psKind, sAt, &sOn, fRound, fLean, fLong * pcRandom->Uniform(.75, 1.15), iDeep);
		AddLimbTo(psGrowth, sAt, b, fThick, fThick * .6, iDeep);
		if (iDeep < psKind->iDeep)
		{
			Fork(psGrowth, b, sOn, fLong * psKind->fLess, fThick * .62, iDeep + 1);
		}
		if (iDeep >= psKind->iDeep - 1)
		{
			AddLeavesTo(psGrowth, b, psKind->fClump * pcRandom->Uniform(.75, 1.15));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 GetHighestLeaves(SGrowth* psGrowth)
{
	float64	fHighest;
	size	ui;

	fHighest = psGrowth->asLeaves.Get(0)->sMiddle.z;
	for (ui = 1; ui < psGrowth->asLeaves.NumElements(); ui++)
	{
		fHighest = PyGreater(fHighest, psGrowth->asLeaves.Get(ui)->sMiddle.z);
	}
	return fHighest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void GrowPine(SGrowth* psGrowth)
{
	const STreeKind*	psKind;
	float64				x;
	float64				y;

	psKind = psGrowth->psKind;
	x = TREE_MIDDLE + psGrowth->cRandom.Uniform(-.4, .4);
	y = TREE_MIDDLE + psGrowth->cRandom.Uniform(-.4, .4);
	AddLimbTo(psGrowth, SPoint(TREE_MIDDLE, TREE_MIDDLE, 0), SPoint(x, y, psKind->fHigh - .6), psKind->fThick, .12, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// A trunk in three lengths that forks into branches, with leaves in clumps at their ends.
//
//////////////////////////////////////////////////////////////////////////
static void Grow(SGrowth* psGrowth)
{
	const STreeKind*	psKind;
	SPoint				q;
	SPoint				b;
	int32				i;

	psKind = psGrowth->psKind;
	if (psKind->iForks == 0)
	{
		GrowPine(psGrowth);
		return;
	}
	q.x = TREE_MIDDLE + psGrowth->cRandom.Uniform(-.5, .5);
	q.y = TREE_MIDDLE + psGrowth->cRandom.Uniform(-.5, .5);
	q.z = 0;
	for (i = 0; i < 3; i++)
	{
		b.x = q.x + psGrowth->cRandom.Uniform(-.5, .5) * psKind->fLean;
		b.y = q.y + psGrowth->cRandom.Uniform(-.5, .5) * psKind->fLean;
		b.z = psKind->fBole * (i + 1) / 3;
		AddLimbTo(psGrowth, q, b, psKind->fThick * (1.25 - .16 * i), psKind->fThick * (1.25 - .16 * (i + 1)), 0);
		q = b;
	}
	Fork(psGrowth, q, SPoint(0, 0, 1), psKind->fLong, psKind->fThick * .62, 1);
	if (strcmp(psKind->szName, "poplar") != 0)
	{
		AddLeavesTo(psGrowth, SPoint(TREE_MIDDLE, TREE_MIDDLE, PyLesser(psKind->fHigh - psKind->fClump * 1.4, GetHighestLeaves(psGrowth))), psKind->fClump * 1.15);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void InitGrowth(SGrowth* psGrowth, const STreeKind* psKind, int32 iSeed)
{
	CChars	szSeed;

	szSeed.Init(psKind->szName);
	szSeed.Append(iSeed);
	psGrowth->psKind = psKind;
	psGrowth->cRandom.Init(szSeed.Text());
	psGrowth->asLimbs.Init();
	psGrowth->asLeaves.Init();
	Grow(psGrowth);
	szSeed.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void KillGrowth(SGrowth* psGrowth)
{
	psGrowth->asLeaves.Kill();
	psGrowth->asLimbs.Kill();
	psGrowth->cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void GetTreeLook(STreeLook* psLook, SGrowth* psGrowth, int32 iStage, int32 iSeed)
{
	const float64	afBark[] = {0, 0, .15, .4, .65};
	const float64	afLeaf[] = {0, .1, .42, .95, 1};
	const float64	afKeep[] = {1, .92, .58, .24, 0};
	const float64	afHole[] = {.03, .07, .17, .3, 1};
	const float64	afSize[] = {1.06, .96, .82, .72, 0};
	SPaint			sBark;
	float64			fSum;
	size			ui;

	psLook->psKind = psGrowth->psKind;
	psLook->iStage = iStage;
	psLook->iSeed = iSeed;
	sBark = Blend(psLook->psKind->sBark, Rgb(70, 66, 60), afBark[iStage]);
	psLook->cBark = (strcmp(psLook->psKind->szName, "birch") == 0) ? BirchPaint(sBark, iSeed) : BarkPaint(sBark, iSeed);
	psLook->sLeaf = Blend(psLook->psKind->sLeaf, psLook->psKind->sSick, afLeaf[iStage]);
	psLook->fKeep = afKeep[iStage];
	psLook->fHole = afHole[iStage];
	psLook->fSize = afSize[iStage];
	psLook->sCrown = SPoint(8, 8, 8);
	if (psGrowth->asLeaves.NumElements() != 0)
	{
		fSum = 0;
		for (ui = 0; ui < psGrowth->asLeaves.NumElements(); ui++)
		{
			fSum += psGrowth->asLeaves.Get(ui)->sMiddle.z;
		}
		psLook->sCrown.z = fSum / (float64)psGrowth->asLeaves.NumElements() - 1.5;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One of the branches in a ring of a pine's, or what's left of it.
//
//////////////////////////////////////////////////////////////////////////
static void AddPineBranch(CSolids* pcParts, CPythonRandom* pcRandom, STreeLook* psLook, float64 fRound, float64 fOut, float64 z)
{
	float64	x;
	float64	y;
	float64	f;
	int32	j;

	fOut = fOut * pcRandom->Uniform(.78, 1.05);
	x = 8 + cos(fRound) * fOut;
	y = 8 + sin(fRound) * fOut;
	if ((psLook->iStage == TS_Dead) || (pcRandom->Random() > psLook->fKeep + .12))
	{
		if ((psLook->iStage > TS_Well) && (pcRandom->Random() < .7))
		{
			pcParts->Wire(SPoint(8, 8, z + .5), SPoint(8 + (x - 8) * .8, 8 + (y - 8) * .8, z - .3), Times(psLook->psKind->sBark, .8), FK_TreeTrunk);
		}
		return;
	}
	for (j = 1; j < 4; j++)
	{
		f = j / 3.2;
		AddClump(pcParts, SPoint(8 + (x - 8) * f, 8 + (y - 8) * f, z + .5 - f * 1.5), (1.15 - .2 * j) * psLook->fSize + .15, Times(psLook->sLeaf, .84 + .12 * j), psLook->fHole + .06, psLook->iSeed + (int32)z, SPoint(8, 8, z - 2));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddPine(CSolids* pcParts, CPythonRandom* pcRandom, STreeLook* psLook, SLimb* psTrunk)
{
	SPoint	b;
	float64	fTop;
	float64	fTo;
	float64	fOut;
	float64	z;
	int32	iBranches;
	int32	i;

	fTop = psLook->psKind->fHigh;
	b = psTrunk->sTo;
	fTo = psTrunk->fTo;
	if (psLook->iStage == TS_Dead)
	{
		b = GetPart(psTrunk->sFrom, b, .62);
		fTo = .34;
	}
	AddLimb(pcParts, psTrunk->sFrom, b, psTrunk->fFrom, fTo, psLook->cBark);
	z = 4.2 + pcRandom->Random();
	while (z < b.z - .4)
	{
		fOut = psLook->psKind->fWide * pow(1 - (z - 3) / (fTop - 2.4), .85);
		iBranches = Greater(4, (int32)(fOut * 2.1));
		for (i = 0; i < iBranches; i++)
		{
			AddPineBranch(pcParts, pcRandom, psLook, (float64)i / iBranches * TREE_ROUND + z * 1.7, fOut, z);
		}
		z += 1.75;
	}
	if (psLook->iStage < TS_Dying)
	{
		AddClump(pcParts, SPoint(8, 8, fTop - .9), .6, Times(psLook->sLeaf, 1.2), psLook->fHole, psLook->iSeed, SPoint(8, 8, fTop - 2));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Twigs that leaves would hide.
//
//////////////////////////////////////////////////////////////////////////
static void AddTwigs(CSolids* pcParts, CPythonRandom* pcRandom, STreeLook* psLook, const SPoint& b)
{
	SPoint	e;
	int32	iTwigs;
	int32	i;

	iTwigs = (psLook->iStage == TS_Dying) ? 2 : 1;
	for (i = 0; i < iTwigs; i++)
	{
		e.x = b.x + pcRandom->Uniform(-1.3, 1.3);
		e.y = b.y + pcRandom->Uniform(-1.3, 1.3);
		e.z = b.z + pcRandom->Uniform(-1.3, 1.3);
		e.x = PyLesser(15.4, PyGreater(.6, e.x));
		e.y = PyLesser(15.4, PyGreater(.6, e.y));
		e.z = PyLesser(21.5, b.z + pcRandom->Uniform(.1, 1.6));
		pcParts->Wire(b, e, Times(psLook->psKind->sBark, .8), FK_TreeTrunk);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's broken off a dead one isn't there.
//
//////////////////////////////////////////////////////////////////////////
static void AddLimbs(CSolids* pcParts, CPythonRandom* pcRandom, STreeLook* psLook, SGrowth* psGrowth)
{
	SLimb	sLimb;
	float64	fBroken;
	size	ui;

	fBroken = pcRandom->Uniform(.35, .7);
	for (ui = 0; ui < psGrowth->asLimbs.NumElements(); ui++)
	{
		sLimb = *psGrowth->asLimbs.Get(ui);
		if ((psLook->iStage == TS_Dead) && (sLimb.iDeep >= 2) && (pcRandom->Random() < .55))
		{
			continue;
		}
		if ((psLook->iStage == TS_Dead) && (sLimb.iDeep == 1) && (pcRandom->Random() < .4))
		{
			sLimb.sTo = GetPart(sLimb.sFrom, sLimb.sTo, fBroken);
			sLimb.fTo = sLimb.fFrom * .85;
		}
		if ((psLook->iStage == TS_Dying) && (sLimb.iDeep == psLook->psKind->iDeep) && (pcRandom->Random() < .25))
		{
			continue;
		}
		AddLimb(pcParts, sLimb.sFrom, sLimb.sTo, sLimb.fFrom, sLimb.fTo, psLook->cBark);
		if ((psLook->iStage >= TS_Dying) && (sLimb.iDeep >= psLook->psKind->iDeep - 1))
		{
			AddTwigs(pcParts, pcRandom, psLook, sLimb.sTo);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Several together aren't as round as one, and the lowest are the darkest.
//
//////////////////////////////////////////////////////////////////////////
static void AddClumps(CSolids* pcParts, CPythonRandom* pcRandom, STreeLook* psLook, const SPoint& c, float64 w, int32 iSeed)
{
	SPoint	q;
	float64	t;
	float64	u;
	float64	fUp;
	int32	j;

	for (j = 0; j < 6; j++)
	{
		t = pcRandom->Uniform(0, TREE_ROUND);
		u = pcRandom->Uniform(.25, .85) * w;
		fUp = pcRandom->Uniform(-.55, .6);
		q.x = PyLesser(15.2, PyGreater(.8, c.x + cos(t) * u));
		q.y = PyLesser(15.2, PyGreater(.8, c.y + sin(t) * u));
		q.z = c.z + fUp * w * psLook->psKind->fFlat;
		AddClump(pcParts, q, w * pcRandom->Uniform(.36, .6), Times(psLook->sLeaf, .94 + fUp * .3), psLook->fHole, iSeed + j, psLook->sCrown);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Leaves that hang, as a willow's do.
//
//////////////////////////////////////////////////////////////////////////
static void AddHangingLeaves(CSolids* pcParts, CPythonRandom* pcRandom, STreeLook* psLook, const SPoint& c, float64 w)
{
	const float64	afLight[] = {.7, .9, 1.1, 1.3};
	SPoint			sEnd;
	SPaint			sColour;
	float64			t;
	float64			x;
	float64			y;
	float64			z;
	float64			fLow;
	int32			j;

	for (j = 0; j < 9; j++)
	{
		t = pcRandom->Uniform(0, TREE_ROUND);
		x = c.x + cos(t) * w * .85;
		y = c.y + sin(t) * w * .85;
		if (!((.5 < x) && (x < 15.5) && (.5 < y) && (y < 15.5)))
		{
			continue;
		}
		z = c.z + pcRandom->Uniform(-.6, .3);
		fLow = PyGreater(1.8, z - pcRandom->Uniform(3.5, 8) * ((psLook->iStage < TS_Thin) ? 1 : .7));
		while (z > fLow)
		{
			sEnd.x = x + pcRandom->Uniform(-.2, .2);
			sEnd.y = y + pcRandom->Uniform(-.2, .2);
			sEnd.z = z - .8;
			sColour = Times(psLook->sLeaf, afLight[pcRandom->Below(4)]);
			pcParts->Wire(SPoint(x, y, z), sEnd, sColour, FK_Leaves, 1 + pcRandom->Below(2));
			z -= .8;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's fallen under a cherry, a ginkgo or a jacaranda.
//
//////////////////////////////////////////////////////////////////////////
static void AddFallenLeaves(CSolids* pcParts, CPythonRandom* pcRandom, const SPaint& sLeaf)
{
	float64	t;
	float64	q;
	int32	i;

	for (i = 0; i < 26; i++)
	{
		t = pcRandom->Uniform(0, TREE_ROUND);
		q = pcRandom->Uniform(1.5, 7.3);
		pcParts->ThinWire(SPoint(8 + cos(t) * q, 8 + sin(t) * q, .1), SPoint(8.2 + cos(t) * q, 8 + sin(t) * q, .1), Times(sLeaf, pcRandom->Uniform(.6, .95)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddLeaves(CSolids* pcParts, CPythonRandom* pcRandom, STreeLook* psLook, SGrowth* psGrowth)
{
	SLeaves*	psLeaves;
	float64		w;
	int32		i;

	for (i = 0; i < (int32)psGrowth->asLeaves.NumElements(); i++)
	{
		if (pcRandom->Random() > psLook->fKeep)
		{
			continue;
		}
		psLeaves = psGrowth->asLeaves.Get(i);
		w = psLeaves->fSize * psLook->fSize;
		AddClumps(pcParts, pcRandom, psLook, psLeaves->sMiddle, w, psLook->iSeed + i * 7);
		if (strcmp(psLook->psKind->szName, "willow") == 0)
		{
			AddHangingLeaves(pcParts, pcRandom, psLook, psLeaves->sMiddle, w);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static const STreeKind* GetTreeKind(const char* szKind)
{
	int32	i;

	for (i = 0; strcmp(gasTreeKinds[i].szName, szKind) != 0; i++)
	{
	}
	return &gasTreeKinds[i];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddFallenBits(CSolids* pcParts, CPythonRandom* pcRandom, const SPaint& sLeaf)
{
	float64	x;
	float64	y;
	int32	i;

	for (i = 0; i < 6; i++)
	{
		x = 8 + pcRandom->Uniform(-2, 2);
		y = 8 + pcRandom->Uniform(-2, 2);
		pcParts->Cylinder(2, x, y, .22, 0, .3, Times(sLeaf, .8));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddTree(CSolids* pcParts, const char* szKind, int32 iStage, int32 iSeed)
{
	SGrowth			sGrowth;
	STreeLook		sLook;
	CPythonRandom	cRandom;
	CChars			szSeed;

	szSeed.Init(szKind);
	szSeed.Append(gaszTreeStages[iStage]);
	szSeed.Append(iSeed);
	cRandom.Init(szSeed.Text());
	szSeed.Kill();
	InitGrowth(&sGrowth, GetTreeKind(szKind), iSeed);
	GetTreeLook(&sLook, &sGrowth, iStage, iSeed);
	if (sLook.psKind->iForks == 0)
	{
		AddPine(pcParts, &cRandom, &sLook, sGrowth.asLimbs.Get(0));
	}
	else
	{
		AddLimbs(pcParts, &cRandom, &sLook, &sGrowth);
		AddLeaves(pcParts, &cRandom, &sLook, &sGrowth);
		if ((iStage == TS_Lush) && ((strcmp(szKind, "cherry") == 0) || (strcmp(szKind, "ginkgo") == 0) || (strcmp(szKind, "jacaranda") == 0)))
		{
			AddFallenLeaves(pcParts, &cRandom, sLook.sLeaf);
		}
		if (iStage >= TS_Dying)
		{
			AddFallenBits(pcParts, &cRandom, sLook.sLeaf);
		}
	}
	KillGrowth(&sGrowth);
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddStump(CSolids* pcParts)
{
	const CPaint	cBark(BarkPaint(Rgb(66, 62, 56), 3));
	const float64	afRound[] = {.4, 1.9, 3.3, 4.9};
	int32			i;

	pcParts->Cone(2, 4, 4, 1.7, 1.25, 0, 1.9, [=](const SPoint& p, const SPoint& n)
	{
		if (!(n.z > .5))
		{
			return cBark.Get(p, n);
		}
		return ((int32)(PyHypot(p.x - 4, p.y - 4) * 3) % 2 != 0) ? Rgb(118, 104, 82) : Rgb(92, 80, 64);
	}, FK_TreeTrunk);
	for (i = 0; i < 4; i++)
	{
		AddLimb(pcParts, SPoint(4, 4, .5), SPoint(4 + cos(afRound[i]) * 2.8, 4 + sin(afRound[i]) * 2.8, .1), .55, .3, BarkPaint(Rgb(60, 58, 52), 4));
	}
	pcParts->Quad(SPoint(4.2, 3.4, 1.9), SPoint(5.2, 3.9, 1.9), SPoint(4.3, 3.3, 3.2), Rgb(104, 92, 72));
	for (i = 0; i < 2; i++)
	{
		pcParts->Ball(SPoint(5.2 + i * .5, 5.4, .5 + i * .4), .4, Rgb(128, 104, 74));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Tied to a stake.
//
//////////////////////////////////////////////////////////////////////////
static void AddSapling(CSolids* pcParts, int32 iStage)
{
	const float64	afSick[] = {0, 0, .4, 1, 1};
	const int32		aiLeaves[] = {0, 11, 8, 4, 0};
	CPythonRandom	cRandom;
	SPaint			sLeaf;
	SPoint			q;
	int32			i;

	cRandom.Init((uint32)5);
	AddLimb(pcParts, SPoint(4, 4, 0), SPoint(4.2, 3.9, 6.6), .24, .16, Rgb(92, 88, 78));
	sLeaf = Blend(Rgb(74, 122, 84), Rgb(136, 106, 60), afSick[iStage]);
	pcParts->Wire(SPoint(2.6, 4, 0), SPoint(2.6, 4, 5), Rgb(92, 110, 106), FK_Pole, 2);
	pcParts->ThinWire(SPoint(2.6, 4, 4.4), SPoint(4.1, 4, 4.4), Rgb(40, 46, 48));
	for (i = 0; i < aiLeaves[iStage]; i++)
	{
		q.x = 4 + cRandom.Uniform(-1.5, 1.5);
		q.y = 4 + cRandom.Uniform(-1.5, 1.5);
		q.z = 5.6 + cRandom.Uniform(0, 3.6);
		pcParts->ThinWire(SPoint(4.1, 4, 5 + i * .15), q, Rgb(84, 78, 68));
		AddClump(pcParts, q, cRandom.Uniform(.7, 1.05), sLeaf, .1, i, SPoint(4, 4, 6));
	}
	for (i = 0; (iStage == TS_Dead) && (i < 5); i++)
	{
		q.x = 4 + cRandom.Uniform(-1.6, 1.6);
		q.y = 4 + cRandom.Uniform(-1.6, 1.6);
		q.z = 6.4 + i * .5;
		pcParts->ThinWire(SPoint(4.1, 4, 5 + i * .5), q, Rgb(78, 72, 64));
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Its picture's TreeBuilder's.  There's a fine cell low and one high near each corner, for that to go as far as.
//
//////////////////////////////////////////////////////////////////////////
static void AddShrub(CSolids* pcParts, int32 iStage, int32 iSeed)
{
	const float64	afSick[] = {0, 0, .35, .9, 1};
	const int32		aiClumps[] = {12, 11, 8, 5, 0};
	CPythonRandom	cRandom;
	SPaint			sLeaf;
	SPoint			c;
	float64			a;
	float64			q;
	float64			w;
	int32			i;

	cRandom.Init((uint32)iSeed);
	sLeaf = Blend(Rgb(60, 104, 74), Rgb(124, 96, 58), afSick[iStage]);
	for (i = 0; i < aiClumps[iStage]; i++)
	{
		a = cRandom.Uniform(0, TREE_ROUND);
		q = cRandom.Uniform(.2, 2.3);
		w = cRandom.Uniform(.9, 1.5);
		c = SPoint(4 + cos(a) * q, 4 + sin(a) * q, w * .8 + cRandom.Uniform(0, 1.8));
		AddClump(pcParts, c, w, Times(sLeaf, cRandom.Uniform(.8, 1.2)), .04 + .06 * iStage, iSeed + i, SPoint(4, 4, .5));
	}
	for (i = 0; i < 4 + 3 * iStage; i++)
	{
		c.x = 4 + cRandom.Uniform(-2.4, 2.4);
		c.y = 4 + cRandom.Uniform(-2.4, 2.4);
		c.z = cRandom.Uniform(2, 4);
		pcParts->ThinWire(SPoint(4, 4, 0), c, Rgb(74, 68, 60));
	}
	if (iStage >= TS_Dying)
	{
		pcParts->Cylinder(2, 4, 4, .5, 0, .6, Rgb(74, 68, 60), FK_TreeTrunk);
	}
	for (i = 0; i < 4; i++)
	{
		c.x = (i % 2 == 0) ? 1 : 6;
		c.y = (i / 2 == 0) ? 1 : 6;
		pcParts->Room(c.x, c.y, 1, c.x + 1, c.y + 1, 2, FK_Leaves);
		pcParts->Room(c.x, c.y, 5, c.x + 1, c.y + 1, 6, FK_Leaves);
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What grows round the foot of a tree, in each of its four game cells: there's nothing of a prop in one with no fine cells.
//
//////////////////////////////////////////////////////////////////////////
static void AddUndergrowth(CSolids* pcParts, const char* szKind, int32 iStage)
{
	const SPaint	asColours[] = {Rgb(62, 98, 70), Rgb(62, 96, 68), Rgb(92, 96, 62), Rgb(104, 90, 60), Rgb(84, 78, 64)};
	CPythonRandom	cRandom;
	CChars			szSeed;
	SPoint			a;
	SPoint			b;
	int32			i;

	szSeed.Init(szKind);
	szSeed.Append(gaszTreeStages[iStage]);
	cRandom.Init(szSeed.Text());
	szSeed.Kill();
	for (i = 0; i < 16; i++)
	{
		a.x = ((i / 8 == 0) ? 4 : 12) + cRandom.Uniform(-1, 1);
		a.y = ((i / 4 % 2 == 0) ? 4 : 12) + cRandom.Uniform(-1, 1);
		a.z = 0;
		b.x = a.x + cRandom.Uniform(-.5, .5);
		b.y = a.y + cRandom.Uniform(-.5, .5);
		b.z = cRandom.Uniform(.7, 1.5);
		pcParts->Wire(a, b, Times(asColours[iStage], cRandom.Uniform(.7, 1.2)), FK_Weed);
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A fine cell high and one low at the outside of each of its game cells, for its picture to go as far as.
//
//////////////////////////////////////////////////////////////////////////
static void AddCrownRoom(CSolids* pcParts, const STreeKind* psKind, int32 iStage)
{
	float64	fOut;
	float64	x;
	float64	y;
	uint16	uiKind;
	int32	i;

	uiKind = (iStage >= TS_Dying) ? FK_TreeTrunk : FK_Leaves;
	fOut = floor(PyLesser(7, psKind->fWide));
	for (i = 0; i < 4; i++)
	{
		x = (i % 2 == 0) ? TREE_MIDDLE - fOut - 1 : TREE_MIDDLE + fOut;
		y = (i / 2 == 0) ? TREE_MIDDLE - fOut - 1 : TREE_MIDDLE + fOut;
		pcParts->Room(x, y, 5, x + 1, y + 1, 6, uiKind);
		pcParts->Room(x, y, 20, x + 1, y + 1, 21, uiKind);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void NameStage(CChars* pszDest, const char* szName, int32 iStage, int32 iWhich)
{
	pszDest->Init(szName);
	pszDest->Append(" ")->Append(gaszTreeStages[iStage]);
	if (iWhich != 1)
	{
		pszDest->Append(" ")->Append(iWhich);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CModel* AddNamed(CModels* pcModels, const char* szName, int32 iStage, int32 iWhich, int32 iWide)
{
	CModel*	pcModel;
	CChars	szFull;

	NameStage(&szFull, szName, iStage, iWhich);
	pcModel = pcModels->Add(szFull.Text(), iWide, iWide);
	szFull.Kill();
	return pcModel;
}


//////////////////////////////////////////////////////////////////////////
//
// A larger tree has the smallest one's shape, as it stands on as many game cells: its picture goes farther over what's round it.
//
//////////////////////////////////////////////////////////////////////////
static void AddLargeTree(CModels* pcModels, const STreeKind* psKind, int32 iStage, int32 iWhich)
{
	CModel*	pcModel;
	CChars	szSmallest;
	int32	iSeed;

	iSeed = (iWhich - 1) % psKind->iSeeds + 1;
	pcModel = AddNamed(pcModels, psKind->szName, iStage, iWhich, 2);
	AddTree(pcModel, psKind->szName, iStage, iSeed);
	AddUndergrowth(pcModel, psKind->szName, iStage);
	if ((iStage >= TS_Thin) || (strcmp(psKind->szName, "willow") == 0))
	{
		AddCrownRoom(pcModel, psKind, iStage);
	}
	if (iWhich != iSeed)
	{
		NameStage(&szSmallest, psKind->szName, iStage, iSeed);
		pcModel->TakeCellsOf(pcModels->Get(szSmallest.Text()));
		szSmallest.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddTreeModels(CModels* pcModels)
{
	const int32	aiSaplings[] = {TS_Well, TS_Thin, TS_Dead};
	size		ui;
	int32		iWhich;
	int32		iSeed;
	int32		i;

	for (ui = 0; ui < sizeof(gasTreeKinds) / sizeof(gasTreeKinds[0]); ui++)
	{
		for (iWhich = 1; iWhich <= gasTreeKinds[ui].iSeeds * TREE_SIZES; iWhich++)
		{
			for (i = 0; i < TS_NumStages; i++)
			{
				AddLargeTree(pcModels, &gasTreeKinds[ui], i, iWhich);
			}
		}
	}
	AddStump(pcModels->Add("tree stump"));
	for (i = 0; i < 3; i++)
	{
		AddSapling(AddNamed(pcModels, "sapling", aiSaplings[i], 1, 1), aiSaplings[i]);
	}
	for (iSeed = 0; iSeed < (int32)(sizeof(gaszShrubs) / sizeof(gaszShrubs[0])); iSeed++)
	{
		for (i = 0; i < TS_NumStages; i++)
		{
			AddShrub(AddNamed(pcModels, gaszShrubs[iSeed], i, 1, 1), i, iSeed + 1);
		}
	}
}

