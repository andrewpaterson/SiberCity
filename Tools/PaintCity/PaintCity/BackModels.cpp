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
#include "Models.h"
#include "PythonMath.h"


#define BACK_LINE		.24		//In fine cells: about a pixel.
#define BACK_CORNERS	8
#define BACK_MOST		4
#define BATTENS_APART	5
#define SHEETING_RIB	.9


enum EBack
{
	BK_Cabinet,		//Two pressed panels, one over the other.
	BK_Machine,		//A panel over a grille, a plate and a cable.
	BK_Set,			//What's electric: slots, sockets and a cable.
	BK_Padded,		//Cloth with seams.
	BK_Board,		//A frame, with battens over what's stretched on it.
	BK_Sheeting,	//Ribbed metal with rails across it.
};


struct SPropBack
{
	const char*	szName;
	EBack		eBack;
	int32		iBoxes;		//How many of its solids have one, the largest first: BACK_MOST at most.
	bool		bLit;		//Of its lit ones too, which nothing's painted over.
};


//Those that would be as plain as a box from behind.
static const SPropBack	gasBacks[] =
{
	{"filing cabinets", BK_Cabinet, 1}, {"wardrobe", BK_Cabinet, 1}, {"wardrobe 2", BK_Cabinet, 1}, {"wardrobe 3", BK_Cabinet, 1}, {"bookshelf", BK_Cabinet, 1},
	{"archive boxes", BK_Cabinet, 1}, {"evidence cage", BK_Cabinet, 3}, {"parts bins", BK_Cabinet, 1}, {"parts drawers", BK_Cabinet, 1}, {"pigeonholes", BK_Cabinet, 1},
	{"drinks cabinet", BK_Cabinet, 1}, {"sideboard", BK_Cabinet, 1}, {"riot rack", BK_Cabinet, 1}, {"safe", BK_Cabinet, 1}, {"instrument cabinet", BK_Cabinet, 1},
	{"card index", BK_Cabinet, 2}, {"letterboxes", BK_Cabinet, 1}, {"magazine rack", BK_Cabinet, 1}, {"fuse cabinet", BK_Cabinet, 1}, {"shoe rack", BK_Cabinet, 1},
	{"speaker stack", BK_Cabinet, 3}, {"kitchen counter", BK_Cabinet, 1}, {"kitchenette", BK_Cabinet, 1},
	{"drinks fridge", BK_Machine, 1}, {"vending machine", BK_Machine, 1}, {"vending machine 2", BK_Machine, 1}, {"vending machine 3", BK_Machine, 1}, {"fridge", BK_Machine, 1},
	{"fridge 2", BK_Machine, 1}, {"fridge 3", BK_Machine, 1}, {"small fridge", BK_Machine, 1}, {"coin washers", BK_Machine, 1}, {"soap machine", BK_Machine, 1},
	{"fuel pump", BK_Machine, 1}, {"jukebox", BK_Machine, 1}, {"chiller", BK_Machine, 1}, {"switchgear", BK_Machine, 1}, {"junction box", BK_Machine, 1}, {"water cooler", BK_Machine, 1},
	{"photocopier", BK_Machine, 1}, {"dehumidifier", BK_Machine, 1}, {"line printer", BK_Machine, 1}, {"time clock", BK_Machine, 1}, {"cold cabinet", BK_Machine, 1},
	{"disk drives", BK_Machine, 1}, {"switch rack", BK_Machine, 1}, {"stamping press", BK_Machine, 1}, {"orchid case", BK_Machine, 1}, {"orchid case", BK_Cabinet, 1, true},
	{"television", BK_Set, 1}, {"television 2", BK_Set, 1}, {"television 3", BK_Set, 1}, {"big television", BK_Set, 1}, {"television crate", BK_Set, 1}, {"dead sets", BK_Set, 4},
	{"stacked sets", BK_Set, 4}, {"shelf of sets", BK_Set, 1}, {"wall of screens", BK_Set, 1}, {"home terminal", BK_Set, 2}, {"home computer", BK_Set, 2}, {"pool terminal", BK_Set, 1},
	{"reel recorder", BK_Set, 1}, {"control desk", BK_Set, 1}, {"radio console", BK_Set, 1}, {"switchboard", BK_Set, 1}, {"ham radio", BK_Set, 1}, {"caretaker monitors", BK_Set, 3},
	{"supervisor console", BK_Set, 1}, {"microfiche reader", BK_Set, 1}, {"oscilloscope", BK_Set, 1}, {"patient monitor", BK_Set, 1}, {"card reader", BK_Set, 1}, {"hi fi", BK_Set, 1},
	{"radio", BK_Set, 1}, {"news ticker", BK_Set, 1}, {"synthesiser", BK_Set, 1}, {"teletype", BK_Set, 1}, {"screened desk", BK_Set, 1}, {"study desk 2", BK_Set, 1},
	{"game cabinet", BK_Set, 1}, {"employment counter", BK_Set, 1},
	{"broken television", BK_Set, 1}, {"broken television 2", BK_Set, 1}, {"broken television 3", BK_Set, 1}, {"broken big television", BK_Set, 1},
	{"broken television crate", BK_Set, 1}, {"broken stamping press", BK_Machine, 1},
	{"sofa", BK_Padded, 1}, {"sofa 2", BK_Padded, 1}, {"sofa 3", BK_Padded, 1}, {"armchair", BK_Padded, 1}, {"armchair 2", BK_Padded, 1}, {"armchair 3", BK_Padded, 1},
	{"big painting", BK_Board, 1}, {"moss picture", BK_Board, 1}, {"life ring", BK_Board, 1}, {"candle rack", BK_Board, 1}, {"dressing table", BK_Board, 1},
	{"karaoke screen", BK_Board, 1}, {"wanted screen", BK_Board, 1}, {"lesson screen", BK_Board, 1}, {"menu board", BK_Board, 1}, {"map stand", BK_Board, 1, true},
	{"sandwich board", BK_Board, 2}, {"key board", BK_Board, 1}, {"job board", BK_Board, 1}, {"big billboard", BK_Board, 1},
	{"lockers", BK_Cabinet, 1}, {"cupboard", BK_Cabinet, 1}, {"medicine drawers", BK_Cabinet, 1}, {"tape rack", BK_Cabinet, 1}, {"rolling shelves", BK_Cabinet, 3},
	{"relay cabinet", BK_Cabinet, 1}, {"drinks bar", BK_Cabinet, 1},
	{"coin dryers", BK_Machine, 1}, {"cash machine", BK_Machine, 1}, {"control cabinet", BK_Machine, 1}, {"change machine", BK_Machine, 1}, {"one armed bandit", BK_Machine, 1}, {"washing machine", BK_Machine, 1},
	{"street fan", BK_Machine, 1}, {"body scanner", BK_Machine, 1},
	{"noodle bar", BK_Sheeting, 1}, {"fish stall", BK_Sheeting, 1}, {"food stall", BK_Sheeting, 1}, {"dumpling bar", BK_Sheeting, 1}, {"tarp shelter", BK_Sheeting, 1},
	{"roof cooler row", BK_Machine, 2}, {"computer cabinet", BK_Machine, 1}, {"sleeping pods", BK_Machine, 1}, {"cooker", BK_Machine, 1}, {"furnace", BK_Machine, 1},
	{"kitchen sink", BK_Cabinet, 1}, {"kitchen island", BK_Cabinet, 1}, {"charge desk", BK_Cabinet, 1},
	{"science bench", BK_Cabinet, 1}, {"fish tank", BK_Cabinet, 1}, {"notice board", BK_Board, 1}, {"floor board", BK_Board, 1}, {"parts stall", BK_Sheeting, 1},
};


