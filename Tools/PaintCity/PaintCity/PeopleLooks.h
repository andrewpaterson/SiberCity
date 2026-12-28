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
#ifndef __PEOPLE_LOOKS_H__
#define __PEOPLE_LOOKS_H__
#include "PersonView.h"


//Commands that make pictures of people to look at, in LOOK_FOLDER.
bool	ShowPeople(int iArguments, char** aszArguments);		//[people...]: every pose, walk and run, two people to a sheet.
bool	ShowClose(int iArguments, char** aszArguments);			//<scale> <across> <person:pose:step:side...>
bool	ShowPale(int iArguments, char** aszArguments);			//[people...]: in another's skin and hair.
bool	ShowSkins(int iArguments, char** aszArguments);			//Everybody in several skins and hair, and lying, and how far what the game draws is from what was cut out.
bool	ShowCrowd(int iArguments, char** aszArguments);			//People put together from each other.
bool	ShowPacks(int iArguments, char** aszArguments);			//Those that nobody was painted with, on somebody.
bool	ShowCutouts(int iArguments, char** aszArguments);		//[people...]: as they were cut out of what was painted, before they were cut into parts.
bool	ShowChanged(int iArguments, char** aszArguments);		//<folder>: what isn't as it is on the sheets there.
bool	CheckSkins(int iArguments, char** aszArguments);		//Whether anybody has more skin showing than their figure has.
bool	ListScores(int iArguments, char** aszArguments);		//[people...]: how well each take kept to its guide.

CPixels	MixCutParts(const CPaintedEveryone* pcEveryone, const SMixedPerson& sPerson, int32 iFrame, bool bBack);		//From what they were cut into, and not from what the game draws.
bool	CheckGameParts(CPaintedEveryone* pcEveryone, const CPeopleViewer* pcViewer);		//Says how far they are from each other, and shows the worst.


#endif // __PEOPLE_LOOKS_H__

