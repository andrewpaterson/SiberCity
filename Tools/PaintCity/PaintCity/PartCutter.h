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
#ifndef __PART_CUTTER_H__
#define __PART_CUTTER_H__
#include "PersonGuides.h"
#include "PersonModel.h"


#define NEAR_REACH	2		//How far from the model what was painted is looked for: a pose, which was painted over it.
#define FAR_REACH	3		//And a step.
#define FACE_LOW	5		//How far under its joint a face goes.


//One part of someone who was painted, with what's hidden of it filled in, and which of it is skin.
struct SCutPart
{
	CNearPixels	cPixels;
	CPointSet	cSkin;
};


struct SCutPerson
{
	SCutPart	as[CP_Max];
	SPoint		sMoved;		//How far they were painted from where they should have been, if they're lying.
	SPoint		sHead;		//Where the head's joint is.
};


extern const ECutPart	gaeCutOrder[CP_Max];		//Which goes first where two are as near as each other.


//Cuts someone who was painted into head, top, legs and pack.
class CPartCutter
{
protected:
	EPaintedPerson	mePerson;
	bool			mbBack;
	float64			mfTurn;			//How far they're turned from the way they'd face.
	bool			mbAtWork;
	int32			miReach;
	SPoint			msHead;			//Where its joint is.
	int32			myLow;			//Everything below this is legs.
	CPixels			mcPixels;		//What was painted.
	CPixels			mcOwnHead;		//The finished head, from its joint.
	CPixels			mcHead;			//And that on the picture.
	CPointSet		mcSwung;		//What of the head is hair with none of them behind it, from its joint.
	SPersonModel	msModel;		//Put where what was painted is.
	CSeenPixels		mcSeen;
	CSlotMap		mcParts;		//ECutPart of each pixel of mcPixels.
	CPaints			mcPalette;
	CPaints			mcSkins;		//Colours of the model's.
	CPaints			mcTops;
	CPaints			mcLegs;
	CPaints			mcHeads;
	CPaints			mcLit;			//A lamp's, if it isn't red or amber.
	CPaints			mcCloth;		//The top's, but for skin.
	SCutPerson*		mpsDest;

public:
	void		Init(const CPaintings* pcPaintings, EPaintedPerson ePerson, bool bBack, float64 fTurn = 0);
	void		CutPose(SCutPerson* psDest, const CPixels& cPixels, EFigurePose ePose);
	void		CutStep(SCutPerson* psDest, const CPixels& cPixels, EFigurePose ePose, int32 iStep);		//From 1.
	bool		IsOwnHead(const SPoint& sAt) const;														//From its joint: whether their head was painted there.
	bool		IsSwungHair(const SPoint& sAt) const;													//The same: whether it's hair that's swung out from them.
	void		CutTurned(SCutPerson* psDest, const CPixels& cPixels, EFigurePose ePose, int32 iFrame = 0);					//Their head's whatever was painted where the model's is.

protected:
	void		TakeHead(const CPixels& cPixels, const SPersonModel& sModel, bool bChin);
	void		TakeHair(const CPixels& cPixels, const SPersonModel& sModel);
	void		Cut(SCutPerson* psDest, const CPixels& cPixels, const SPersonModel& sModel, const SPoint& sHead, const SPoint& sMoved, int32 iReach);
	void		StartCut(const CPixels& cPixels, const SPersonModel& sModel, const SPoint& sMoved);
	bool		IsPart(const SPoint& sAt, ECutPart ePart) const;
	bool		IsByPart(const SPoint& sAt, ECutPart ePart) const;		//Whether it's what's seen of the model beside it.
	bool		IsNearHead(const SPoint& sAt, int32 iMost) const;
	CPoints		GetPart(ECutPart ePart) const;
	void		FindParts(void);										//Each pixel's by what of the model it's nearest and most like.
	bool		IsHead(const SPoint& sAt, const SPaint& sPaint, const CPaints& cFace) const;
	ECutPart	FindNearestPart(const SPoint& sAt, const SPaint& sPaint) const;
	void		SpreadParts(void);										//What's further out than any of the model is of whatever it's joined to.
	void		FixPack(void);
	void		FixBand(void);
	void		SmoothParts(void);										//One pixel among others' is theirs.
	void		FixHair(void);
	void		FixHem(void);
	void		FixWaist(void);
	void		FixScraps(void);
	bool		IsHand(const SPaint& sPaint) const;
	void		FillParts(void);
	bool		IsSkin(const SPoint& sAt, const SPaint& sPaint, ECutPart ePart) const;
	void		RemoveBits(void);										//Bits of a part that touch no more of it go with what they're beside, or go.
	void		FindRestOfHands(void);
	void		DarkenByHead(void);
	void		PutFaceOn(void);
	void		FillHidden(void);
	SPaint		GetHidden(const CNearPixels& cSeen, ECutPart ePart, const SPixelOf<SNearPaint>& s, ECutPart eOver) const;
	void		KeepSkin(void);
};


#endif // __PART_CUTTER_H__

