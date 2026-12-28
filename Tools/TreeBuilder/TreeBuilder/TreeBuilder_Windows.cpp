/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TreeBuilder

Codaphela TreeBuilder is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TreeBuilder is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TreeBuilder.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifdef _WIN32
#include <windows.h>
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "WinGdiLib/WinGDIWindowFactory.h"
#include "WinInputLib/WinInput.h"
#include "TreeWindow.h"


//////////////////////////////////////////////////////////////////////////
//
// It's a console program, for its command line's sake.
//
//////////////////////////////////////////////////////////////////////////
bool OpenTreeWindow(STreeDrawing* psDrawing)
{
	Ptr<CWinGDIWindowFactory>	pNativeFactory;
	CWinInput					cWinInput;
	bool						bResult;

	//Rooted while the window's open.  It holds it too, so it's freed after it.
	pNativeFactory = OTMalloc<CWinGDIWindowFactory>(&gcMemoryAllocator, GetModuleHandle(NULL), (HINSTANCE)NULL, SW_SHOWDEFAULT, "TreeBuilder");
	ORoot()->Add(pNativeFactory);

	//The window's input reads the devices from the XML, then adds these.
	cWinInput.Init(NULL, false);
	pNativeFactory->SetRawInput(WinRawInputCallback, cWinInput.GetRaw());
	bResult = RunTreeWindow(&pNativeFactory, &cWinInput, psDrawing);
	pNativeFactory->SetRawInput(NULL, NULL);
	cWinInput.Kill();
	ORoot()->Remove(pNativeFactory);
	return bResult;
}


#endif // _WIN32

