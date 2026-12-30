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
#ifndef __GAME_PARTS_H__
#define __GAME_PARTS_H__
#include "PartCutter.h"


#define PERSON_FRAMES	(FP_Max - 2 + 2 * FIGURE_STEPS)		//Each pose that's stood still in, and then each step of a walk and of a run.


//Whose colour a pixel of a part is.
enum EPaintWhose
{
	PW_Own,			//Its own.
	PW_Skin,		//Whoever wears it.
	PW_Hair,

	PW_Max,
};


struct SGamePaint
{
	SPaint	sPaint;
	uint8	uiWhose;	//EPaintWhose.
	int32	iNear;		//128 is as near as its joint.
};


typedef CPixelMap<SGamePaint>	CGamePixels;


//Where the hips are from the feet, and the head from the hips.
struct SGameJoints
{
	SPoint	sHips;
	int32	iHips;		//How much nearer they are.
	SPoint	sHead;
	int32	iHead;
};


//One of someone's pictures, as the game puts it together.  The head's only there in the first standing one and lying: it's the same in the rest.
struct SGameFrame
{
	CGamePixels	ac[CP_Max];		//Each from its own joint: the feet for the legs, and the hips for the top and what's on the back.
	SGameJoints	sJoints;
};


//Everything that's drawn of someone from one side.
struct SGamePerson
{
	SGameFrame	as[PERSON_FRAMES];

	SGameFrame*			Get(EFigurePose ePose, int32 iStep = 0);
	const SGameFrame*	Get(EFigurePose ePose, int32 iStep = 0) const;
};


//Makes what the game draws someone from out of what they were cut into.
class CGameParts
{
protected:
	const CPaintings*	mpcPaintings;
	EPaintedPerson		mePerson;
	bool				mbBack;
	float64				mfTurn;
	SPaint				msSkin;

public:
	void		Init(const CPaintings* pcPaintings, EPaintedPerson ePerson, bool bBack, float64 fTurn = 0);
	void		MakeFrame(SGameFrame* psDest, SCutPerson* psCut, EFigurePose ePose, int32 iStep, bool bHead) const;		//psCut's changed.  From step 1, or 0 for a pose.
	void		TakeFallenHead(SCutPerson* psDest, const CNearPixels& cTop, EFigurePose ePose, int32 iNeck) const;		//The one they were painted with, wherever that is, so that anybody's goes there.
	void		PartJacket(SCutPerson* psDest) const;
	void		MoveCrumbs(SCutPerson* psDest) const;
	void		CutWhole(SCutPerson* psDest, const CPixels& cPixels, EFigurePose ePose) const;	//Lying or falling, Cut by which of the model each pixel's over.

protected:
	bool		IsGang(void) const;
	void		OpenCollar(SCutPerson* psCut) const;											//A collar that stands up behind the head was cut with it.
	void		PutShavedHeadOn(SCutPerson* psCut, const CNearPixels& cCollar) const;			//Their head's whole under it, as a shaved one is, for when they've another's jacket on.
	void		BrightenHands(SCutPart* psTop) const;											//All that's in the skin's own hue on their arms, whatever its light, is made like the rest.
	void		FillFists(const SCutPart* psTop, CNearPixels* pcHands, CPointSet* pcFists) const;	//Gaps in a gang's fists.
	CSlotMap	FindHeadPaints(const CNearPixels& cHead, const SPoint& sHead, EFigurePose ePose) const;	//What's skin and what's hair of a painted head, by its model's.
	void		SpreadFace(const CNearPixels& cHead, CSlotMap* pcWhose) const;					//Skin that was painted past where the model's hat or hair begins.
	CPointSet	FindMissed(const CNearPixels& cPixels, bool bHead, const CPointSet& cSkin) const;	//Skin that was painted where the model has none.
	bool		IsHanging(const SPaint& sPaint) const;											//Whether it's hair that hangs down their back, and not their clothes.
	CSlotMap	FindWhose(const SCutPerson* psCut, ECutPart ePart, EFigurePose ePose) const;
};


int32		GetGameNear(float64 fNear, int32 y);		//Of a pixel that far below the feet's place: 0 is as near as they are.
int32		ClampNear(int32 iNear);						//As it's kept.
SGameJoints	GetPlace(const SFloat64Vec3& sFrom, bool bBack, float64 fTurn = 0);	//sHips and iHips of anything.
bool		IsCutWhole(EFigurePose ePose);						//Whether they were painted whole in it: lying, or going down.
EFigurePose	GetFramePose(int32 iFrame);
int32		GetFrameStep(int32 iFrame);					//From 1, or 0 for a pose.
int32		FindFrame(EFigurePose ePose, int32 iStep);
void		LendPose(SGamePerson* psPerson, EFigurePose ePose, EFigurePose eFrom, bool bLegs);		//Its legs, or its top and pack.
void		LendPoses(SGamePerson* psPerson, EPaintedPerson ePerson, bool bBack, bool bLap);	//Poses that came out wrong, with the top or the legs that the same person has in another.  bLap if they've been painted sitting again.


#endif // __GAME_PARTS_H__

