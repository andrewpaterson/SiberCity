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
#ifndef __REPORT_LINK_H__
#define __REPORT_LINK_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Chars.h"
#include "ProceduralLib/BehaviourPlace.h"


enum EReportLink
{
	RL_Person,		//Wherever they are.
	RL_Home,
	RL_Post,		//Where they work or go to school.
	RL_Vehicle,		//Where it's kept.
	RL_Dead,		//Where they died.

	RL_Max,
};


//Some of a report's text that's the name of somewhere the city can be looked at.
struct SReportLink
{
	uint32	uiStart;
	uint32	uiLength;
	uint16	uiWho;		//Who it is, or whose home or work, or which vehicle, or which of the dead (CPersonEstate::GetDead).
	uint8	uiLink;		//EReportLink.
};


class CCityBehaviour;


void	AddReportLink(CArrayTemplate<SReportLink>* pasLinks, CChars* pszReport, size uiStart, EReportLink eLink, uint16 uiWho);
SPlace	GetReportLinkPlace(CCityBehaviour* pcPeople, const SReportLink* psLink);


#endif // __REPORT_LINK_H__
