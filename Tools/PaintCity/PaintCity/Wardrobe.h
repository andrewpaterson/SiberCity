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
#ifndef __WARDROBE_H__
#define __WARDROBE_H__
#include "FigurePoses.h"


//What someone's put together from.
enum EWardrobeSlot
{
	WS_Legs,
	WS_Middle,
	WS_Top,
	WS_Pack,
	WS_Head,

	WS_Max,
};


//A point on a ball: which way it faces, and where it is, by the figure it's on.
struct SFigurePoint
{
	SFloat64Vec3	n;
	SFloat64Vec3	p;
	float64			fAlong;
	uint16			uiBone;
	uint8			uiTag;
};


//Who wears a garment, and how they're standing.
struct SWearer
{
	const SFigureBuild*	psBuild;
	const SFigureLegs*	psLegs;
	const SFigureArms*	psArms;
	bool				bLaid;		//A head on someone who's lying on their back.
};


typedef void (*GarmentMaker)(CFigure* pcFigure, const SWearer* psWearer);
typedef uint8 (*GarmentMarker)(const SWearer* psWearer, const SFigurePoint* psPoint);						//Another tag for a point, or BT_None to leave it.
typedef bool (*GarmentKeeper)(const SWearer* psWearer, uint16 uiBone, const SFloat64Vec3& p);				//Whether a ball's surface is there.


//One thing to wear, as balls over a figure's joints.
struct SGarment
{
	const char*		szName;
	GarmentMaker	fMake;
	GarmentMarker	fMark;		//Or NULL.
	uint8			uiShin;		//What a middle has on the shins under it.
	GarmentKeeper	fKeep;		//Or NULL.
};


//A slot's garments.  The first of them are what people wear, in the order of its styles in the game.
struct SWardrobe
{
	const char*		szName;
	const SGarment*	asGarments;
	int32			iGarments;
	int32			iStyles;
};


const SWardrobe*	GetWardrobe(EWardrobeSlot eSlot);
const SGarment*		FindGarment(EWardrobeSlot eSlot, const char* szName);		//NULL if there isn't one.


extern const SWardrobe	gsHeads;
extern const SWardrobe	gsTops;
extern const SWardrobe	gsMiddles;
extern const SWardrobe	gsLegsWorn;
extern const SWardrobe	gsPacks;


//What garments are cut from.
struct SBodyCut
{
	float64	fWide;
	float64	fDeep;
	float64	fWaist;
	uint8	uiTag;
	float64	fLow;		//How far up the trunk it's from and to.
	float64	fHigh;
	float64	fCollar;	//Its radius, or 0 for none.
};


struct SSleeveCut
{
	float64	fShoulder;	//Radii.
	float64	fElbow;
	float64	fWrist;
	uint8	uiTag;
	float64	fTo;		//How far down the forearm it goes, or as far short of the elbow as it's below 0.
	uint8	uiHand;
	float64	fHand;
};


void	MakeBody(CFigure* pcFigure, const SWearer* psWearer, const SBodyCut& sCut);
void	MakeSleeves(CFigure* pcFigure, const SWearer* psWearer, const SSleeveCut& sCut);
void	MakeSeat(CFigure* pcFigure, const SWearer* psWearer, uint8 uiTag, float64 fWide = 0, float64 fDeep = 0, float64 fHigh = .34);
void	MakeThighs(CFigure* pcFigure, const SWearer* psWearer, float64 fHip, float64 fKnee, uint8 uiTag = BT_Cloth, float64 fTo = 1.05, uint8 uiBare = BT_Skin);
void	MakeBareThighs(CFigure* pcFigure, const SWearer* psWearer);
void	MakeSkirt(CFigure* pcFigure, const SWearer* psWearer, float64 fRadius, float64 fLow, float64 fFlare, float64 fWaist = 0);	//Hangs from the hips over both legs, down to fLow of the way to the knees and beyond.
float64	GetUpTrunk(const SWearer* psWearer, const SFloat64Vec3& p);		//0 at the hips and 1 at the shoulders.
bool	IsInFront(const SFigurePoint* psPoint, float64 fHalf);			//Down the middle of the front, half as wide as that.
bool	IsBelt(const SWearer* psWearer, const SFloat64Vec3& p);
uint8	MarkMesh(const SFloat64Vec3& p);									//Mesh, with skin seen between.


#endif // __WARDROBE_H__

