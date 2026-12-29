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
#ifndef __PART_MENDER_H__
#define __PART_MENDER_H__
#include "LimbPaints.h"


struct SSkirt;


#define GAITS			2
#define NOT_NEAR		-999


typedef CPixelMap<int32>	CNearMap;


//What goes wrong between one step of a walk or a run and the next, put right in one person's parts.
class CPartMender
{
protected:
	EPaintedPerson	mePerson;
	SGamePerson*	mapsGame[FIGURE_SIDES];					//From in front, and from behind.
	SLimbSteps*		mpsPainted;								//Where their limbs were painted, of each gait from each side.
	SLimbSteps*		mpsLowered;								//Walking, from behind, with the arms lowered, as they're to be.
	bool			mbBareHands;
	bool			mbBack;									//The side that's being mended.
	SGamePerson*	mpsGame;

public:
	void	Init(EPaintedPerson ePerson, SGamePerson* psFront, SGamePerson* psBack);
	void	Kill(void);

	void	Mend(const CPointSet* acNecks, const CPointSet* acHung, CNearMap* acBacks);		//One of each for each side.  acNecks are the places below the head that anybody's of that build covers, from its joint, and what's put in acBacks is how near the trunk is there.

protected:
	const SLimbSteps*	GetPainted(int32 iGait) const;
	const SLimbSteps*	GetShown(int32 iGait) const;
	CGamePixels*		GetPart(int32 iGait, int32 iStep, ECutPart ePart) const;
	SPoint				GetTopAt(int32 iGait, int32 iStep) const;			//Where its joint is on the figure's picture.
	int32				GetTopNear(int32 iGait, int32 iStep) const;
	uint32				FindBareArms(void) const;							//LIMB_BITs of the halves of the figure's arms that are bare or in mesh.
	void				MendSide(void);

	void				MakeSkirt(const SSkirt* psSkirt);					//It's in one piece however long the stride is, of one cloth from the waist to the hem.
	void				MakeSkirtStep(const SSkirt* psSkirt, const SLimbFigure* psFigure, const SLimbSamples& sSamples, CGamePixels* pcLegs);
	void				FillHips(void);										//What a top hides of somebody's trousers, which shows under a shorter one: in their own cloth, by how the light falls on the figure, and with no skin.
	void				FillHipsStep(int32 iGait, int32 iStep);

	void				MakeArms(void);										//Bare arms made whole, of one size and one skin in every step; and from behind, walking, with the near arm hanging lower.
	void				MakeArmsOf(int32 iGait, uint32 uiArms, uint32 uiBare);
	void				RemoveArms(CGamePixels* pcTop, const CLimbPixels& cPainted, const SLimbFigure* psPainted, const CLimbSample& cBody, uint32 uiArms, uint32 uiBare) const;
	void				PutArms(CGamePixels* pcTop, const CLimbPixels& cPainted, const CLimbPixels& cShown, const SLimbFigure* psShown, const SLimbSamples& sSamples, uint32 uiArms, const SPoint& sAt, int32 iNear) const;

	void				MendHands(void);									//A top without scraps of what's under it, with skin only where the figure has some, and a bare hand that's of one shape and one colour in every step.
	void				RemoveScraps(CGamePixels* pcTop, const CPointSet& cFigure, const CPointSet& cBare, int32 yWaist) const;
	void				RemoveBrown(CGamePixels* pcTop, const CPointSet& cBare) const;
	void				PutHand(CGamePixels* pcTop, const CLimbPixels& cFigure, const CPointSet& cHand, const SPoint& sAt, int32 iNear) const;
	void				RemoveOldHand(CGamePixels* pcTop, const CPointSet& cFigure, const CPointSet& cHand, const CPointSet& cBare) const;

	void				MendTrunk(void);									//A top's chest or back, painted the same in every step, out of the one that it came out best in; and nothing sticks out of it in only some of them.
	void				MendTrunkOf(int32 iGait);
	void				MendSame(ELimb eLimb, int32 iGait, const int32* aiSteps, int32 iSteps);		//One that's to be the same in every step.

	void				RemoveLoose(void);									//Bits of a top that hang on nothing where the figure has none, and bits of a hand that were cut into the legs.
	void				RemoveLooseTop(CGamePixels* pcTop, const CLimbPixels& cFigure, const SPoint& sAt, uint32 uiBare) const;
	void				RemoveLowered(int32 iStep, const SLimbSamples& sLegs);	//Where the hand was before the arm was lowered.
	void				ClotheLegs(CGamePixels* pcLegs, const CLimbPixels& cFigure) const;		//Skin that isn't the figure's is cloth, or goes.

	bool				IsTrunk(int32 iGait, int32 iStep, const SPoint& sAt) const;	//Whether a top's pixel, from where the feet are, is of the trunk and not of an arm.
	void				MendNeck(const CPointSet& cNeck);					//What's about anybody's neck doesn't come and go, as the head's always the same distance above it.
	void				MendNeckOf(int32 iGait, const CPointSet& cNeck);
	void				MendChest(void);									//What shows of somebody's neck and chest in an open collar is skin, so that it's their colour whoever has the top on.  Not if the top's own cloth is near skin's colour.
	void				FindBack(CNearMap* pcBack, const CPointSet& cNeck) const;
};


EFigurePose			GetMendedGait(int32 iGait);						//0 is walking.
bool				IsWhole(EPaintedPerson ePerson);				//In a tight suit, mesh or gang clothes: walks and runs from behind are made whole out of one picture of each limb.
bool				HasSkirt(EPaintedPerson ePerson);
CListOf<CPointSet>	GetBits(const CPointSet& cPoints);				//Those that touch, at corners too, the biggest last.
void				RemoveBits(CGamePixels* pcPixels, size uiLeast);	//Those with fewer pixels than that, unless it's the biggest.
bool				IsAnyNear(const CLimbPixels& cPixels, const SPoint& sAt, int32 iMost, uint32 uiLimbs);
void				HangHair(CGamePixels* pcHead, const CNearMap& cBack);	//Hair that hangs below the neck is in front of the back and the shoulders, whatever's on them, and behind an arm that's raised to it.


#endif // __PART_MENDER_H__

