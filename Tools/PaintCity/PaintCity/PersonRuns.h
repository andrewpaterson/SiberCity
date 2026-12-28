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
#ifndef __PERSON_RUNS_H__
#define __PERSON_RUNS_H__
#include "PersonSteps.h"


//PixelLab's animation turns whoever runs away from us to the side.  Painted over the figure they keep their backs to us and their feet on
//the way they go, so every run from behind was done so, and any walk that came out wrong.


//One of the pictures of a step that was painted, from the head's joint.
struct SPaintedStep
{
	int32	iStep;
	int32	iSheet;
	CPixels	cPixels;
};


//How well a painted step's legs, or its arms, are its guide's.
struct SStepScore
{
	float64	fScore;
	float64	fOutline;
	size	uiPainted;		//Which SPaintedStep.
};


//Each step is the best painted legs of it, and the best painted top of it or of the one that has the same arms.
class CPaintedSteps
{
protected:
	const CPaintings*		mpcPaintings;
	EPaintedPerson			mePerson;
	EGait					meGait;
	bool					mbBack;
	CPaints					mcPalette;
	CPixels					mcHead;						//From its joint, as the rest are.
	SDrawnPerson			masGuides[FIGURE_STEPS];
	SPoint					masJoints[FIGURE_STEPS];
	CListOf<SPaintedStep>	mcPainted;
	CListOf<SStepScore>		macLegs[FIGURE_STEPS];
	CListOf<SStepScore>		macTops[FIGURE_STEPS];

public:
	void			Init(const CPaintings* pcPaintings, EPaintedPerson ePerson, EGait eGait, bool bBack);
	void			Make(SPersonSteps* psDest);

protected:
	void			DrawGuides(void);
	void			TakeSheet(const SPaintedPlace& sPlace);
	CPixels			PutByHead(const CPixels& cPixels) const;
	void			ScoreStep(size uiPainted);
	float64			ScoreLegs(int32 iStep, const CPixels& cPixels) const;
	SStepScore		ScoreTop(int32 iStep, const CPixels& cPixels) const;
	bool			IsTopMine(int32 iStep, const SPoint& sAt, int32 yWaist) const;		//Whether it's the top's picture that a place is taken from, and not the legs'.
	CPixels			JoinStep(int32 iStep, const CPixels& cLegs, const CPixels& cTop) const;
	void			RemoveLoose(int32 iStep, CPixels* pcPixels, int32 yWaist) const;	//Hands and hems that hang in the air by the hips, further out than any of the figure is.
	CPixels			FinishStep(int32 iStep, const CPixels& cJoined) const;
	int32			GetWaist(int32 iStep) const;
	CPointSet		FindBox(const CPixels& cStep, CPixels* pcBox) const;
	void			PutBoxOn(SPersonSteps* psSteps, const CPixels& cFourth) const;		//The child's box on the back, which wasn't painted in all of them.
};


CTakes	FindStepTakes(const CPaintings* pcPaintings, EPaintedPerson ePerson, EGait eGait, bool bBack, int32 iSheet);
bool	HasPaintedSteps(const CPaintings* pcPaintings, EPaintedPerson ePerson, EGait eGait, bool bBack);


#endif // __PERSON_RUNS_H__

