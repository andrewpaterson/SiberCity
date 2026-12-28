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
#ifndef __PROP_TAKES_H__
#define __PROP_TAKES_H__


//PixelLab paints a thing over again a few times, and which is used is chosen by looking at them.
bool	LookAtTakes(int iArguments, char** aszArguments);		//<out.png> <names or sheets...>: what was painted beside its guide.
bool	ChooseTakes(int iArguments, char** aszArguments);		//<name[:turns]> <take>, and more of them: writes better.json.


#endif // __PROP_TAKES_H__