//Where on a back something is: how far along it and up it, and how wide and high the back is.
struct SBackPlace
{
	float64	u;
	float64	v;
	float64	fWide;
	float64	fHigh;
};


//////////////////////////////////////////////////////////////////////////
//
// How light a pressed panel makes it there: dark along its top and one side, and lit along the others.
//
//////////////////////////////////////////////////////////////////////////
static float64 PressedPanel(const SBackPlace& s, float64 u0, float64 v0, float64 u1, float64 v1)
{
	if ((s.u < u0) || (s.u > u1) || (s.v < v0) || (s.v > v1))
	{
		return 1;
	}
	if ((s.v > v1 - BACK_LINE) || (s.u < u0 + BACK_LINE))
	{
		return .55;
	}
	if ((s.v < v0 + BACK_LINE) || (s.u > u1 - BACK_LINE))
	{
		return 1.4;
	}
	return .88;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsIn(const SBackPlace& s, float64 u0, float64 v0, float64 u1, float64 v1) { return (s.u >= u0) && (s.u < u1) && (s.v >= v0) && (s.v < v1); }


//////////////////////////////////////////////////////////////////////////
//
// One in each corner.
//
//////////////////////////////////////////////////////////////////////////
static bool IsScrew(const SBackPlace& s) { return (fabs(PyLesser(s.u, s.fWide - s.u) - .3) < BACK_LINE / 2) && (fabs(PyLesser(s.v, s.fHigh - s.v) - .35) < BACK_LINE / 2); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintCabinet(const SBackPlace& s, const SPaint& sPaint)
{
	float64	fMiddle;

	if (IsScrew(s))
	{
		return Times(sPaint, 1.7);
	}
	fMiddle = s.fHigh * .52;
	return Times(sPaint, PressedPanel(s, .6, .6, s.fWide - .6, fMiddle - .25) * PressedPanel(s, .6, fMiddle + .25, s.fWide - .6, s.fHigh - .6));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintMachine(const SBackPlace& s, const SPaint& sPaint)
{
	float64	fGrille;
	float64	fSocket;
	float64	fPlate;

	if (IsScrew(s))
	{
		return Times(sPaint, 1.7);
	}
	fGrille = s.fHigh * .36;
	fSocket = s.fHigh * .15;
	fPlate = s.fHigh * .74;
	if (IsIn(s, s.fWide - 1.1, 0, s.fWide - 1.1 + BACK_LINE, fSocket))
	{
		return Rgb(16, 20, 24);
	}
	if (IsIn(s, s.fWide - 1.5, fSocket, s.fWide - .7, fSocket + .6))
	{
		return Rgb(34, 40, 44);
	}
	if (IsIn(s, .9, fPlate, 2, fPlate + .7))
	{
		return Rgb(168, 170, 156);
	}
	if (IsIn(s, .7, .6, s.fWide - 1.5, fGrille))
	{
		return Times(sPaint, (PyMod(s.v - .6, .62) < .32) ? .4 : 1.15);
	}
	return Times(sPaint, PressedPanel(s, .6, fGrille + .4, s.fWide - .5, s.fHigh - .6));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintSet(const SBackPlace& s, const SPaint& sPaint)
{
	float64	fSockets;

	fSockets = s.fHigh * .24;
	if (IsIn(s, s.fWide * .72, 0, s.fWide * .72 + BACK_LINE, fSockets))
	{
		return Rgb(14, 18, 22);
	}
	if (IsIn(s, s.fWide * .18, fSockets, s.fWide * .82, fSockets + .5))
	{
		return (PyMod(s.u - s.fWide * .18, .8) < .4) ? Rgb(20, 24, 28) : Rgb(150, 150, 136);
	}
	if (IsIn(s, s.fWide * .16, s.fHigh * .5, s.fWide * .84, s.fHigh * .86) && (fabs(s.u - s.fWide * .5) > .2))
	{
		return Times(sPaint, (PyMod(s.v, .56) < .28) ? .42 : 1.25);
	}
	return Times(sPaint, PressedPanel(s, .3, .3, s.fWide - .3, s.fHigh - .3));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintPadded(const SBackPlace& s, const SPaint& sPaint)
{
	float64	fSeam;
	float64	f;

	if (s.v > s.fHigh - BACK_LINE)
	{
		return Times(sPaint, 1.35);
	}
	if (fabs(s.v - .8) < BACK_LINE / 2)
	{
		return Times(sPaint, .6);
	}
	fSeam = s.fWide / PyGreater(2, floor(s.fWide / 2 + .5));
	f = PyMod(s.u, fSeam);
	if ((s.v < .8) || (s.u < BACK_LINE) || (f > BACK_LINE * 2.2))
	{
		return sPaint;
	}
	return Times(sPaint, (f < BACK_LINE) ? .62 : 1.22);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintBoard(const SBackPlace& s)
{
	float64	fEdge;
	float64	fBatten;
	float64	fBetween;

	fEdge = PyLesser(PyLesser(s.u, s.fWide - s.u), PyLesser(s.v, s.fHigh - s.v));
	fBetween = s.fWide / PyGreater(2, floor(s.fWide / BATTENS_APART + .5));
	fBatten = fabs(PyMod(s.u + fBetween * .5, fBetween) - fBetween * .5);
	if ((fEdge < .5) || (fBatten < .25))
	{
		return Rgb(84, 98, 104);
	}
	if ((fEdge < .5 + BACK_LINE) || (fBatten < .25 + BACK_LINE))
	{
		return Rgb(26, 34, 40);
	}
	return Rgb(58, 68, 74);
}


//////////////////////////////////////////////////////////////////////////
//
// Darker towards the ground, where it's splashed.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintSheeting(const SBackPlace& s, const SPaint& sPaint)
{
	float64	fRail;
	float64	fRib;
	float64	fLight;

	fRail = PyLesser(fabs(s.v - s.fHigh * .3), fabs(s.v - s.fHigh * .72));
	if (fRail < .3)
	{
		return Times(sPaint, (PyMod(s.u, SHEETING_RIB * 2) < BACK_LINE) ? 2.4 : 1.75);
	}
	if (fRail < .3 + BACK_LINE)
	{
		return Times(sPaint, .6);
	}
	fRib = PyMod(s.u, SHEETING_RIB);
	fLight = (fRib < BACK_LINE) ? .7 : ((fRib < BACK_LINE * 2) ? 1.55 : 1.25);
	return Times(sPaint, (s.v < 1) ? fLight * .75 : fLight);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintBack(EBack eBack, const SBackPlace& s, const SPaint& sPaint)
{
	switch (eBack)
	{
	case BK_Cabinet:
		return PaintCabinet(s, sPaint);
	case BK_Machine:
		return PaintMachine(s, sPaint);
	case BK_Set:
		return PaintSet(s, sPaint);
	case BK_Padded:
		return PaintPadded(s, sPaint);
	case BK_Sheeting:
		return PaintSheeting(s, sPaint);
	default:
		return PaintBoard(s);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where its side to the north starts, and how wide and high that is.
//
//////////////////////////////////////////////////////////////////////////
static SBackPlace FindBack(CSolid* pcSolid)
{
	SFloat64Vec3	asCorners[BACK_CORNERS];
	SBackPlace		sBack;
	float64			fRight;
	float64			fTop;
	int32			i;

	pcSolid->GetCorners(asCorners);
	sBack.u = asCorners[0].x;
	sBack.v = asCorners[0].z;
	fRight = sBack.u;
	fTop = sBack.v;
	for (i = 1; i < BACK_CORNERS; i++)
	{
		sBack.u = PyLesser(sBack.u, asCorners[i].x);
		sBack.v = PyLesser(sBack.v, asCorners[i].z);
		fRight = PyGreater(fRight, asCorners[i].x);
		fTop = PyGreater(fTop, asCorners[i].z);
	}
	sBack.fWide = fRight - sBack.u;
	sBack.fHigh = fTop - sBack.v;
	return sBack;
}


//////////////////////////////////////////////////////////////////////////
//
// Its side to the north is painted over, and the rest of it is as it was.
//
//////////////////////////////////////////////////////////////////////////
static void PutBack(CSolid* pcSolid, EBack eBack)
{
	CPaint		cWas;
	SBackPlace	sBack;

	sBack = FindBack(pcSolid);
	cWas = pcSolid->mcPaint;
	pcSolid->mcPaint = CPaint([=](const SFloat64Vec3& p, const SFloat64Vec3& n)
	{
		SBackPlace	sPlace;
		SPaint		sPaint;

		sPaint = cWas.Get(p, n);
		if ((n.y > -.7) || sPaint.bOpen)
		{
			return sPaint;
		}
		sPlace = sBack;
		sPlace.u = p.x - sBack.u;
		sPlace.v = p.z - sBack.v;
		return PaintBack(eBack, sPlace, sPaint);
	});
}


//////////////////////////////////////////////////////////////////////////
//
// How much there is of a solid's side to the north, or 0 if it can't have a back put on it.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetBackSize(CSolid* pcSolid, bool bLit)
{
	SBackPlace	sBack;

	if (pcSolid->IsWire() || (pcSolid->mbKeep && !bLit) || pcSolid->mbTurned)
	{
		return 0;
	}
	sBack = FindBack(pcSolid);
	return ((sBack.fWide > 1) && (sBack.fHigh > 1)) ? sBack.fWide * sBack.fHigh : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The largest that hasn't had one. NULL if there's none left.
//
//////////////////////////////////////////////////////////////////////////
static CSolid* FindLargest(CModel* pcModel, bool bLit, CSolid** apcDone, int32 iDone)
{
	CSolid*	pcSolid;
	CSolid*	pcLargest;
	float64	fLargest;
	int32	i;
	size	ui;

	pcLargest = NULL;
	fLargest = 0;
	for (ui = 0; ui < pcModel->NumSolids(); ui++)
	{
		pcSolid = pcModel->GetSolid(ui);
		for (i = 0; (i < iDone) && (apcDone[i] != pcSolid); i++)
		{
		}
		if ((i == iDone) && (GetBackSize(pcSolid, bLit) > fLargest))
		{
			fLargest = GetBackSize(pcSolid, bLit);
			pcLargest = pcSolid;
		}
	}
	return pcLargest;
}


//////////////////////////////////////////////////////////////////////////
//
// They're seen in the two turns that are from behind.
//
//////////////////////////////////////////////////////////////////////////
void AddBacks(CModels* pcModels)
{
	CSolid*	apcDone[BACK_MOST];
	CModel*	pcModel;
	int32	i;
	size	ui;

	for (ui = 0; ui < sizeof(gasBacks) / sizeof(SPropBack); ui++)
	{
		pcModel = pcModels->Get(gasBacks[ui].szName);
		for (i = 0; (pcModel != NULL) && (i < gasBacks[ui].iBoxes); i++)
		{
			apcDone[i] = FindLargest(pcModel, gasBacks[ui].bLit, apcDone, i);
			if (apcDone[i] == NULL)
			{
				break;
			}
			PutBack(apcDone[i], gasBacks[ui].eBack);
		}
	}
}

