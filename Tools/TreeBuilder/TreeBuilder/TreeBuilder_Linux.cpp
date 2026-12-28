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
#ifdef LINUX_GNU
#include <stdio.h>
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "X11Lib/X11WindowFactory.h"
#include "X11Lib/X11Input.h"
#include "TreeWindow.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool OpenTreeWindow(STreeDrawing* psDrawing)
{
	Ptr<CX11WindowFactory>	pNativeFactory;
	CX11Input				cX11Input;
	bool					bResult;

	//Rooted while the window's open.  It holds it too, so it's freed after it.
	pNativeFactory = OTMalloc<CX11WindowFactory>(&gcMemoryAllocator, (const char*)NULL);
	ORoot()->Add(pNativeFactory);
	bResult = pNativeFactory->IsOpen();
	if (bResult)
	{
		cX11Input.Init();
		pNativeFactory->SetInput(&cX11Input);
		bResult = RunTreeWindow(&pNativeFactory, &cX11Input, psDrawing);
		pNativeFactory->SetInput(NULL);
		cX11Input.Kill();
	}
	else
	{
		printf("There's no display to open a window on.  With options TreeBuilder doesn't need one.\n");
	}
	ORoot()->Remove(pNativeFactory);
	return bResult;
}


#endif // LINUX_GNU

