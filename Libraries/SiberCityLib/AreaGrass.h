/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __AREA_GRASS_H__
#define __AREA_GRASS_H__
#include "AreaDrawer.h"
#include "GroundBlades.h"
#include "PictureStore.h"


#define BLADE_RISES		3					//Pixels farther up that leaning away takes one, at most.
#define BLADES_PAST		(BLADES_ABOVE + BLADE_RISES)	//Pixels under an area's bottom that grass can be and still go up over it.
#define GRASS_EDGE_NORTH	1					//What's beside a game cell of grass, to the back, isn't the same grass.
#define GRASS_EDGE_WEST		2
#define GRASS_EDGES			4					//Either, both or neither.
#define GRASS_WIND_CELLS	3				//Game cells from one place that the wind's asked for to the next.


class CCityAir;


//A blade on one of the store's pictures.
struct SGrassBlade
{
	int16			iX;			//Where its foot is, from the picture's upper left.
	int16			iY;
	int32			iDepth;		//How near that is, as CDepthPicture's.  All of the blade is as near, as it stands up.
	float32			fX;			//Where in its game cell it is, 0 to 1.
	float32			fY;
	uint16			uiPixels;
	uint8			uiUp;
	uint8			uiLong;
	uint32			uiFirst;	//Of the picture's pixels.
};


//What grows on one of the store's pictures.
struct SGrassPicture
{
	CArrayTemplate<SGrassBlade>	asBlades;		//The farthest first.
	CArrayTemplate<SBladePixel>	asPixels;		//Their colours are in the area's own order.
};


//One game cell of it on the area.
struct SGrassCell
{
	SGrassPicture*	psPicture;
	SInt32Vec2		sCell;
	size			uiFirst;	//Of the leans of its blades.
};


//How far a blade leans, in LEAN_PARTS: across the screen, and down it, of how far one that's blown flat out goes.
struct SBladeLean
{
	int16	iAcross;
	int16	iDown;
};


//A place that the wind's asked for.
struct SGrassWind
{
	bool			bWanted;
	SInt32Vec3		sPlace;		//In fine cells.
	SFloat32Vec2	sWind;
};


//The grass on an area's ground and on its banks.  Each blade is drawn from its foot over what's farther, whatever that is: the grass behind it, a pavement or a wall, and what's
//nearer is drawn over it.  The ground under it has no blades of its own.  They stand up until somebody says that there's wind (Lean).
//
//Where the grass ends at the back there's a row of blades along its edge, more than grow elsewhere, so that the ground behind it isn't cut off by a straight line.
//
//The wind's asked for at places a few game cells apart, and what's between them has some of each, so that one lawn moves as one whatever it's made of.  The city's gusts
//are longer than most lawns are, so there are smaller ones here, that roll over the grass as fast as the wind goes.
class CAreaGrass : public CAreaGrowing
{
protected:
	CCityGrid*							mpcGrid;		//Not held, nor is
	CPictureStore*						mpcStore;		//this.
	CArrayTemplatePtr<SGrassPicture>	mapsPictures;	//GRASS_EDGES for each of the store's pictures, NULL until one is first seen.
	CArrayTemplate<SGrassCell>			masCells;
	CArrayTemplate<SBladeLean>			masLeans;
	CArrayTemplate<SGrassWind>			masWinds;		//Rows of them, from
	SInt32Vec2							msWinds;		//this one, as the city's are numbered.
	int32								miWindsAcross;
	SFloat32Vec2						msRolled;		//How far the small gusts have gone, in metres,
	SFloat32Vec2						msRolling;		//how fast they go now, and
	int64								miRolled;		//when that was, or -1.
	CCityAir*							mpcAir;			//While they lean.
	int64								miMilliseconds;

public:
	void			Init(CCityGrid* pcGrid, CPictureStore* pcStore);
	void			Kill(void);

	void			Clear(void);
	void			Add(size uiPicture, size uiShown, SInt32Vec2 sCell, CAreaDrawer* pcDrawer);
	void			FindWinds(void);
	void			Lean(CCityAir* pcAir, int64 iMilliseconds, CCityThreads* pcThreads);
	void			DrawRows(const SAreaRows* psRows, SInt32Vec2 sPlace, int32 iDepth, size uiGrowing) override;

	size			NumCells(void) const;
	size			NumBlades(void) const;
	SBladeLean*		GetLean(size uiBlade);

	void			FeelWind(size uiWind);
	void			LeanCell(size uiCell);

protected:
	int32			GetEdges(SInt32Vec2 sCell);
	SGrassPicture*	GetPicture(size uiPicture, int32 iEdges, bool bBlueFirst);
	void			MakePicture(SGrassPicture* psDest, size uiPicture, int32 iEdges, bool bBlueFirst);
	void			MakeBankPicture(SGrassPicture* psDest, size uiPicture, int32 iEdges, bool bBlueFirst);
	void			AddBlade(SGrassPicture* psDest, size uiPicture, const SFinePattern* psTurned, const SGroundBlade* psFrom, bool bBlueFirst);
	void			AddBankBlade(SGrassPicture* psDest, size uiPicture, CDepthPicture* pcDepths, const SGroundBlade* psFrom, bool bBlueFirst);
	void			AddPixels(SGrassPicture* psDest, CBlades* pcBlades, const SGroundBlade* psFrom, SGrassBlade* psBlade, bool bBlueFirst);
	bool			IsAtEdge(const SGroundBlade* psBlade, size uiPart, int32 iEdges);
	bool			FindCrest(SGroundBlade* psBlade, size uiPicture, CDepthPicture* pcDepths, int32 iEdges);
	bool			IsGrassAt(int32 x, int32 y, int32 iHeight);
	int32			GetBankEdges(SInt32Vec2 sCell, size uiPicture);
	SInt32Vec3		GetWindPlace(SInt32Vec2 sWind);
	void			Roll(int64 iMilliseconds);
	float32			GetGust(float32 fX, float32 fY);
	void			DrawBlade(const SAreaRows* psRows, SInt32Vec2 sPlace, int32 iDepth, const SGrassPicture* psPicture, const SGrassBlade* psBlade, const SBladeLean* psLean);
};


#endif // __AREA_GRASS_H__

