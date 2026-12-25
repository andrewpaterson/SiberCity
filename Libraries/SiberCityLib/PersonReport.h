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
#ifndef __PERSON_REPORT_H__
#define __PERSON_REPORT_H__
#include "CityBehaviour.h"


#define REPORT_NAMED	4		//Of those someone lives with.


//Who someone is, for whoever watches the city: what they're like, whom they live with and where, their money and their
//work.  What they're doing and why is CCityBehaviour::Describe's.
void	AppendPersonMarks(CChars* pszDest, SCreature* psCreature, SPerson* psPerson);
void	AppendPersonHome(CChars* pszDest, CCityBehaviour* pcPeople, const SCityParts* psParts, uint16 uiWho);
void	AppendPersonPost(CChars* pszDest, CCityBehaviour* pcPeople, const SCityParts* psParts, uint16 uiWho);
void	AppendPersonReport(CChars* pszDest, CCityBehaviour* pcPeople, const SCityParts* psParts, uint16 uiWho);


#endif // __PERSON_REPORT_H__

