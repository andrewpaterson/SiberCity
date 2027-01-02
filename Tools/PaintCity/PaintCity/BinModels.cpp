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
#include "SiberCityLib/FineKind.h"
#include "ModelParts.h"
#include "Models.h"


static const SPaint	gsWrapPaper = {196, 190, 166, false};
static const SPaint	gsWrapCarton = {158, 118, 74, false};
static const SPaint	gsWrapRed = {172, 66, 56, false};
static const SPaint	gsWrapSilver = {150, 164, 168, false};
static const SPaint	gsOldBin = {40, 52, 58, false};


//////////////////////////////////////////////////////////////////////////
//
// What's been thrown away and stands up out of a bin whose rim is so high, or lies on its lid.
//
//////////////////////////////////////////////////////////////////////////
static void AddHeap(CModel* pcModel, float64 x, float64 y, float64 z, float64 fWide)
{
	pcModel->Ball(SPoint(x, y, z), fWide, gsBag)->LeaveUnpainted();
	pcModel->Ball(SPoint(x - fWide * .5, y + fWide * .4, z + fWide * .4), fWide * .5, gsWrapPaper)->LeaveUnpainted();
	pcModel->Ball(SPoint(x + fWide * .6, y - fWide * .2, z + fWide * .5), fWide * .4, gsWrapRed)->LeaveUnpainted();
	pcModel->Box(x - fWide * .3, y - fWide * .5, z + fWide * .5, x + fWide * .5, y + fWide * .2, z + fWide * 1.3, gsWrapCarton)->LeaveUnpainted();
	pcModel->Cylinder(2, x + fWide * .5, y + fWide * .6, fWide * .2, z + fWide * .2, z + fWide * .9, gsWrapSilver)->LeaveUnpainted();
}


//////////////////////////////////////////////////////////////////////////
//
// The first street bin, which has no other model.
//
//////////////////////////////////////////////////////////////////////////
static void MakeFullBin(CModels* pcModels)
{
	CModel*	pcModel;

	pcModel = pcModels->Add("full bin");
	pcModel->Cylinder(2, 4, 3, 1.3, 0, 3.8, [](const SPoint& p, const SPoint& n) { return (PyMod(atan2(p.y - 3, p.x - 4), .5) < .2) ? Times(gsOldBin, .55) : gsOldBin; }, FK_Bin);
	pcModel->Cylinder(2, 4, 3, 1.4, 3.7, 4, Times(gsOldBin, 1.4), FK_Bin);
	AddHeap(pcModel, 4, 3, 4, .95);
}


//////////////////////////////////////////////////////////////////////////
//
// Those in the streets and the parks when they want emptying.  They look as when they're empty but for that, and take up the same room.
//
//////////////////////////////////////////////////////////////////////////
void AddFullBinModels(CModels* pcModels)
{
	CModel*	pcModel;

	MakeFullBin(pcModels);

	MakeBin2(pcModels, "full bin 2");
	pcModel = pcModels->Get("full bin 2");
	pcModel->TakeCellsOf(pcModels->Get("bin 2"));
	AddBag(pcModel, 4.9, 4.2, .55);
	AddHeap(pcModel, 3.4, 4.3, .3, .5);

	MakeBin3(pcModels, "full bin 3");
	pcModel = pcModels->Get("full bin 3");
	pcModel->TakeCellsOf(pcModels->Get("bin 3"));
	AddHeap(pcModel, 4.4, 2.9, 4.9, .8);
	AddBag(pcModel, 3.3, 4.5, .6);

	MakeParkBin(pcModels, "full park bin");
	pcModel = pcModels->Get("full park bin");
	pcModel->TakeCellsOf(pcModels->Get("park bin"));
	AddHeap(pcModel, 4, 4, 4, .95);

	MakeStreetBins(pcModels, "full street bins");
	pcModel = pcModels->Get("full street bins");
	pcModel->TakeCellsOf(pcModels->Get("street bins"));
	AddHeap(pcModel, 1.6, 1.7, 5.6, 1);
	AddHeap(pcModel, 5.2, 1.8, 5.5, .8);
	AddBag(pcModel, 1.4, 4.3, 1);
	AddBag(pcModel, 5.4, 4.4, .9, Rgb(44, 48, 46));
}


//////////////////////////////////////////////////////////////////////////
//
// The one in a home's kitchen.
//
//////////////////////////////////////////////////////////////////////////
void AddFullRoomBin(CModels* pcModels)
{
	CModel*	pcModel;

	MakeRubbishBin(pcModels, "full rubbish bin");
	pcModel = pcModels->Get("full rubbish bin");
	pcModel->TakeCellsOf(pcModels->Get("rubbish bin"));
	AddHeap(pcModel, 1, 1, 3.3, .7);
}

