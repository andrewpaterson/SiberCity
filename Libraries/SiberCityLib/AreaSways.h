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
#ifndef __AREA_SWAYS_H__
#define __AREA_SWAYS_H__
#include "BaseLib/HashMapPrimitiveTemplate.h"
#include "CityAir.h"
#include "CityArea.h"
#include "FlowerBeds.h"
#include "HangingThings.h"
#include "HedgePieces.h"
#include "SmallPlants.h"
#include "SwayPicture.h"


#define SWAY_PARTS		4		//The most game cells that one of these stands in, each with a prop of its own.
#define SWAY_FOLDER		"Layers"


//How far a kind is made, which it is when the first of it is seen.
enum ESwayMade
{
	SKM_No,
	SKM_Read,
	SKM_Made,
};


//Where its layers are from.
enum ESwayFrom
{
	SWF_Files,		//PaintCity's: a tree's.
	SWF_Hanging,	//They're cut out of its own pictures by CHangingCutter,
	SWF_Plant,		//by CPlantCutter,
	SWF_Bed,		//by CBedFlowerCutter,
	SWF_Hedge,		//or by CHedgeCutter.
};


//Something that the wind moves, in all its turns: a tree in one of its healths, a prop with something that hangs, a small plant, a bed of flowers or a piece of a hedge.
struct SSwayKind
{
	uint16			uiProp;		//Its first.
	bool			bBare;
	ESwayFrom		eFrom;
	size			uiPlant;	//Which small plant it is, for SWF_Plant.
	ESwayMade		eMade;
	CSwayPlaces		cPlaces;	//What's in its files, only while it's SKM_Read.
	CColourPicture	cSheet;
	CSwayView		acViews[SWAY_TURNS];
};


//One of them that's on the area.
struct SAreaSway
{
	SSwayKind*		psKind;
	SInt32Vec3		sCell;		//The first game cell that it stands in, and its level from the ground's.
	uint8			uiTurn;
	size			auiShown[SWAY_PARTS];	//Which of what's shown on the area its props are.  The last of them is drawn over the others.
	int32			iShown;
	SInt32Vec2		sFrom;		//Where its picture is from the last one's, and
	int32			iNear;		//how much nearer the corner of its depths is.
	CSwaySprings	cSprings;
	CSwayPicture	cPicture;
	CRunPicture		cRuns;
	bool			bBegun;		//It has springs.
};


//What the wind moves in an area.  It's drawn anew each time, and stands in for its props' own pictures.
//
//A large tree has a prop in each of four game cells, with a quarter of its picture each.  Those aren't drawn, and the whole tree is in place of the
//nearest, wherever nothing that's already there is nearer.
class CAreaSways
{
protected:
	CCityGrid*						mpcGrid;		//Not held, nor is
	CPictureStore*					mpcStore;		//this.
	CChars							mszFolder;
	CArrayTemplatePtr<SSwayKind>	mapsKinds;		//Those that there are pictures of, and then those that hang.
	CArrayTemplate<int32>			maiKinds;		//Which each prop is a part of, or -1.
	CArrayTemplatePtr<SAreaSway>	mapsSways;
	CHashMapPrimitiveTemplate<uint64, uint32>	mcPlaces;	//Which of those is where, by GetSwayKey.
	CRunPicture						mcNothing;
	CCityAir*						mpcAir;			//While they're being drawn, and
	int64							miMilliseconds;
	bool							mbBlueFirst;

public:
	void		Init(CCityGrid* pcGrid, CPictureStore* pcStore, const char* szPictures);
	void		Kill(void);

	void		Find(Ptr<CCityArea> pArea, CCityThreads* pcThreads);
	void		Choose(Ptr<CCityArea> pArea, CCityAir* pcAir, int64 iMilliseconds, CCityThreads* pcThreads);

	size		NumKinds(void) const;
	size		NumSways(void) const;
	SAreaSway*	GetSway(size uiSway);

	void		MakeKind(size uiKind);
	void		DrawSway(size uiSway);

protected:
	void			AddKind(const char* szName);
	void			AddShown(CCityArea* pcArea, size uiShown);
	SAreaSway*		FindSway(SSwayKind* psKind, SInt32Vec3 sCell, uint8 uiTurn);
	void			DropUnseen(void);
	void			KillSway(SAreaSway* psSway);
	void			Place(CCityArea* pcArea, SAreaSway* psSway);
	SInt32Vec2		GetPart(uint16 uiProp, uint8 uiTurn);
	void			AddKind(uint16 uiProp, bool bBare, ESwayFrom eFrom, size uiPlant, int32 iParts);
	void			CutOwn(SSwayKind* psKind, uint8 uiTurn);
	void			ReadKind(SSwayKind* psKind);
	void			SetDepths(SSwayKind* psKind, uint8 uiTurn);
	SFloat32Vec2	GetStir(SInt32Vec3 sPlace);
	SInt32Vec3		GetHedgeEnd(SInt32Vec3 sCell, SInt32Vec2 sEnd);
	int32			GetFeltHeight(SInt32Vec3 sCell, int32 iHigh);
};


#endif // __AREA_SWAYS_H__

