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
#ifndef __PERSON_CUTOUT_H__
#define __PERSON_CUTOUT_H__
#include "PersonGuides.h"


//Someone from one side, in each pose that they stand still in, or are part of the way through a walk in.
struct SPersonPoses
{
	CPixels	ac[FP_Max];
};


//Which colours are of somebody's skin.
class CSkinColours
{
protected:
	CPaints	mcColours;

public:
	void	Init(EPaintedPerson ePerson, const CPixels& cHead);		//What's painted on their face, and what's drawn as skin.
	bool	Is(const SPaint& sPaint) const;
};


//Cuts someone's painted sheets, from one side, back into poses, with the arms that are raised, reaching or in pockets put on them.
class CPersonCutout
{
protected:
	const CPaintings*	mpcPaintings;
	EPaintedPerson		mePerson;
	bool				mbBack;
	CPaints				mcPalette;
	CPixels				mcHead;			//From its joint.
	CPixels				mcStanding;
	CSkinColours		mcSkin;
	SPersonPoses*		mpsPoses;
	bool				mabThere[FP_Max];

public:
	void		Init(const CPaintings* pcPaintings, EPaintedPerson ePerson, bool bBack, SPersonPoses* psDest);
	void		Cut(bool bPaintedArms = true);			//Or with the arms that are raised, reaching or in pockets as they were built, to be painted over.
	CPixels		PutArmsOver(const SDrawnPerson& sBuilt, const SDrawnPerson& sBase, const CPixels& cBase) const;	//What was painted over one figure with the arms of another, which is the same but for them.
	CPixels		SwapArms(EFigurePose ePose, EFigurePose eBase) const;				//A painted pose with another's arms on it, once they're cut.
	CPixels		PaintLike(const CSlotMap& cSlots, const CPixels& cPixels) const;		//A built figure in the colours the standing one was painted in, each of its clothes by how light it is.

protected:
	bool		Is(EPaintedPerson ePerson) const;
	void		Put(EFigurePose ePose, const CPixels& cPixels);
	float64		GetLeastOutline(void) const;
	void		TakePose(const SPaintedPlace& sPlace, const SBestCell& sCell);
	CPixels		PutByHead(EFigurePose ePose, const CPixels& cPixels) const;			//Moved to where its head is the finished one's place, and with nothing of its own head left round that.
	void		LightenFeet(void);
	void		PutHeadOn(EFigurePose ePose);
	void		CleanCoats(void);
	void		RemoveRoundHead(EFigurePose ePose, CPixels* pcPixels, int32 iLess) const;
	void		HangCoat(CPixels* pcPixels) const;									//The coat hangs between the legs, and doesn't cling to them.
	void		HangCoatRow(CPixels* pcPixels, int32 y, int32 xLeft, int32 xRight) const;
	CPixels		TakeBox(EFigurePose ePose, EFigurePose eBase, int32 xFrom, int32 yFrom, int32 xTo, int32 yTo) const;	//Those of one pose's pixels that are in a box, put where they'd be in another.
	void		MatchSuitFront(void);
	void		MatchSuitBack(void);
	void		PutArmsOn(EFigurePose ePose, EFigurePose eBase);
	void		PaintArms(CPixels* pcArms, const CSlotMap& cSlots, const CSlotMap& cBaseSlots, const CPixels& cPixels) const;
	void		PaintArmLights(CPixels* pcArms, const CSlotMap& cSlots, const CSlotMap& cBaseSlots, const CPixels& cPixels) const;
	void		RemoveThinLines(CPixels* pcPixels, const CPixels& cBuilt, const CPointSet& cChanged) const;
	void		TakePaintedArms(void);
	void		TakeLap(void);														//Sitting with their hands in their lap, if they've been painted that way.
	bool		IsArmKept(EFigurePose ePose, const CPixels& cPixels) const;			//Whether the arm's still where it was built, and not back where it is on the body it was put on.
	void		TakeFalls(void);													//Going down, the best of each.
	void		LieDown(void);
	void		Finish(EFigurePose ePose);
	void		PaintLying(CPixels* pcPixels) const;
};


SPaint	NearestOf(EPaintedPerson ePerson, SPaint sPaint, const CPaints& cPalette);		//Of their colours; for a rust shirt over brown skin, of whichever of the two it is.
void	PaintNearest(CPixels* pcPixels, EPaintedPerson ePerson, const CPaints& cPalette);
void	DimBoots(CPixels* pcPixels, EPaintedPerson ePerson);							//Nothing's lit on the feet.
void	DimHands(CPixels* pcPixels);													//A hand that was painted as if it's all lamp.
bool	IsClose(EPaintedPerson ePerson);												//In close clothes, which come back with the legs further apart than their guide.
bool	IsInCoat(EPaintedPerson ePerson);
CPixels	MendPerson(EPaintedPerson ePerson, bool bBack, const CPixels& cPixels, const SPoint& sHead, int32 yTop);		//What was painted wrong of one person, put right by colour, from their head's joint and how high its top is from that, so that it's the same in every pose.


#endif // __PERSON_CUTOUT_H__

