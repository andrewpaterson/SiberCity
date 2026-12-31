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
#ifndef __PLANT_DRAWINGS_H__
#define __PLANT_DRAWINGS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Chars.h"
#include "BaseLib/JobsGroup.h"


#define DRAWINGS_AT_ONCE	4		//Each is drawn with as many threads as there are processors.


//A picture that TreeBuilder's to draw, if it isn't there from before.
struct SPlantDrawing
{
	const char*	szBuilder;		//The program.
	CChars		szOptions;		//Apart by spaces: all but which turns, and what's here.
	CChars		szTo;			//The picture, without its .png.
	int32		iScale;
	int32		iRays;
	int32		iLayers;		//0 for the whole plant alone.
	bool		bDrawn;
};


bool	DrawPlants(CArrayTemplate<SPlantDrawing>* pasDrawings);		//Those that aren't there already.  False if any couldn't be, and it says why.
void	KillDrawings(CArrayTemplate<SPlantDrawing>* pasDrawings);
void	RunPictureJobs(JobFunction fJob, void* pvJobs, size uiJobSize, int32 iJobs);		//Each on a thread that can read pictures.  Returns when all are done.


#endif // __PLANT_DRAWINGS_H__

