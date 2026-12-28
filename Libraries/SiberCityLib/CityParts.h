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
#ifndef __CITY_PARTS_H__
#define __CITY_PARTS_H__


class CCityMaker;
class CFootPaths;
class CIndoorWays;
class CCityRoutes;
class CCityHomes;
class CCityTraffic;
class CCityThreads;


//What the people of a city live among.  All of it outlives them.
struct SCityParts
{
	CCityMaker*		pcCity;
	CFootPaths*		pcPaths;
	CIndoorWays*	pcWays;
	CCityRoutes*	pcRoutes;
	CCityHomes*		pcHomes;
	CCityTraffic*	pcTraffic;		//May be NULL,
	CCityThreads*	pcThreads;		//and so may this, for whatever's done by whoever asks.
};


#endif // __CITY_PARTS_H__

