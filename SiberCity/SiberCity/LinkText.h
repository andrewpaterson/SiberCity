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
#ifndef __LINK_TEXT_H__
#define __LINK_TEXT_H__
#include "SiberCityLib/CardText.h"
#include "WindowLib/TextArea.h"


typedef CComponentValueEvent<CComponent, const SReportLink*>	CReportLinkEvent;	//Whom or what a pressed link goes to.


//Some of what a card says, wrapped to the width that it has, with links to whoever and wherever is named in it.  It takes no
//height while there's nothing to say.
class CLinkText : public CTextArea
{
CONSTRUCTABLE(CLinkText);
DESTRUCTABLE(CLinkText);
protected:
	CArrayTemplate<SReportLink>	masLinks;		//In the text that's shown.
	ARGB32						msLinkColour;
	CReportLinkEvent			mcGoTo;

public:
	void				Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontFamily> pFamily, float32 fPixelSize, bool bBold, ARGB32 sColour);
	void				Class(void) override;
	void				Free(void) override;

	void				Show(CCardText* pcText);
	void				Show(CCardText* pcText, ARGB32 sColour);
	CReportLinkEvent*	GetGoToEvent(void);

protected:
	bool				IsShown(CCardText* pcText);
	void				TextPressed(CTextArea* pcArea, size uiPosition);
};


#endif // __LINK_TEXT_H__

