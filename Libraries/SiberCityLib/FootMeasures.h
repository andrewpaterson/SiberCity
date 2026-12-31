/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __FOOT_MEASURES_H__
#define __FOOT_MEASURES_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec2.h"


class CFootPaths;


#define FOOT_FAR_NONE	0xffff
#define FOOT_MEASURES	64		//Places that how far it is from is kept for.
#define FOOT_WITHINS	8192	//Answers to whether somewhere's near enough that are kept.


//How far it is on foot from one game cell to every other.
struct SFootMeasure
{
	CArrayTemplate<uint16>	auiFar;		//Game cells, FOOT_FAR_NONE where there's no way.
	SInt32Vec2				sFrom;
	uint32					uiUsed;		//When it last was, 0 if nothing's been measured.
};


//How far it is on foot: from somewhere to everywhere else, of which the last few that were asked for are kept, and whether somewhere's within so far, of which
//the answers are.  Several of the city's threads may ask IsWithin at once.
class CFootMeasures
{
protected:
	CFootPaths*						mpcPaths;		//Whose it is.  It has this.
	CArrayTemplate<SFootMeasure>	masMeasures;	//FOOT_MEASURES of them, the last that were asked for.
	SFootMeasure*					mpsMeasured;	//The one that GetMeasured is of.
	uint32							muiMeasured;	//How many times any was asked for.
	CArrayTemplate<uint64>			mauiWithin;		//FOOT_WITHINS answers with what was asked (GetWithinAsked), each where its hash puts it, over whichever was there.

public:
	void			Init(CFootPaths* pcPaths);
	void			Kill(void);

	void			Make(void);
	void			Forget(void);

	void			Measure(SInt32Vec2 sFrom);
	void			Measure(CArrayTemplate<SInt32Vec2>* pasFrom, size uiFrom);
	uint16			GetMeasured(SInt32Vec2 sTo);

	bool			IsWithin(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iCells);

protected:
	SFootMeasure*	Find(SInt32Vec2 sFrom);
	SFootMeasure*	Take(SInt32Vec2 sFrom);

	void			MeasureTogether(CArrayTemplate<SFootMeasure*>* papsMeasures);
	static void		RunJob(void* pvJob);
	void			Fill(SFootMeasure* psMeasure, uint32* puiReached) const;

	uint64			GetWithinAsked(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iCells) const;
	bool			SearchWithin(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iMost);
};


#endif // __FOOT_MEASURES_H__

