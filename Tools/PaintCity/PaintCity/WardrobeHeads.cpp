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
#include "PythonMath.h"
#include "Wardrobe.h"


#define HEAD_ROUND		24		//Balls round a head.
#define HEAD_HALF		13		//And round half of one.
#define NUM_STYLES(as)	((int32)(sizeof(as) / sizeof(SGarment)))


//////////////////////////////////////////////////////////////////////////
//
// Where on a ring round a head a ball is.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetRound(int32 i)
{
	return i * FIGURE_PI / 12;
}


//////////////////////////////////////////////////////////////////////////
//
// The middle of the skull is at 0, facing x, and r is how big it is.
//
//////////////////////////////////////////////////////////////////////////
static float64 MakeSkull(CFigure* pcFigure, const SWearer* psWearer)
{
	float64	r;

	r = psWearer->psBuild->fHead;
	pcFigure->Limb(Vec(-.02, 0, -r * 1.5), Vec(0, 0, -.2), r * .50, r * .48, BT_Skin, BB_Neck);
	pcFigure->Ball(Vec(0, 0, 0), r * .94, BT_Skin, BB_Head);
	pcFigure->Ball(Vec(.09, 0, -r * .42), r * .74 * .80 / .8, BT_Skin, BB_Jaw);
	pcFigure->Ball(Vec(r * .93, 0, -r * .22), .10, BT_Skin, BB_Nose);
	return r;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 MakeHair(CFigure* pcFigure, const SWearer* psWearer, float64 fThick)
{
	float64	r;

	r = MakeSkull(pcFigure, psWearer);
	pcFigure->Ball(Vec(-.07, 0, .10), r + fThick, BT_Hair, BB_Hair);
	pcFigure->Ball(Vec(-.20, 0, -.12), r * .93, BT_Hair, BB_Hair);
	return r;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeShaved(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeSkull(pcFigure, psWearer);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeShortHair(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeHair(pcFigure, psWearer, .10);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTiedHair(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeHair(pcFigure, psWearer, .10);
	pcFigure->Ball(Vec(-.72, 0, .20), .27, BT_Hair, BB_Knot);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLongHair(CFigure* pcFigure, const SWearer* psWearer)
{
	const SSlab	asLocks[] = {{Vec(-.30, 0, -1.02), .52, .22}, {Vec(-.24, 0, -.5), .64, .30}, {Vec(-.14, 0, .05), .66, .40}};

	MakeHair(pcFigure, psWearer, .13);
	pcFigure->Slabs(asLocks, 3, BT_Hair, BB_Locks);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBob(CFigure* pcFigure, const SWearer* psWearer)
{
	const SSlab	asLocks[] = {{Vec(-.12, 0, -.50), .72, .28}, {Vec(-.10, 0, .0), .74, .40}};

	MakeHair(pcFigure, psWearer, .15);
	pcFigure->Slabs(asLocks, 2, BT_Hair, BB_Locks);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeMohawk(CFigure* pcFigure, const SWearer* psWearer)
{
	float64	r;
	float64	a;
	int32	i;

	r = MakeSkull(pcFigure, psWearer);
	for (i = 0; i < 9; i++)
	{
		a = PyRadians(-25 + i * 20);
		pcFigure->Ball(Vec(cos(a) * r * 1.12, 0, sin(a) * r * 1.18 + .10), .20, BT_Hair, BB_Crest, i / 8.0);
		pcFigure->Ball(Vec(cos(a) * r * .9, 0, sin(a) * r * .95 + .08), .18, BT_Hair, BB_Crest, i / 8.0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHood(CFigure* pcFigure, const SWearer* psWearer)
{
	const SSlab	asCape[] = {{Vec(-.08, 0, -1.05), .74, .34}, {Vec(-.06, 0, -.66), .60, .36}};
	float64		r;

	r = MakeSkull(pcFigure, psWearer);
	pcFigure->Ball(Vec(-.06, 0, .06), r + .20, BT_Cloth, BB_Hood);
	pcFigure->Ball(Vec(-.24, 0, -.24), r + .02, BT_Cloth, BB_Hood);
	pcFigure->Slabs(asCape, 2, BT_Cloth, BB_Cape);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 MakeBeanieOn(CFigure* pcFigure, const SWearer* psWearer)
{
	float64	r;

	r = MakeHair(pcFigure, psWearer, .05);
	pcFigure->Ball(Vec(-.03, 0, .17), r + .10, BT_Cloth, BB_Crown);
	return r;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBeanie(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeBeanieOn(pcFigure, psWearer);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCap(CFigure* pcFigure, const SWearer* psWearer)
{
	float64	r;

	r = MakeBeanieOn(pcFigure, psWearer);
	const SSlab	asPeak[] = {{Vec(r + .12, 0, .16), .40, .10}, {Vec(r + .34, 0, .10), .34, .08}};
	pcFigure->Slabs(asPeak, 2, BT_Trim, BB_Peak);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSchoolCap(CFigure* pcFigure, const SWearer* psWearer)
{
	float64	r;

	r = MakeHair(pcFigure, psWearer, .10);
	const SSlab	asPeak[] = {{Vec(r + .10, 0, .20), .30, .08}, {Vec(r + .24, 0, .16), .26, .07}};
	pcFigure->Ball(Vec(-.03, 0, .20), r + .06, BT_Cloth, BB_Crown);
	pcFigure->Slabs(asPeak, 2, BT_Cloth, BB_Peak);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 MakeHelmetOn(CFigure* pcFigure, const SWearer* psWearer)
{
	float64	r;
	float64	a;
	int32	i;

	r = MakeHair(pcFigure, psWearer, .02);
	pcFigure->Ball(Vec(-.02, 0, .16), r + .18, BT_Cloth, BB_Crown);
	for (i = 0; i < HEAD_ROUND; i++)
	{
		a = GetRound(i);
		pcFigure->Ball(Vec(cos(a) * (r + .20), sin(a) * (r + .20), .12), .10, BT_Cloth, BB_Brim);
	}
	return r;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHelmet(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeHelmetOn(pcFigure, psWearer);
	pcFigure->Limb(Vec(.5, 0, .72), Vec(-.6, 0, .72), .12, .12, BT_Trim, BB_Ridge);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLampHelmet(CFigure* pcFigure, const SWearer* psWearer)
{
	float64	r;

	r = MakeHelmetOn(pcFigure, psWearer);
	pcFigure->Ball(Vec(r + .16, .06, .40), .20, BT_Light, BB_Lamp);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeGasMask(CFigure* pcFigure, const SWearer* psWearer)
{
	float64	r;

	r = MakeHair(pcFigure, psWearer, .10);
	pcFigure->Ball(Vec(.14, 0, -.20), r * .86, BT_Dark, BB_Mask);
	pcFigure->Limb(Vec(r * .9, 0, -.34), Vec(r + .22, .10, -.46), .22, .20, BT_Metal, BB_Canister);
	pcFigure->Ball(Vec(r * .80, -.24, .04), .17, BT_Light, BB_Lens);
	pcFigure->Ball(Vec(r * .80, .24, .04), .17, BT_Light, BB_Lens);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWrap(CFigure* pcFigure, const SWearer* psWearer)
{
	const SSlab	asScarf[] = {{Vec(-.05, 0, -.92), .66, .32}, {Vec(-.02, 0, -.62), .56, .36}};
	float64		r;

	r = MakeSkull(pcFigure, psWearer);
	pcFigure->Ball(Vec(-.04, 0, .10), r + .14, BT_Cloth, BB_Wrap);
	pcFigure->Ball(Vec(.02, 0, -.40), r * .92, BT_Cloth, BB_Scarf);
	pcFigure->Slabs(asScarf, 2, BT_Cloth, BB_Scarf);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeVisor(CFigure* pcFigure, const SWearer* psWearer)
{
	float64	r;
	float64	a;
	int32	i;

	r = MakeHair(pcFigure, psWearer, .10);
	for (i = 0; i < HEAD_HALF; i++)
	{
		a = PyRadians(-66 + i * 11);
		pcFigure->Ball(Vec(cos(a) * r * .98, sin(a) * r * .98, .02), .13, BT_Light, BB_Visor);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeGoggles(CFigure* pcFigure, const SWearer* psWearer)
{
	float64	r;
	float64	a;
	int32	i;

	r = MakeHair(pcFigure, psWearer, .10);
	pcFigure->Ball(Vec(r * .82, -.25, .40), .19, BT_Light, BB_Lens);
	pcFigure->Ball(Vec(r * .82, .25, .40), .19, BT_Light, BB_Lens);
	for (i = 0; i < HEAD_ROUND; i++)
	{
		a = GetRound(i);
		pcFigure->Ball(Vec(cos(a) * (r + .06), sin(a) * (r + .06), .32), .08, BT_Dark, BB_Strap);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHeadset(CFigure* pcFigure, const SWearer* psWearer)
{
	float64	r;
	float64	a;
	int32	i;

	r = MakeHair(pcFigure, psWearer, .10);
	pcFigure->Ball(Vec(-.02, -1 * (r + .06), -.04), .22, BT_Metal, BB_Cup);
	pcFigure->Ball(Vec(-.02, r + .06, -.04), .22, BT_Metal, BB_Cup);
	for (i = 0; i < HEAD_HALF; i++)
	{
		a = PyRadians(i * 15);
		pcFigure->Ball(Vec(0, cos(a) * (r + .14), sin(a) * (r + .14)), .08, BT_Dark, BB_Band);
	}
	pcFigure->Limb(Vec(.05, r + .02, -.20), Vec(r * .95, r * .42, -.42), .06, .07, BT_Dark, BB_Microphone);
}


//////////////////////////////////////////////////////////////////////////
//
// Eyes, and the shadow round them.
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkFace(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	float64	r;
	float64	fUp;
	float64	fAcross;

	r = psWearer->psBuild->fHead;
	if (((psPoint->uiBone == BB_Head) || (psPoint->uiBone == BB_Jaw)) && (psPoint->n.x > .3))
	{
		fUp = psPoint->p.z / r;
		fAcross = fabs(psPoint->p.y) / r;
		if ((-.20 < fUp) && (fUp < .06) && (.22 < fAcross) && (fAcross < .58))
		{
			return BT_Dark;
		}
	}
	return BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkLampHelmet(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if ((psPoint->uiBone == BB_Crown) && (fabs(psPoint->p.y) < .10) && (psPoint->n.z > .1))
	{
		return BT_Trim;
	}
	return MarkFace(psWearer, psPoint);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkBeanie(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if ((psPoint->uiBone == BB_Crown) && (psPoint->p.z < .16))
	{
		return BT_Trim;
	}
	return MarkFace(psWearer, psPoint);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkWrap(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if ((psPoint->uiBone == BB_Wrap) && (fabs(PyMod(psPoint->p.z * 3 + psPoint->p.y, .9)) < .16))
	{
		return BT_Trim;
	}
	return MarkFace(psWearer, psPoint);
}


//////////////////////////////////////////////////////////////////////////
//
// Hair and hoods are open over the face.
//
//////////////////////////////////////////////////////////////////////////
static bool KeepHead(const SWearer* psWearer, uint16 uiBone, const SFloat64Vec3& p)
{
	float64	r;
	float64	fForehead;

	r = psWearer->psBuild->fHead;
	fForehead = (p.x > .5 * r) ? .25 * r : 0;
	switch (uiBone)
	{
	case BB_Hair:	return !((p.x > -.10 * r) && (p.z < .38 * r + fForehead) && (fabs(p.y) < 1.02 * r));
	case BB_Hood:	return !((p.x > .12 * r) && (p.z < .55 * r + fForehead) && (fabs(p.y) < .84 * r));
	case BB_Crown:	return p.z > .10 * r;
	case BB_Wrap:	return !((p.x > .1 * r) && (p.z < .34 * r) && (p.z > -.30 * r));
	default:		return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Closed all round, with a slit across the front that's lit.
//
//////////////////////////////////////////////////////////////////////////
static void MakeEnforcerHelmet(CFigure* pcFigure, const SWearer* psWearer)
{
	float64	r;
	float64	a;
	int32	i;

	r = MakeHelmetOn(pcFigure, psWearer);
	pcFigure->Ball(Vec(.04, 0, -.22), r + .10, BT_Cloth, BB_Mask);
	pcFigure->Limb(Vec(.5, 0, .74), Vec(-.6, 0, .74), .14, .14, BT_Dark, BB_Ridge);
	for (i = 0; i < HEAD_ROUND; i++)
	{
		a = GetRound(i);
		if (cos(a) > .4)
		{
			pcFigure->Ball(Vec(cos(a) * (r + .13), sin(a) * (r + .13), -.02), .10, BT_Light, BB_Lens);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A flat top that's wider than the head, a band under it with a badge, and a short dark peak.
//
//////////////////////////////////////////////////////////////////////////
static void MakePeakedCap(CFigure* pcFigure, const SWearer* psWearer)
{
	float64	r;
	float64	a;
	int32	i;

	r = MakeHair(pcFigure, psWearer, .02);
	const SSlab	asPeak[] = {{Vec(r + .04, 0, .34), .36, .08}, {Vec(r + .20, 0, .28), .28, .06}};
	pcFigure->Ball(Vec(0, 0, .36), r - .08, BT_Cloth, BB_Crown);
	for (i = 0; i < HEAD_ROUND; i++)
	{
		a = GetRound(i);
		pcFigure->Ball(Vec(cos(a) * (r + .08), sin(a) * (r + .08), .66 + cos(a) * .06), .14, BT_Cloth, BB_Crown);
		pcFigure->Ball(Vec(cos(a) * (r - .04), sin(a) * (r - .04), .42), .11, BT_Dark, BB_Band);
		pcFigure->Ball(Vec(cos(a) * r * .6, sin(a) * r * .6, .72 + cos(a) * .04), .15, BT_Cloth, BB_Crown);
	}
	pcFigure->Slabs(asPeak, 2, BT_Dark, BB_Peak);
	pcFigure->Ball(Vec(r + .12, 0, .54), .10, BT_Metal, BB_Ridge);
}


static const SGarment	gasHeads[] =
{
	{"short hair", MakeShortHair, MarkFace, BT_None, KeepHead},
	{"long hair", MakeLongHair, MarkFace, BT_None, KeepHead},
	{"bob", MakeBob, MarkFace, BT_None, KeepHead},
	{"tied hair", MakeTiedHair, MarkFace, BT_None, KeepHead},
	{"shaved", MakeShaved, MarkFace, BT_None, KeepHead},
	{"mohawk", MakeMohawk, MarkFace, BT_None, KeepHead},
	{"hood", MakeHood, MarkFace, BT_None, KeepHead},
	{"cap", MakeCap, MarkFace, BT_None, KeepHead},
	{"beanie", MakeBeanie, MarkBeanie, BT_None, KeepHead},
	{"visor", MakeVisor, NULL, BT_None, KeepHead},
	{"goggles", MakeGoggles, MarkFace, BT_None, KeepHead},
	{"headset", MakeHeadset, MarkFace, BT_None, KeepHead},
	{"gas mask", MakeGasMask, NULL, BT_None, KeepHead},
	{"helmet", MakeHelmet, MarkFace, BT_None, KeepHead},
	{"lamp helmet", MakeLampHelmet, MarkLampHelmet, BT_None, KeepHead},
	{"wrap", MakeWrap, MarkWrap, BT_None, KeepHead},
	{"school cap", MakeSchoolCap, MarkFace, BT_None, KeepHead},
	{"peaked cap", MakePeakedCap, MarkFace, BT_None, KeepHead},
	{"enforcer helmet", MakeEnforcerHelmet, NULL, BT_None, KeepHead},
};


const SWardrobe	gsHeads = {"Head", gasHeads, NUM_STYLES(gasHeads), NUM_STYLES(gasHeads)};

