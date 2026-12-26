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
#include "ReportLink.h"


//////////////////////////////////////////////////////////////////////////
//
// What's been written since uiStart is a link.  Nothing's done if nobody wants the links: pasLinks may be NULL.
//
//////////////////////////////////////////////////////////////////////////
void AddReportLink(CArrayTemplate<SReportLink>* pasLinks, CChars* pszReport, size uiStart, EReportLink eLink, uint16 uiWho)
{
	SReportLink		sLink;

	if (pasLinks != NULL)
	{
		sLink.uiStart = (uint32)uiStart;
		sLink.uiLength = (uint32)(pszReport->Length() - uiStart);
		sLink.uiWho = uiWho;
		sLink.uiLink = (uint8)eLink;
		pasLinks->Add(&sLink);
	}
}

