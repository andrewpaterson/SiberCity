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
#ifndef __PERSON_STEPS_H__
#define __PERSON_STEPS_H__
#include "PersonCutout.h"


#define STEPS_NOTE	600


enum EGait
{
	GT_Walk,
	GT_Run,

	GT_Max,
};


//Someone going along, from one side: the pictures of their walk or their run.
struct SPersonSteps
{
	CPixels	ac[FIGURE_STEPS];
	char	szNote[STEPS_NOTE];		//Which of them are worth a look, or nothing.
};


//Someone's walk or run, as PixelLab's animation of their first step made it, cleaned.
class CAnimatedSteps
{
protected:
	const CPaintings*	mpcPaintings;
	EPaintedPerson		mePerson;
	EGait				meGait;
	bool				mbBack;
	CPaints				mcPalette;
	CPixels				mcFirst;		//The picture that they were animated from.
	CPixels				mcHead;			//The finished head as it is in that, but for what's in front of it.
	SPoint				msJoint;		//The head's, on their whole picture, in that.
	SPoint				msMoved;		//How far that was moved from their whole picture.
	int32				miHeadTop;		//The finished head's, from its joint.
	int32				mxLeft;			//Of mcHead.
	int32				mxRight;
	int32				myTop;
	int32				myLow;
	int32				myMiddle;
	int32				miStep;			//The one that's being cleaned, from 1.
	SPoint				msOff;			//How far its head is from where it was in the first.
	int32				miCost;			//And how different it is from that, for all its pixels together.

public:
	bool		Init(const CPaintings* pcPaintings, EPaintedPerson ePerson, EGait eGait, bool bBack);		//False if they weren't animated.
	void		Clean(SPersonSteps* psDest);

protected:
	bool		IsPose(EPaintedPerson ePerson, EGait eGait, bool bBack) const;
	void		GetName(char* szDest) const;
	CPixels		CleanStep(const CPixels& cPainted);
	void		FindHead(const CPixels& cPixels);
	bool		IsHead(const SPoint& sAt) const;
	void		RemoveGrown(CPixels* pcPixels) const;							//What's grown out of the head since the first picture.
	bool		IsGrowth(const CPixels& cPixels, const CPointSet& cPiece) const;
	void		PutHeadOn(CPixels* pcPixels) const;
	void		LowerSuitman(CPixels* pcPixels);
	void		RemoveHair(CPixels* pcPixels) const;
	void		DarkenFists(CPixels* pcPixels) const;							//That were painted white.
	void		RemoveThreads(CPixels* pcPixels) const;							//Of outline with nothing left inside them, about the head.
	void		RemoveWisps(CPixels* pcPixels) const;
	CPixels		LevelHead(const CPixels& cPixels) const;						//With their head as high as the figure's is.  The animations stretch the legs of whoever's on one foot, so it's from the thighs that rows go, and to them that they're added.
	void		AddNote(char* szNote, const CPixels& cPixels) const;
};


EFigurePose	GetGaitPose(EGait eGait);
void		AppendNote(char* szNote, const char* szText);		//With a comma between them.


#endif // __PERSON_STEPS_H__

