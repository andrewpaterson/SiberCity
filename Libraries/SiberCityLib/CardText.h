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
#ifndef __CARD_TEXT_H__
#define __CARD_TEXT_H__
#include "CityBehaviour.h"
#include "ReportLink.h"
#include "CityPeopleFormat.h"


//Some of what a card says, and which of it is whom or where (SReportLink).  It's made of whole phrases with capitals and no full
//stop at the end.
class CCardText
{
public:
	CChars						szText;
	CArrayTemplate<SReportLink>	asLinks;

	void		Init(void);
	void		Kill(void);

	void		Set(const char* szSet);
	bool		Empty(void) const;
	void		Add(const char* szMore);
	void		AddText(CCardText* pcMore);
	void		AddLine(CCardText* pcLine);
	void		AddLink(const char* szName, EReportLink eLink, uint16 uiWho);
	void		AddName(CCityBehaviour* pcPeople, uint16 uiWho);
	void		AddPhrase(const char* szPhrase, CCityBehaviour* pcPeople, uint16 uiWho);
	void		AddOwner(CCityBehaviour* pcPeople, SOwner sOwner);
	size		StartSentence(void);
	void		EndSentence(size uiStart);
	void		AddSentence(const char* szSentence);
};


void	AppendCapital(CChars* pszDest, const char* szText);
void	AppendWithoutArticle(CChars* pszDest, const char* szText);
void	AppendRands(CChars* pszDest, int32 iRands);
void	AppendMade(CChars* pszDest, int32 iRands);
void	AppendLevelsShown(CChars* pszDest, int32 iLevels);
void	AppendMinuteOfDay(CChars* pszDest, int32 iMinute);


#endif // __CARD_TEXT_H__
