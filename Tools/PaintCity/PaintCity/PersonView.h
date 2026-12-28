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
#ifndef __PERSON_VIEW_H__
#define __PERSON_VIEW_H__
#include "PaintedEveryone.h"


#define LOOK_FOLDER		PEOPLE_PAINTED_FOLDER "made/"		//Pictures to look at.  It isn't kept.


//Somebody's head on another's top and another's legs.
struct SMixedPerson
{
	EPaintedPerson	eHead;
	EPaintedPerson	eTop;		//And what's on their back.
	EPaintedPerson	eLegs;		//Which are the top's own, if it's all one with its skirt.

	EPaintedPerson	GetLegs(void) const;
};


typedef CListOf<CPixels>	CViewRow;		//Pictures of people, side by side.
typedef CListOf<CViewRow>	CViewRows;


//How much of each picture's shown, and how big.
struct SViewCell
{
	int32	iScale;
	int32	iWide;
	int32	iHigh;
	int32	xFrom;
	int32	yFrom;
};


//Puts people together out of their parts as the game does.
class CPeopleViewer
{
protected:
	const SGamePerson	(*maasGame)[PAINTED_SIDES];		//By EPaintedPerson.
	int32				maiFaces[PN_Max];		//What each face's percentages are of.

public:
	void		Init(const CPaintings* pcPaintings, const SGamePerson (*aasGame)[PAINTED_SIDES]);

	CPixels		Draw(EPaintedPerson ePerson, EFigurePose ePose, int32 iStep, bool bBack) const;		//In their own things.  iStep's from 1 if they walk or run, or 0.
	CPixels		Draw(const SMixedPerson& sPerson, EFigurePose ePose, int32 iStep, bool bBack, const SPaint* psSkin = NULL, const SPaint* psHair = NULL) const;		//In another skin and hair, or the head's own skin and everything's own hair.

protected:
	void		AddPart(CGamePixels* pcDest, EPaintedPerson ePerson, ECutPart ePart, const SGameFrame* psFrame, const SPoint& sAt, int32 iNear, const SPaint* psSkin, const SPaint* psHair) const;
};


CPaintedEveryone*	MakeEveryone(bool bMended);			//NULL if what's painted can't be read, and it says so.
void				ForgetEveryone(CPaintedEveryone* pcEveryone);
SMixedPerson		Alone(EPaintedPerson ePerson);		//With nothing of anybody else's.
bool				FindPeople(CListOf<EPaintedPerson>* pcDest, int iNames, char** aszNames);		//Everybody if there are no names.  False if there's nobody of a name, and it says so.
bool				IsOnFoot(EFigurePose ePose);		//Whether it's got the legs of a walk or a run.
int32				GetShownStep(EFigurePose ePose);	//The step that a pose is shown in: 1 if it's got legs that walk, and otherwise 0.
bool				MakeFolder(const char* szFolder);		//If there isn't one yet.  False if it can't be.
bool				SaveView(const CViewRows& cRows, const char* szName, const SViewCell& sCell);		//In LOOK_FOLDER.  False if it can't be, and it says so.
bool				SaveInLines(const CViewRow& cRow, int32 iAcross, const char* szName, const SViewCell& sCell);


#endif // __PERSON_VIEW_H__

