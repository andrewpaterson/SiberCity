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
#ifndef __TREE_PAINTER_H__
#define __TREE_PAINTER_H__
#include "SiberCityLib/TreeLayerViews.h"
#include "GridOf.h"
#include "PixelWork.h"
#include "PythonMath.h"
#include "Sheet.h"
#include "TreePaints.h"


#define TREE_TONE_WOOD	-1		//What a pixel of a tree is, if it isn't one of its leaves' tones,
#define TREE_TONE_CLEAR	-2		//and if nothing's there.


typedef CGridOf<bool>		CMarks;
typedef CGridOf<int32>		CTones;
typedef CGridOf<float64>	CLights;


//One of a tree's layers while it's painted, each from its box's own corner.
struct STreeLayerPaint
{
	SInt32Vec2	sSheet;		//Its corner on the whole sheet.
	bool		bTrunk;
	CMarks		cLeaf;
	CMarks		cFlower;	//Which of the leaves are flowers.
	CMarks		cWood;
	CMarks		cTwig;		//Where there's wood on the dead tree, under the leaves too.
	CLights		cDrawn;		//How light it is in TreeBuilder's drawing.
	CLights		cLit;		//How light a leaf there is to be, from 0 to 1.
	CTones		cTones;
	CTones		cBark;
};


//Which pixel of the sheet is seen at a place in a turn, with the tree put together.
struct STreeSeen
{
	SInt32Vec2	sSheet;
	int32		iTone;
	bool		bFlower;
};


typedef CGridOf<STreeSeen>	CTreeSeen;


//Gives TreeBuilder's drawing of a tree the look of the rest of the city: leaves in a few flat tones, light above and dark below, with the twigs showing in the
//shade.  Nothing's taken from any layer, and only holes too narrow to be seen as holes are filled, so each still fits the others and moves as it did.
class CTreePainter
{
protected:
	CSheet*				mpcSheet;
	CSheet*				mpcDead;
	CTreeLayerPlaces*	mpcPlaces;
	const STreePaint*	mpsPaint;
	int32				miHealth;
	CPythonRandom		mcRandom;
	SInt32Vec2			msSize;			//Of a turn, as far as its layers reach.
	float64				mafDark[2];		//How light the darkest and lightest leaves of the drawing are, and then its flowers, but for a few.
	float64				mafLight[2];

public:
	void	Paint(CSheet* pcSheet, CSheet* pcDead, CTreeLayerPlaces* pcPlaces, const STreePaint* psPaint, int32 iHealth);	//A dead one has nothing to paint.

protected:
	void	FindSize(void);
	void	FindLight(bool bFlower);
	bool	IsDrawnWood(int32 x, int32 y);
	bool	IsDrawnFlower(int32 x, int32 y);
	bool	IsDrawnIn(int32 x, int32 y, const uint32* auiColours);
	const STreeLeaves*	GetLeaves(bool bFlower);
	SPaint	GetTone(bool bFlower, int32 iTone);
	void	Look(CTreeSeen* pcDest, int32 iTurn);
	void	SetTone(const STreeSeen& sSeen, int32 iTone);

	bool	FillHoles(int32 iTurn);
	bool	FillHole(int32 iTurn, int32 x, int32 y);
	bool	FillFrom(int32 iTurn, int32 iLayer, int32 x, int32 y, const SPoint& sFrom);

	void	PaintLayer(int32 iTurn, int32 iLayer);
	void	ReadLayer(STreeLayerPaint* psLayer, int32 iTurn, STreeLayerPlace* psPlace);
	bool	DropSpecks(STreeLayerPaint* psLayer);
	void	GatherFlowers(STreeLayerPaint* psLayer);
	void	LightLeaves(STreeLayerPaint* psLayer);
	void	LightStrands(STreeLayerPaint* psLayer);
	void	StampLeaves(STreeLayerPaint* psLayer, int32 iTone, float64 fLeast, float64 fShare);
	void	StampLeaf(STreeLayerPaint* psLayer, CMarks* pcUsed, const SPoint& sAt, int32 iTone, float64 fLeast);
	float64	FindAngle(STreeLayerPaint* psLayer, const SPoint& sAt);
	void	SettleTones(STreeLayerPaint* psLayer);
	void	PaintLeaves(STreeLayerPaint* psLayer);
	void	PaintTwigs(STreeLayerPaint* psLayer);
	void	PaintBark(STreeLayerPaint* psLayer);
	void	PaintBars(STreeLayerPaint* psLayer);
	void	PaintFurrows(STreeLayerPaint* psLayer);
	float64	Normal(void);

	bool	DropDots(int32 iTurn);
	void	DropCrumbs(int32 iTurn, int32 iTone, int32 iMost);
	void	AddDetail(int32 iTurn);
	void	MarkLeaves(CPixels* pcPixels, const CTreeSeen& cSeen);
	void	MarkRims(CPixels* pcPixels, const CTreeSeen& cSeen);
	SPaint	GetLighter(const STreeSeen& sSeen);
	SPaint	GetDarker(const STreeSeen& sSeen);
};


#endif // __TREE_PAINTER_H__

