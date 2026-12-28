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
#ifndef __POSE_MENDER_H__
#define __POSE_MENDER_H__
#include "GameParts.h"


//What was painted wrong in one pose or a few, found by looking at everybody in all of them, put right.  It's done after what goes wrong
//between steps, for one person from one side.
class CPoseMender
{
protected:
	EPaintedPerson	mePerson;
	bool			mbBack;
	SGamePerson*	mpsGame;

public:
	void			Init(EPaintedPerson ePerson, bool bBack, SGamePerson* psGame);

	void			Mend(void);

protected:
	CGamePixels*	GetPart(ECutPart ePart, EFigurePose ePose, int32 iStep = 0) const;
	SPoint			GetHips(EFigurePose ePose, int32 iStep) const;
	SPoint			GetHead(EFigurePose ePose, int32 iStep) const;		//From the hips.

	void			MendBack(void);										//What only some have wrong from behind, and from in front.
	void			MendFront(void);

	void			HideFists(void);									//Running, from behind: the far fist swings up past the face, and looks like a lump on the head.  It's behind it.
	void			RemoveFarStrip(void);								//The step after: a strip of the far leg that shows down the near one's side, from the hip to the knee.
	void			RemoveFloating(void);								//Bits of a top that touch nothing else of whoever it is.
	void			LowerFarShoulders(void);							//Whoever's has nothing on it is no higher than the near one, and not up by their chin.
	void			RemoveTuft(void);									//Of the towel woman's hair, behind her shoulder, in some steps.
	void			DimLoader(void);
	void			ClotheGangwoman(void);								//Skin on her jacket.
	void			RemoveOldHand(void);								//The end of the suit woman's arm that hung there before it was raised.
	void			PutBootOn(void);									//Leaning, the coat woman's only the toe of her near one: the rest of it's as she stands.
	void			MendCoatSteel(void);								//On her near shoulder it's there in every step from behind, as it is when she stands, and never on the far one.
	void			MendCrouchingShin(void);							//From behind the near shin was cut into the top in one of the two ways of crouching and lost in the other, and there was only a foot by itself.
	void			SmoothThigh(void);									//Whoever's legs are bare, walking from behind: black specks, where the hand in front of it was cut away.
	void			StripeSleeve(void);									//The lit stripe down the office woman's near one, that was painted in only some steps of her run.
	void			StripeArm(CGamePixels* pcTop, const SArmJoints* psArm, const SPoint& sHips, const SPaint& sStripe) const;
	void			MatchBoots(void);									//In every pose they're the colours they are walking.
	void			BareShins(void);									//The singer has shoes on, and was painted with boots in some poses.
	void			MatchCoat(void);									//The same, for whoever's coat was painted two colours.
	void			DyeThighs(void);									//Brown bits of the punk's trousers that were cut out with his top.  They're olive.
	void			ReddenDress(void);
	void			ReddenGown(void);									//It's one red all the way down, from behind.

	SPoint			GetNearShoulder(EFigurePose ePose, int32 iStep) const;	//From the feet.
};


#endif // __POSE_MENDER_H__

