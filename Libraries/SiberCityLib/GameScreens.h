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
#ifndef __GAME_SCREENS_H__
#define __GAME_SCREENS_H__
#include "ColourPicture.h"


#define GAME_WIDTH		12		//A game's blocks, each a pixel of its machine's screen.
#define GAME_HEIGHT		15
#define GAME_STEPS		8		//How many pictures a game goes round in, and after those
#define GAME_WAITING	GAME_STEPS	//the one of a machine that waits for a coin.
#define GAME_FRAMES		(GAME_STEPS + 1)


//What the machines in an arcade play.  They're the city's own, and as simple as its computers are: a few blocks or thin lines
//of flat colour on black.
enum EArcadeGame
{
	AVG_Lamplighter,		//Lights a street's lamps before the wind puts them out.
	AVG_LockKeeper,		//Lets a boat up from the low water to the high.
	AVG_Shepherd,		//Has a dog drive three sheep into a pen.
	AVG_SignalBox,		//Sends one train over to the other's line once that's gone by.
	AVG_KiteFlyer,		//Keeps a kite up in gusts.
	AVG_BeeKeeper,		//Quietens a hive with smoke.
	AVG_PlankLayer,		//Drops planks into a bridge's gaps before a cart comes to them.
	AVG_WindowWasher,	//Goes down a tower on a cradle, and leaves the windows bright.
	AVG_Max
};


void	DrawGame(CColourPicture* pcScreen, int32 iGame, int32 iStep);


#endif // __GAME_SCREENS_H__

