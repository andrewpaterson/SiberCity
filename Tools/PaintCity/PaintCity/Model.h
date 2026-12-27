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
#ifndef __MODEL_H__
#define __MODEL_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "BaseLib/Chars.h"
#include "Solid.h"


#define MODEL_CELLS			8		//Fine cells to a game cell, along its sides.
#define MODEL_HIGHEST		22		//A prop has no fine cells from there up.
#define MODEL_TURNS			4
#define MODEL_NO_KIND		0		//FK_Air: nothing in a fine cell.


//One pixel of how a model looks.
struct SViewPixel
{
	bool			bSeen;
	bool			bKeep;		//Lit, and never painted over.
	bool			bWire;
	bool			bTurned;	//It's of what turns.
	uint8			uiPart;		//The game cell it's in, row by row from the north west.
	SPaint			sColour;
};


//A model in one of its turns, in whole pixels from the turned prop's north west corner on the ground.
class CModelView
{
protected:
	CArrayTemplate<SViewPixel>	masPixels;
	int32						miLeft;
	int32						miTop;
	int32						miWidth;
	int32						miHeight;

public:
	void		Init(int32 iLeft, int32 iTop, int32 iRight, int32 iBottom);
	void		Kill(void);

	int32		GetLeft(void) const;
	int32		GetTop(void) const;
	int32		GetRight(void) const;
	int32		GetBottom(void) const;
	SViewPixel*	Get(int32 x, int32 y);			//NULL past its edges.
	bool		IsSeen(int32 x, int32 y);
	bool		IsEdge(int32 x, int32 y);		//Whether a neighbour isn't seen.
	bool		FindSeen(int32* piLeft, int32* piTop, int32* piRight, int32* piBottom);
};


//A prop as solids: one game cell, or a few, and up to 22 fine cells high.  From it come the prop's fine cells and its picture
//in each of its turns.
class CModel
{
public:
	CChars						mszName;
	int32						miWide;			//Game cells, x and then y.
	int32						miDeep;
	int32						miSides;
	bool						mbTiesByPlace;	//See TakeTiesByPlace.

protected:
	CArrayTemplatePtr<CSolid>	mapcSolids;

public:
	void		Init(const char* szName, int32 iWide, int32 iDeep, int32 iSides);
	void		Kill(void);

	CSolid*		Box(float64 x0, float64 y0, float64 z0, float64 x1, float64 y1, float64 z1, const CPaint& cPaint, uint16 uiKind = FK_Air);
	CSolid*		Cylinder(int32 iAxis, float64 fFirst, float64 fSecond, float64 fRadius, float64 fFrom, float64 fTo, const CPaint& cPaint, uint16 uiKind = FK_Air);
	CSolid*		Cone(int32 iAxis, float64 fFirst, float64 fSecond, float64 fRadiusFrom, float64 fRadiusTo, float64 fFrom, float64 fTo, const CPaint& cPaint, uint16 uiKind = FK_Air);
	CSolid*		Ball(const SFloat64Vec3& sMiddle, float64 fRadius, const CPaint& cPaint, uint16 uiKind = FK_Air);
	CSolid*		Dish(const SFloat64Vec3& sMiddle, float64 fRadius, const SFloat64Vec3& sWay, float64 fDegrees, const CPaint& cPaint, uint16 uiKind = FK_Air);
	CSolid*		Quad(const SFloat64Vec3& a, const SFloat64Vec3& b, const SFloat64Vec3& c, const CPaint& cPaint, uint16 uiKind = FK_Air);
	template<class F>
	CSolid*		Picture(const SFloat64Vec3& a, const SFloat64Vec3& b, const SFloat64Vec3& c, const F& tFunction, uint16 uiKind = FK_Air);
	CSolid*		Wire(const SFloat64Vec3& a, const SFloat64Vec3& b, const SPaint& sColour, uint16 uiKind = FK_Air, int32 iWide = 1);
	CSolid*		ThinWire(const SFloat64Vec3& a, const SFloat64Vec3& b, const SPaint& sColour, uint16 uiKind = FK_Air, int32 iWide = 1);
	void		Ring(const SFloat64Vec3& sMiddle, float64 fRadius, const SPaint& sColour, uint16 uiKind = FK_Air, int32 iWires = 16, bool bThin = false);
	CSolid*		Add(CSolid* pcSolid);

	void		TakeTiesByPlace(void);

	int32		NumParts(void) const;
	void		GetPartName(CChars* pszDest, int32 iPart) const;		//Initialises it.
	size		NumSolids(void) const;
	CSolid*		GetSolid(size ui);

	void		FillCells(uint16* auiKinds);							//EFineKind, NumCells of them.
	size		NumCells(void) const;
	size		GetCellIndex(int32 x, int32 y, int32 z) const;
	void		Draw(CModelView* pcView, int32 iTurn);					//Initialises it.

protected:
	void		FindEdges(int32 iTurn, int32* piLeft, int32* piTop, int32* piRight, int32* piBottom);
	void		DrawWire(CModelView* pcView, float64* afNear, CWire* pcWire, int32 iTurn);
	void		SetPixel(SViewPixel* psPixel, const SPaint& sColour, const SFloat64Vec3& p, const SFloat64Vec3& n, CSolid* pcSolid);
};


SFloat64Vec3	TurnPoint(int32 iTurn, const SFloat64Vec3& p, float64 fWide, float64 fDeep);
SFloat64Vec3	TurnPointBack(int32 iTurn, const SFloat64Vec3& p, float64 fWide, float64 fDeep);


//////////////////////////////////////////////////////////////////////////
//
// tFunction says what's at a place on it: (float64 u, float64 v), in fine cells from its corner along each edge.
//
//////////////////////////////////////////////////////////////////////////
template<class F>
CSolid* CModel::Picture(const SFloat64Vec3& a, const SFloat64Vec3& b, const SFloat64Vec3& c, const F& tFunction, uint16 uiKind)
{
	CQuad*	pcQuad;

	pcQuad = new(malloc(sizeof(CQuad))) CQuad(a, b, c, Open(), uiKind);
	pcQuad->mcPaint = CPaint([pcQuad, tFunction](const SFloat64Vec3& p, const SFloat64Vec3& n)
	{
		float64	u;
		float64	v;

		pcQuad->GetPlace(p, &u, &v);
		return tFunction(u, v);
	});
	return Add(pcQuad);
}


#endif // __MODEL_H__
