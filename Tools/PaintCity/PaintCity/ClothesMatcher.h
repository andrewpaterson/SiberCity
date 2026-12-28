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
#ifndef __CLOTHES_MATCHER_H__
#define __CLOTHES_MATCHER_H__
#include "GameParts.h"
#include "PaintedFigure.h"
#include "PixelWork.h"


//What's compared, and put right by itself.
enum EMatchedClothes
{
	MC_Legs,		//Trousers or a skirt, down to the boots.
	MC_NearSleeve,
	MC_FarSleeve,
};


//Some poses were painted with trousers or a sleeve of another colour, or much lighter.  Those are given the shades that are walked in,
//from dark to light, for one person from one side.  What's steel or lit is left as it is.
class CClothesMatcher
{
protected:
	EPaintedPerson	mePerson;
	bool			mbBack;
	SGamePerson*	mpsGame;
	bool			mbPale;			//The clothes are as pale as steel, so what's pale isn't steel.

public:
	void			Init(EPaintedPerson ePerson, bool bBack, SGamePerson* psGame);

	void			Match(void);

protected:
	void			MatchOne(EMatchedClothes eClothes);
	CPoints			FindClothes(EMatchedClothes eClothes, int32 iFrame) const;
	bool			IsSteel(const SPaint& sPaint) const;
	bool			IsOnArm(const SPaintedPose* psPose, EMatchedClothes eClothes, const SPoint& sAt) const;	//Below the shoulder.
	CPaints			TakePaints(EMatchedClothes eClothes, EFigurePose ePose) const;		//Of every step, if it has any, so that they're all changed or none is.
	void			Shade(CGamePixels* pcPart, const CPoints& cPoints, const CPaints& cPaints) const;
	void			Tint(CGamePixels* pcPart, const CPoints& cPoints, const CPaints& cPaints) const;
};


#endif // __CLOTHES_MATCHER_H__

