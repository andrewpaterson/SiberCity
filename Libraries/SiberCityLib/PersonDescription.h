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
#ifndef __PERSON_DESCRIPTION_H__
#define __PERSON_DESCRIPTION_H__
#include "CityBehaviour.h"


//Who someone is and what they're doing, and why, in a line.  With pasLinks, which of the text is whom is added to it.
const char*	GetPersonFamily(CCityBehaviour* pcPeople, uint16 uiNamed);
void	AppendPersonName(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiWho, CArrayTemplate<SReportLink>* pasLinks = NULL);
void	AppendDeadName(CChars* pszDest, CCityBehaviour* pcPeople, const SDead* psDead);
void	DescribePerson(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiWho, CArrayTemplate<SReportLink>* pasLinks = NULL);
void	AppendMeanwhile(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiWho, CArrayTemplate<SReportLink>* pasLinks = NULL);
bool	IsBoundForPrison(CCityBehaviour* pcPeople, uint16 uiWho);
void	AppendWhatFor(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiWho, CArrayTemplate<SReportLink>* pasLinks = NULL);


#endif // __PERSON_DESCRIPTION_H__

