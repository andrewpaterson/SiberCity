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
#ifndef __CARD_PAGE_H__
#define __CARD_PAGE_H__
#include "WindowLib/RichView.h"
#include "LinkText.h"


#define CARD_PAGE_INSET		8		//Round what's on a page.


//A page of what cards say, which scrolls by itself: paragraphs, headings and rows of a table, with links to whoever and wherever
//is named in them.  What's on it is said again from Begin to End, and it's only made again if it isn't the same.
//
//A link's target is a letter for what it is (EReportLink) and whose number it is: ReadLink reads one.
class CCardPage : public CRichView
{
CONSTRUCTABLE(CCardPage);
DESTRUCTABLE(CCardPage);
protected:
	CRichDocument*		mpcNext;		//From Begin to End, or NULL.
	ARGB32				msDim;
	ARGB32				msBad;
	CReportLinkEvent	mcGoTo;

public:
	void				Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontFamily> pFamily);
	void				Class(void) override;
	void				Free(void) override;

	void				Begin(void);
	void				End(void);
	CRichBlock*			AddParagraph(void);
	CRichBlock*			AddTable(void);
	void				AddHeading(const char* szHeading);
	void				AddRow(CRichBlock* pcTable, const char* szWhat, const char* szValue, bool bBold);
	void				AddText(CRichBlock* pcBlock, const char* szText);
	void				AddDim(CRichBlock* pcBlock, const char* szText);
	void				AddBad(CRichBlock* pcBlock, const char* szText);
	void				AddLink(CRichBlock* pcBlock, const char* szName, EReportLink eLink, uint16 uiWho);
	void				AddCard(CRichBlock* pcBlock, CCardText* pcText, bool bDim = false);
	CReportLinkEvent*	GetGoToEvent(void);

	static void			WriteLink(CChars* pszDest, uint8 uiLink, uint16 uiWho);
	static bool			ReadLink(const char* szTarget, SReportLink* psDest);

protected:
	void				AddPiece(CRichBlock* pcBlock, const char* szText, size uiLength, bool bDim);
	void				TargetPressed(CRichView* pcView, const char* szTarget);
};


#endif // __CARD_PAGE_H__

