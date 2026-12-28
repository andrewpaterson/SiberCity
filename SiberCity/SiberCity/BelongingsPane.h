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
#ifndef __BELONGINGS_PANE_H__
#define __BELONGINGS_PANE_H__
#include "SiberCityLib/BelongingsCard.h"
#include "WindowLib/GridContainer.h"
#include "CardPage.h"


//Whom somebody knows, on the left, and on the right whose doors they can open and what they own.  Whoever and whatever can be
//gone to is a link (GetGoToEvent).  Each side scrolls by itself.
class CBelongingsPane : public CGridContainer
{
CONSTRUCTABLE(CBelongingsPane);
DESTRUCTABLE(CBelongingsPane);
protected:
	Ptr<CCardPage>		mpPeople;
	Ptr<CCardPage>		mpThings;
	CReportLinkEvent	mcGoTo;

public:
	void				Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontFamily> pFamily);
	void				Class(void) override;
	void				Free(void) override;

	void				Show(CBelongingsCard* pcCard, CCityBehaviour* pcPeople);
	CReportLinkEvent*	GetGoToEvent(void);

protected:
	void				ShowPeople(CBelongingsCard* pcCard, CCityBehaviour* pcPeople);
	void				ShowDoors(CBelongingsCard* pcCard, CCityBehaviour* pcPeople);
	void				ShowThings(CBelongingsCard* pcCard, CCityBehaviour* pcPeople);
	void				AddThings(CRichBlock* pcBlock, CArrayTemplate<uint8>* pauiThings);
	void				LinkPressed(CComponent* pcFrom, const SReportLink* psLink);
};


#endif // __BELONGINGS_PANE_H__

