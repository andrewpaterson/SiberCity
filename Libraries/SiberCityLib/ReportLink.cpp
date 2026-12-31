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
#include "CityBehaviour.h"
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


//////////////////////////////////////////////////////////////////////////
//
// Where a link's to.  They may have lost their home or their work since it was written: then it's where they are, as it is
// for a person.  A vehicle's is where it's kept, though it may be out.
//
//////////////////////////////////////////////////////////////////////////
SPlace GetReportLinkPlace(CCityBehaviour* pcPeople, const SReportLink* psLink)
{
	COwnedVehicles*	pcVehicles;
	SInt32Vec3		sMiddle;
	uint16			uiPost;

	if (psLink->uiLink == RL_Vehicle)
	{
		pcVehicles = pcPeople->GetVehicles();
		sMiddle = pcVehicles->GetMiddle(pcVehicles->Get(psLink->uiWho));
		return MakeCityPlace(SInt32Vec2(sMiddle.x / WALK_UNITS, sMiddle.y / WALK_UNITS), 0);
	}
	if (psLink->uiLink == RL_Dead)
	{
		return pcPeople->GetEstate()->GetDead(psLink->uiWho)->sPlace;
	}
	uiPost = pcPeople->GetPerson(psLink->uiWho)->uiPost;
	if (psLink->uiLink == RL_Home)
	{
		return pcPeople->GetCreature(psLink->uiWho)->sHome;
	}
	if ((psLink->uiLink == RL_Post) && (uiPost != BEHAVIOUR_NONE))
	{
		return pcPeople->GetWork()->Get(uiPost)->sPlace;
	}
	return pcPeople->GetPlace(psLink->uiWho);
}
