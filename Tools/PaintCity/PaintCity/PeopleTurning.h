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
#ifndef __PEOPLE_TURNING_H__
#define __PEOPLE_TURNING_H__


bool	ShowTurning(int iArguments, char** aszArguments);							//<people...>, as the game draws them in what they ride in.
bool	ShowPeopleGoing(int iArguments, char** aszArguments);						//<people...>, all twelve ways on their feet.
bool	ShowPeopleArmed(int iArguments, char** aszArguments);						//The same with each weapon, giving up, and down.
bool	ShowPeopleFalling(int iArguments, char** aszArguments);					//<people...>, going down, the four ways that they walk.
bool	ShowPeopleFiring(int iArguments, char** aszArguments);						//The same with each gun that flashes, before and as it does.


#endif // __PEOPLE_TURNING_H__

