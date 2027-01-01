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
#include <stdlib.h>
#include <string.h>
#include "SiberCityLib/CityNumbers.h"
#include "PythonMath.h"
#include "Model.h"


#define VIEW_X				5.0		//Pixels to a fine cell: across, and down for one going back.
#define VIEW_Y				2.5
#define VIEW_Z				6.0
#define VIEW_MARGIN			14
#define VIEW_MARGIN_HIGH	6
#define NOTHING_NEAR		-1e9
#define WIRE_NEARER			.12		//A wire this much behind what it runs along still shows.
#define CELL_SAMPLES		27		//Points looked at in each fine cell, and how many have to be in something.
#define CELL_FILLED			9
#define CELL_KINDS			8		//The most kinds that are ever in one.
#define PI_64				3.141592653589793


static const char* const	gaszPartNames[] = {"one", "two", "three", "four", "five", "six"};


//How much of a fine cell each kind has.
struct SCellKinds
{
	int32	iKinds;
	uint16	auiKind[CELL_KINDS];
	int32	aiFilled[CELL_KINDS];
	int32	aiFirst[CELL_KINDS];		//The first point that's in it, and which solid that was.
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModelView::Init(int32 iLeft, int32 iTop, int32 iRight, int32 iBottom)
{
	SViewPixel*	psPixel;
	size		ui;

	miLeft = iLeft;
	miTop = iTop;
	miWidth = iRight - iLeft;
	miHeight = iBottom - iTop;
	masPixels.Init();
	masPixels.Resize((size)miWidth * miHeight);
	for (ui = 0; ui < masPixels.NumElements(); ui++)
	{
		psPixel = masPixels.Get(ui);
		psPixel->bSeen = false;
		psPixel->bKeep = false;
		psPixel->bUnpainted = false;
		psPixel->bPlainEdge = false;
		psPixel->bWire = false;
		psPixel->bStays = false;
		psPixel->bTurned = false;
		psPixel->uiPart = 0;
		psPixel->sColour = Open();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModelView::Kill(void)
{
	masPixels.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Rows are moved up over what goes, so none's written over before it's moved.
//
//////////////////////////////////////////////////////////////////////////
void CModelView::Crop(void)
{
	int32	iLeft;
	int32	iTop;
	int32	iRight;
	int32	iBottom;
	int32	y;

	if (!FindSeen(&iLeft, &iTop, &iRight, &iBottom))
	{
		Kill();
		Init(0, 0, 0, 0);
		return;
	}
	for (y = iTop; y < iBottom; y++)
	{
		memmove(masPixels.Get((size)(y - iTop) * (iRight - iLeft)), Get(iLeft, y), (iRight - iLeft) * sizeof(SViewPixel));
	}
	miLeft = iLeft;
	miTop = iTop;
	miWidth = iRight - iLeft;
	miHeight = iBottom - iTop;
	masPixels.Resize((size)miWidth * miHeight);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CModelView::GetLeft(void) const { return miLeft; }
int32 CModelView::GetTop(void) const { return miTop; }
int32 CModelView::GetRight(void) const { return miLeft + miWidth; }
int32 CModelView::GetBottom(void) const { return miTop + miHeight; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SViewPixel* CModelView::Get(int32 x, int32 y)
{
	x -= miLeft;
	y -= miTop;
	if ((x < 0) || (y < 0) || (x >= miWidth) || (y >= miHeight))
	{
		return NULL;
	}
	return masPixels.Get((size)y * miWidth + x);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CModelView::IsSeen(int32 x, int32 y)
{
	SViewPixel*	psPixel;

	psPixel = Get(x, y);
	return (psPixel != NULL) && psPixel->bSeen;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CModelView::IsEdge(int32 x, int32 y)
{
	return !IsSeen(x + 1, y) || !IsSeen(x - 1, y) || !IsSeen(x, y + 1) || !IsSeen(x, y - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The least box that has all that's seen.  False if nothing is.
//
//////////////////////////////////////////////////////////////////////////
bool CModelView::FindSeen(int32* piLeft, int32* piTop, int32* piRight, int32* piBottom)
{
	int32	x;
	int32	y;

	*piLeft = GetRight();
	*piTop = GetBottom();
	*piRight = GetLeft();
	*piBottom = GetTop();
	for (y = GetTop(); y < GetBottom(); y++)
	{
		for (x = GetLeft(); x < GetRight(); x++)
		{
			if (IsSeen(x, y))
			{
				*piLeft = Lesser(*piLeft, x);
				*piTop = Lesser(*piTop, y);
				*piRight = Greater(*piRight, x + 1);
				*piBottom = Greater(*piBottom, y + 1);
			}
		}
	}
	return *piLeft < *piRight;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSolids::Init(void)
{
	mapcSolids.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSolids::Kill(void)
{
	CSolid*	pcSolid;
	size	ui;

	for (ui = 0; ui < mapcSolids.NumElements(); ui++)
	{
		pcSolid = mapcSolids.GetPtr(ui);
		pcSolid->~CSolid();
		free(pcSolid);
	}
	mapcSolids.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSolids::Shrink(float64 fAcross, float64 fUp, float64 fHigh)
{
	size	ui;

	for (ui = 0; ui < NumSolids(); ui++)
	{
		GetSolid(ui)->Shrink(fAcross, fUp, fHigh);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CSolids::NumSolids(void) const { return mapcSolids.NumElements(); }
CSolid* CSolids::GetSolid(size ui) { return mapcSolids.GetPtr(ui); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSolids::AddAll(CSolids* pcSolids)
{
	size	ui;

	for (ui = 0; ui < pcSolids->mapcSolids.NumElements(); ui++)
	{
		mapcSolids.Add(pcSolids->mapcSolids.GetPtr(ui));
	}
	pcSolids->mapcSolids.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModel::Init(const char* szName, int32 iWide, int32 iDeep, int32 iSides)
{
	mszName.Init(szName);
	miWide = iWide;
	miDeep = iDeep;
	miSides = iSides;
	mbTiesByPlace = false;
	mpcCellsOf = NULL;
	masCells = NULL;
	miCells = 0;
	CSolids::Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModel::Kill(void)
{
	CSolids::Kill();
	mszName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSolid* CSolids::Add(CSolid* pcSolid)
{
	mapcSolids.Add(pcSolid);
	return pcSolid;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSolid* CSolids::Box(float64 x0, float64 y0, float64 z0, float64 x1, float64 y1, float64 z1, const CPaint& cPaint, uint16 uiKind)
{
	return Add(new(malloc(sizeof(CBox))) CBox(SFloat64Vec3(x0, y0, z0), SFloat64Vec3(x1, y1, z1), cPaint, uiKind));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSolid* CSolids::Cylinder(int32 iAxis, float64 fFirst, float64 fSecond, float64 fRadius, float64 fFrom, float64 fTo, const CPaint& cPaint, uint16 uiKind)
{
	return Cone(iAxis, fFirst, fSecond, fRadius, fRadius, fFrom, fTo, cPaint, uiKind);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSolid* CSolids::Cone(int32 iAxis, float64 fFirst, float64 fSecond, float64 fRadiusFrom, float64 fRadiusTo, float64 fFrom, float64 fTo, const CPaint& cPaint, uint16 uiKind)
{
	return Add(new(malloc(sizeof(CCylinder))) CCylinder(iAxis, fFirst, fSecond, fRadiusFrom, fRadiusTo, fFrom, fTo, cPaint, uiKind));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSolid* CSolids::Ball(const SFloat64Vec3& sMiddle, float64 fRadius, const CPaint& cPaint, uint16 uiKind)
{
	return Add(new(malloc(sizeof(CBall))) CBall(sMiddle, fRadius, cPaint, uiKind));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSolid* CSolids::Dish(const SFloat64Vec3& sMiddle, float64 fRadius, const SFloat64Vec3& sWay, float64 fDegrees, const CPaint& cPaint, uint16 uiKind)
{
	CBall*	pcBall;

	pcBall = new(malloc(sizeof(CBall))) CBall(sMiddle, fRadius, cPaint, uiKind);
	pcBall->Cap(sWay, fDegrees);
	return Add(pcBall);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSolid* CSolids::Quad(const SFloat64Vec3& a, const SFloat64Vec3& b, const SFloat64Vec3& c, const CPaint& cPaint, uint16 uiKind)
{
	return Add(new(malloc(sizeof(CQuad))) CQuad(a, b, c, cPaint, uiKind));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSolid* CSolids::Wire(const SFloat64Vec3& a, const SFloat64Vec3& b, const SPaint& sColour, uint16 uiKind, int32 iWide)
{
	return Add(new(malloc(sizeof(CWire))) CWire(a, b, sColour, uiKind, iWide, false));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSolid* CSolids::ThinWire(const SFloat64Vec3& a, const SFloat64Vec3& b, const SPaint& sColour, uint16 uiKind, int32 iWide)
{
	return Add(new(malloc(sizeof(CWire))) CWire(a, b, sColour, uiKind, iWide, true));
}


//////////////////////////////////////////////////////////////////////////
//
// cTexture says what's at a place on it, in fine cells from its corner along each edge.
//
//////////////////////////////////////////////////////////////////////////
CSolid* CSolids::Picture(const SFloat64Vec3& a, const SFloat64Vec3& b, const SFloat64Vec3& c, const CTexture& cTexture, uint16 uiKind)
{
	CQuad*	pcQuad;

	pcQuad = new(malloc(sizeof(CQuad))) CQuad(a, b, c, Open(), uiKind);
	pcQuad->mcPaint = CPaint([pcQuad, cTexture](const SFloat64Vec3& p, const SFloat64Vec3& n)
	{
		float64	u;
		float64	v;

		pcQuad->GetPlace(p, &u, &v);
		return cTexture.Get(u, v);
	});
	return Add(pcQuad);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSolid* CSolids::Room(float64 x0, float64 y0, float64 z0, float64 x1, float64 y1, float64 z1, uint16 uiKind)
{
	return Box(x0, y0, z0, x1, y1, z1, Open(), uiKind);
}


//////////////////////////////////////////////////////////////////////////
//
// A circle of wires, level.
//
//////////////////////////////////////////////////////////////////////////
void CSolids::Ring(const SFloat64Vec3& sMiddle, float64 fRadius, const SPaint& sColour, uint16 uiKind, int32 iWires, bool bThin, int32 iWide)
{
	SFloat64Vec3	sFrom;
	SFloat64Vec3	sTo;
	int32			i;

	for (i = 0; i <= iWires; i++)
	{
		sTo.Init(sMiddle.x + fRadius * cos(i * 2 * PI_64 / iWires), sMiddle.y + fRadius * sin(i * 2 * PI_64 / iWires), sMiddle.z);
		if (i > 0)
		{
			Add(new(malloc(sizeof(CWire))) CWire(sFrom, sTo, sColour, uiKind, iWide, bThin));
		}
		sFrom = sTo;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Of two kinds with as much of a fine cell, the one that the first point looked at is in has it, and not the one whose solid
// comes first.  The oldest props were made so, and their finished pictures are named after the cells that gave them.
//
//////////////////////////////////////////////////////////////////////////
void CModel::TakeTiesByPlace(void)
{
	mbTiesByPlace = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModel::TakeCellsOf(CModel* pcModel)
{
	mpcCellsOf = pcModel;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModel::TakeCells(const SModelBox* asCells, int32 iCells)
{
	masCells = asCells;
	miCells = iCells;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModel::FillBoxes(uint16* auiKinds)
{
	const SModelBox*	psBox;
	int32				x;
	int32				y;
	int32				z;
	int32				i;

	memset(auiKinds, 0, NumCells() * sizeof(uint16));
	for (i = 0; i < miCells; i++)
	{
		psBox = &masCells[i];
		for (z = psBox->z0; z < psBox->z1; z++)
		{
			for (y = psBox->y0; y < psBox->y1; y++)
			{
				for (x = psBox->x0; x < psBox->x1; x++)
				{
					auiKinds[GetCellIndex(x, y, z)] = psBox->uiKind;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CModel::NumParts(void) const { return miWide * miDeep; }
size CModel::NumCells(void) const { return (size)miWide * MODEL_CELLS * miDeep * MODEL_CELLS * MODEL_HIGHEST; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModel::GetPartName(CChars* pszDest, int32 iPart) const
{
	pszDest->Init(mszName.Text());
	if (NumParts() > 1)
	{
		pszDest->Append(" ")->Append(gaszPartNames[iPart]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CModel::GetCellIndex(int32 x, int32 y, int32 z) const
{
	return ((size)z * miDeep * MODEL_CELLS + y) * miWide * MODEL_CELLS + x;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddToCell(SCellKinds* psCell, uint16 uiKind, int32 iFilled, int32 iFirst)
{
	int32	i;

	for (i = 0; i < psCell->iKinds; i++)
	{
		if (psCell->auiKind[i] == uiKind)
		{
			psCell->aiFilled[i] += iFilled;
			psCell->aiFirst[i] = Lesser(psCell->aiFirst[i], iFirst);
			return;
		}
	}
	if (psCell->iKinds < CELL_KINDS)
	{
		psCell->auiKind[psCell->iKinds] = uiKind;
		psCell->aiFilled[psCell->iKinds] = iFilled;
		psCell->aiFirst[psCell->iKinds] = iFirst;
		psCell->iKinds++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint16 GetCellKind(SCellKinds* psCell, bool bTiesByPlace)
{
	int32	iBest;
	int32	iSum;
	int32	i;

	iBest = 0;
	iSum = 0;
	for (i = 0; i < psCell->iKinds; i++)
	{
		iSum += psCell->aiFilled[i];
		if ((psCell->aiFilled[i] > psCell->aiFilled[iBest]) ||
			(bTiesByPlace && (psCell->aiFilled[i] == psCell->aiFilled[iBest]) && (psCell->aiFirst[i] < psCell->aiFirst[iBest])))
		{
			iBest = i;
		}
	}
	return (iSum >= CELL_FILLED) ? psCell->auiKind[iBest] : MODEL_NO_KIND;
}


//////////////////////////////////////////////////////////////////////////
//
// What each fine cell is mostly of, and then what wires run through those that have nothing.
//
//////////////////////////////////////////////////////////////////////////
void CModel::FillCells(uint16* auiKinds)
{
	const float64	afSamples[3] = {1.0 / 6, .5, 5.0 / 6};
	SCellKinds*		asCells;
	SFloat64Vec3	asCorners[8];
	SFloat64Vec3	sFrom;
	SFloat64Vec3	sTo;
	CSolid*			pcSolid;
	CWire*			pcWire;
	int32			aiLow[3];
	int32			aiHigh[3];
	int32			aiMost[3];
	float64			fLow;
	float64			fHigh;
	int32			iFilled;
	int32			iFirst;
	int32			iSteps;
	int32			x;
	int32			y;
	int32			z;
	int32			i;
	int32			j;
	size			ui;

	if (mpcCellsOf != NULL)
	{
		mpcCellsOf->FillCells(auiKinds);
		return;
	}
	if (masCells != NULL)
	{
		FillBoxes(auiKinds);
		return;
	}

	aiMost[0] = miWide * MODEL_CELLS;
	aiMost[1] = miDeep * MODEL_CELLS;
	aiMost[2] = MODEL_HIGHEST;
	asCells = (SCellKinds*)calloc(NumCells(), sizeof(SCellKinds));
	for (ui = 0; ui < mapcSolids.NumElements(); ui++)
	{
		pcSolid = mapcSolids.GetPtr(ui);
		if ((pcSolid->muiKind == FK_Air) || pcSolid->IsWire())
		{
			continue;
		}
		pcSolid->GetCorners(asCorners);
		for (i = 0; i < 3; i++)
		{
			fLow = GetAxis(asCorners[0], i);
			fHigh = fLow;
			for (j = 1; j < 8; j++)
			{
				fLow = PyLesser(fLow, GetAxis(asCorners[j], i));
				fHigh = PyGreater(fHigh, GetAxis(asCorners[j], i));
			}
			aiLow[i] = Greater(0, (int32)fLow - 1);
			aiHigh[i] = Lesser(aiMost[i], (int32)fHigh + 2);
		}
		for (z = aiLow[2]; z < aiHigh[2]; z++)
		{
			for (y = aiLow[1]; y < aiHigh[1]; y++)
			{
				for (x = aiLow[0]; x < aiHigh[0]; x++)
				{
					iFilled = 0;
					iFirst = 0;
					for (i = 0; i < CELL_SAMPLES; i++)
					{
						if (pcSolid->Has(SFloat64Vec3(x + afSamples[i / 9], y + afSamples[(i / 3) % 3], z + afSamples[i % 3])))
						{
							iFirst = (iFilled == 0) ? i : iFirst;
							iFilled++;
						}
					}
					if (iFilled > 0)
					{
						AddToCell(&asCells[GetCellIndex(x, y, z)], pcSolid->muiKind, iFilled, iFirst * (int32)mapcSolids.NumElements() + (int32)ui);
					}
				}
			}
		}
	}
	for (ui = 0; ui < NumCells(); ui++)
	{
		auiKinds[ui] = (asCells[ui].iKinds > 0) ? GetCellKind(&asCells[ui], mbTiesByPlace) : MODEL_NO_KIND;
	}
	free(asCells);

	for (ui = 0; ui < mapcSolids.NumElements(); ui++)
	{
		pcSolid = mapcSolids.GetPtr(ui);
		if ((pcSolid->muiKind == FK_Air) || !pcSolid->IsWire() || ((CWire*)pcSolid)->mbThin)
		{
			continue;
		}
		pcWire = (CWire*)pcSolid;
		sFrom = pcWire->GetTurned(pcWire->msFrom, true, false);
		sTo = pcWire->GetTurned(pcWire->msTo, true, false);
		iSteps = Greater(1, (int32)(PyDist(sFrom, sTo) * 3));
		for (i = 0; i < iSteps; i++)
		{
			x = (int32)floor(sFrom.x + (sTo.x - sFrom.x) * (i + .5) / iSteps);
			y = (int32)floor(sFrom.y + (sTo.y - sFrom.y) * (i + .5) / iSteps);
			z = (int32)floor(sFrom.z + (sTo.z - sFrom.z) * (i + .5) / iSteps);
			if ((x >= 0) && (x < aiMost[0]) && (y >= 0) && (y < aiMost[1]) && (z >= 0) && (z < aiMost[2]) && (auiKinds[GetCellIndex(x, y, z)] == MODEL_NO_KIND))
			{
				auiKinds[GetCellIndex(x, y, z)] = pcWire->muiKind;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From the model's own place to the picture's in one of its turns.
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec3 TurnPoint(int32 iTurn, const SFloat64Vec3& p, float64 fWide, float64 fDeep)
{
	switch (iTurn)
	{
	case 1:
		return SFloat64Vec3(fDeep - p.y, p.x, p.z);

	case 2:
		return SFloat64Vec3(fWide - p.x, fDeep - p.y, p.z);

	case 3:
		return SFloat64Vec3(p.y, fWide - p.x, p.z);
	}
	return p;
}


//////////////////////////////////////////////////////////////////////////
//
// And from the picture's to the model's.
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec3 TurnPointBack(int32 iTurn, const SFloat64Vec3& p, float64 fWide, float64 fDeep)
{
	switch (iTurn)
	{
	case 1:
		return SFloat64Vec3(p.y, fDeep - p.x, p.z);

	case 2:
		return SFloat64Vec3(fWide - p.x, fDeep - p.y, p.z);

	case 3:
		return SFloat64Vec3(fWide - p.y, p.x, p.z);
	}
	return p;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SFloat64Vec3 TurnWay(int32 iTurn, const SFloat64Vec3& n)
{
	switch (iTurn)
	{
	case 1:
		return SFloat64Vec3(-n.y, n.x, n.z);

	case 2:
		return SFloat64Vec3(-n.x, -n.y, n.z);

	case 3:
		return SFloat64Vec3(n.y, -n.x, n.z);
	}
	return n;
}


//////////////////////////////////////////////////////////////////////////
//
// How light something is by the way it faces.
//
//////////////////////////////////////////////////////////////////////////
float64 GetBrightness(const SFloat64Vec3& n)
{
	float64	x;
	float64	y;
	float64	z;
	float64	fSum;

	x = PySquare(PyGreater(n.x, 0.0));
	y = PySquare(PyGreater(n.y, 0.0));
	z = PySquare(PyGreater(n.z, 0.0));
	fSum = x + y + z;
	return (fSum != 0) ? (x * .58 + y * .78 + z) / fSum : .55;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 GetViewX(const SFloat64Vec3& p) { return (p.x - p.y) * VIEW_X; }
static float64 GetViewY(const SFloat64Vec3& p) { return (p.x + p.y) * VIEW_Y - p.z * VIEW_Z; }


//////////////////////////////////////////////////////////////////////////
//
// How far a picture can go: solids are cut off a little past the prop's game cells, and wires aren't.
//
//////////////////////////////////////////////////////////////////////////
void CModel::FindEdges(int32 iTurn, int32* piLeft, int32* piTop, int32* piRight, int32* piBottom)
{
	SFloat64Vec3	p;
	CWire*			pcWire;
	int32			iWide;
	int32			iDeep;
	int32			i;
	size			ui;

	iWide = ((iTurn % 2) == 0) ? miWide * MODEL_CELLS : miDeep * MODEL_CELLS;
	iDeep = ((iTurn % 2) == 0) ? miDeep * MODEL_CELLS : miWide * MODEL_CELLS;
	*piLeft = -iDeep * 5 - VIEW_MARGIN;
	*piRight = iWide * 5 + VIEW_MARGIN;
	*piTop = -MODEL_HIGHEST * 6 - VIEW_MARGIN_HIGH;
	*piBottom = (int32)((iWide + iDeep) * VIEW_Y) + VIEW_MARGIN_HIGH;
	for (ui = 0; ui < mapcSolids.NumElements(); ui++)
	{
		if (!mapcSolids.GetPtr(ui)->IsWire())
		{
			continue;
		}
		pcWire = (CWire*)mapcSolids.GetPtr(ui);
		for (i = 0; i < 2; i++)
		{
			p = TurnPoint(iTurn, pcWire->GetTurned((i == 0) ? pcWire->msFrom : pcWire->msTo, true, false), miWide * MODEL_CELLS, miDeep * MODEL_CELLS);
			*piLeft = Lesser(*piLeft, (int32)floor(GetViewX(p)) - 1);
			*piRight = Greater(*piRight, (int32)floor(GetViewX(p)) + 1 + pcWire->miWide);
			*piTop = Lesser(*piTop, (int32)floor(GetViewY(p)) - 1);
			*piBottom = Greater(*piBottom, (int32)floor(GetViewY(p)) + 2);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The game cell a pixel's of is that of a place just under what's seen there.
//
//////////////////////////////////////////////////////////////////////////
void CModel::SetPixel(SViewPixel* psPixel, const SPaint& sColour, const SFloat64Vec3& p, const SFloat64Vec3& n, CSolid* pcSolid)
{
	float64	x;
	float64	y;

	x = PyLesser(miWide * MODEL_CELLS - .01, PyGreater(0.0, p.x - n.x * .04));
	y = PyLesser(miDeep * MODEL_CELLS - .01, PyGreater(0.0, p.y - n.y * .04));
	psPixel->bSeen = true;
	psPixel->bKeep = pcSolid->mbKeep;
	psPixel->bUnpainted = pcSolid->mbUnpainted;
	psPixel->bPlainEdge = pcSolid->mbPlainEdge;
	psPixel->bWire = pcSolid->IsWire();
	psPixel->bStays = (pcSolid->muiKind == FK_Weed) || (pcSolid->muiKind == FK_PlanterBox);
	psPixel->bTurned = pcSolid->mbTurned;
	psPixel->uiPart = (uint8)((int32)floor(y / MODEL_CELLS) * miWide + (int32)floor(x / MODEL_CELLS));
	psPixel->fAlong = p.x;
	psPixel->sColour = sColour;
}


//////////////////////////////////////////////////////////////////////////
//
// Each solid only where it could be seen, and of two as near, the first.
//
//////////////////////////////////////////////////////////////////////////
void CModel::Draw(CModelView* pcView, int32 iTurn)
{
	SFloat64Vec3	asCorners[8];
	SFloat64Vec3	sWay;
	SFloat64Vec3	p;
	SSolidSeen		sSeen;
	CSolid*			pcSolid;
	float64*		afNear;
	SSolidSeen*		asNear;
	CSolid**		apcNear;
	float64			afLow[2];
	float64			afHigh[2];
	float64			fAcross;
	float64			fDown;
	float64			fBright;
	int32			iWide;
	int32			iDeep;
	int32			iLeft;
	int32			iTop;
	int32			iRight;
	int32			iBottom;
	int32			iFromX;
	int32			iToX;
	int32			iFromY;
	int32			iToY;
	int32			x;
	int32			y;
	int32			i;
	size			uiPixels;
	size			uiPixel;
	size			ui;

	iWide = ((iTurn % 2) == 0) ? miWide * MODEL_CELLS : miDeep * MODEL_CELLS;
	iDeep = ((iTurn % 2) == 0) ? miDeep * MODEL_CELLS : miWide * MODEL_CELLS;
	FindEdges(iTurn, &iLeft, &iTop, &iRight, &iBottom);
	pcView->Init(iLeft, iTop, iRight, iBottom);
	uiPixels = (size)(iRight - iLeft) * (iBottom - iTop);
	asNear = (SSolidSeen*)malloc(uiPixels * sizeof(SSolidSeen));
	apcNear = (CSolid**)calloc(uiPixels, sizeof(CSolid*));
	afNear = (float64*)malloc(uiPixels * sizeof(float64));

	sWay = TurnPointBack(iTurn, SFloat64Vec3(1.2, 1.2, 1), 0, 0);
	for (ui = 0; ui < mapcSolids.NumElements(); ui++)
	{
		pcSolid = mapcSolids.GetPtr(ui);
		if (pcSolid->IsWire())
		{
			continue;
		}
		pcSolid->GetCorners(asCorners);
		for (i = 0; i < 8; i++)
		{
			p = TurnPoint(iTurn, asCorners[i], miWide * MODEL_CELLS, miDeep * MODEL_CELLS);
			afLow[0] = (i == 0) ? GetViewX(p) : PyLesser(afLow[0], GetViewX(p));
			afHigh[0] = (i == 0) ? GetViewX(p) : PyGreater(afHigh[0], GetViewX(p));
			afLow[1] = (i == 0) ? GetViewY(p) : PyLesser(afLow[1], GetViewY(p));
			afHigh[1] = (i == 0) ? GetViewY(p) : PyGreater(afHigh[1], GetViewY(p));
		}
		iFromX = Greater(-iDeep * 5 - VIEW_MARGIN, (int32)afLow[0] - 2);
		iToX = Lesser(iWide * 5 + VIEW_MARGIN, (int32)afHigh[0] + 3);
		iFromY = Greater(-MODEL_HIGHEST * 6 - VIEW_MARGIN_HIGH, (int32)afLow[1] - 2);
		iToY = Lesser((int32)((iWide + iDeep) * VIEW_Y) + VIEW_MARGIN_HIGH, (int32)afHigh[1] + 3);
		for (y = iFromY; y < iToY; y++)
		{
			for (x = iFromX; x < iToX; x++)
			{
				fAcross = (x + .5) / VIEW_X;
				fDown = (y + .5) / VIEW_Y;
				p = TurnPointBack(iTurn, SFloat64Vec3((fDown + fAcross) / 2, (fDown - fAcross) / 2, 0), miWide * MODEL_CELLS, miDeep * MODEL_CELLS);
				uiPixel = (size)(y - iTop) * (iRight - iLeft) + (x - iLeft);
				if (pcSolid->Cast(&sSeen, p, sWay) && ((apcNear[uiPixel] == NULL) || (sSeen.t > asNear[uiPixel].t)))
				{
					asNear[uiPixel] = sSeen;
					apcNear[uiPixel] = pcSolid;
				}
			}
		}
	}

	for (y = iTop; y < iBottom; y++)
	{
		for (x = iLeft; x < iRight; x++)
		{
			uiPixel = (size)(y - iTop) * (iRight - iLeft) + (x - iLeft);
			afNear[uiPixel] = NOTHING_NEAR;
			if (apcNear[uiPixel] == NULL)
			{
				continue;
			}
			fBright = GetBrightness(TurnWay(iTurn, asNear[uiPixel].n));
			if (apcNear[uiPixel]->mbKeep)
			{
				fBright = PyGreater(.95, fBright);
			}
			SetPixel(pcView->Get(x, y), Times(asNear[uiPixel].sPaint, fBright), asNear[uiPixel].p, asNear[uiPixel].n, apcNear[uiPixel]);
			afNear[uiPixel] = asNear[uiPixel].t;
		}
	}
	for (ui = 0; ui < mapcSolids.NumElements(); ui++)
	{
		if (mapcSolids.GetPtr(ui)->IsWire())
		{
			DrawWire(pcView, afNear, (CWire*)mapcSolids.GetPtr(ui), iTurn);
		}
	}
	free(afNear);
	free(apcNear);
	free(asNear);
	pcView->Crop();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModel::DrawWire(CModelView* pcView, float64* afNear, CWire* pcWire, int32 iTurn)
{
	SFloat64Vec3	sFrom;
	SFloat64Vec3	sTo;
	SFloat64Vec3	p;
	float64			fFromX;
	float64			fFromY;
	float64			fToX;
	float64			fToY;
	float64			k;
	float64			z;
	int32			iSteps;
	int32			x;
	int32			y;
	int32			i;
	int32			j;
	size			uiPixel;

	sFrom = TurnPoint(iTurn, pcWire->GetTurned(pcWire->msFrom, true, false), miWide * MODEL_CELLS, miDeep * MODEL_CELLS);
	sTo = TurnPoint(iTurn, pcWire->GetTurned(pcWire->msTo, true, false), miWide * MODEL_CELLS, miDeep * MODEL_CELLS);
	fFromX = GetViewX(sFrom);
	fFromY = GetViewY(sFrom);
	fToX = GetViewX(sTo);
	fToY = GetViewY(sTo);
	iSteps = Greater(1, (int32)(PyGreater(fabs(fToX - fFromX), fabs(fToY - fFromY)) + .5));
	for (i = 0; i < iSteps; i++)
	{
		k = (i + .5) / iSteps;
		z = sFrom.z + (sTo.z - sFrom.z) * k;
		for (j = 0; j < pcWire->miWide; j++)
		{
			x = (int32)floor(fFromX + (fToX - fFromX) * k) + j;
			y = (int32)floor(fFromY + (fToY - fFromY) * k);
			uiPixel = (size)(y - pcView->GetTop()) * (pcView->GetRight() - pcView->GetLeft()) + (x - pcView->GetLeft());
			if (afNear[uiPixel] <= z + WIRE_NEARER)
			{
				p.Init(pcWire->msFrom.x + (pcWire->msTo.x - pcWire->msFrom.x) * k, pcWire->msFrom.y + (pcWire->msTo.y - pcWire->msFrom.y) * k, pcWire->msFrom.z + (pcWire->msTo.z - pcWire->msFrom.z) * k);
				SetPixel(pcView->Get(x, y), pcWire->msColour, pcWire->GetTurned(p, true, false), SFloat64Vec3(0, 0, 1), pcWire);
				afNear[uiPixel] = z;
			}
		}
	}
}
