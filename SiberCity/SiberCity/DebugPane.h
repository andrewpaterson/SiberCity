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
#ifndef __DEBUG_PANE_H__
#define __DEBUG_PANE_H__
#include "SiberCityLib/DebugCard.h"
#include "WindowLib/Button.h"
#include "WindowLib/GridContainer.h"
#include "CardPage.h"


//What whoever or whatever was pressed is by its names, numbers, places and files (CDebugCard), to say what's wrong with it by.  Under it is a button that
//copies all of it as text.  It stays as it was when it was pressed, whatever goes on in the city.
class CDebugPane : public CGridContainer
{
CONSTRUCTABLE(CDebugPane);
DESTRUCTABLE(CDebugPane);
protected:
	Ptr<CCardPage>	mpPage;
	Ptr<CButton>	mpCopy;
	CChars			mszText;		//What's copied.

public:
	void			Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontFamily> pFamily);
	void			Class(void) override;
	void			Free(void) override;

	void			Show(CDebugCard* pcCard, bool bAny);		//bAny if it's of anybody or anything, and not only of where the city's looked at.
	void			Copy(void);
	Ptr<CButton>	GetCopyButton(void);
};


#endif // __DEBUG_PANE_H__

