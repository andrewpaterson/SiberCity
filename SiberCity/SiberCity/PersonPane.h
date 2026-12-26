/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __PERSON_PANE_H__
#define __PERSON_PANE_H__
#include "SiberCityLib/AreaMovers.h"
#include "SiberCityLib/ReportLink.h"
#include "SupportLib/FontColours.h"
#include "WindowLib/Canvas.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/ImageCanvasDraw.h"
#include "WindowLib/RichView.h"
#include "WindowLib/WindowTheme.h"


#define PERSON_PANE_TIMES	3		//How many times their size someone's shown.


//Whoever's chosen: a picture of them on black, and beside it what they're doing and who they are, in which whoever and
//wherever can be gone to is a link.  A link's target is a letter for what it is (EReportLink) and the number of the
//person: ReadLink reads one.
class CPersonPane : public CGridContainer
{
CONSTRUCTABLE(CPersonPane);
DESTRUCTABLE(CPersonPane);
protected:
	Ptr<CCanvas>			mpPicture;
	Ptr<CImageCanvasDraw>	mpPictureDraw;
	Ptr<CImage>				mpImage;		//Drawn on, with its colours in the window's order.
	Ptr<CRichView>			mpReport;

public:
	void				Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontColours> pFont);
	void				Class(void) override;

	void				ShowPicture(CAreaMovers* pcMovers, CCityBehaviour* pcPeople, uint16 uiWho);
	void				ShowReport(const char* szReport, CArrayTemplate<SReportLink>* pasLinks);
	CRichViewLinkEvent*	GetLinkEvent(void);

	static void			WriteLink(CChars* pszDest, const SReportLink* psLink);
	static bool			ReadLink(const char* szTarget, SReportLink* psDest);

protected:
	bool				IsReportPressed(void);
	void				AddLine(CRichDocument* pcDocument, const char* szReport, size uiStart, size uiEnd, CArrayTemplate<SReportLink>* pasLinks);
};


#endif // __PERSON_PANE_H__

