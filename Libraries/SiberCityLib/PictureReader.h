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
#ifndef __PICTURE_READER_H__
#define __PICTURE_READER_H__
#include "BaseLib/Chars.h"
#include "ThreadLib/WorkerThreadJobs.h"
#include "ColourPicture.h"


#define PICTURES_AT_ONCE	8		//Read, and kept: a sheet of someone's is over 5 MB once it's read.


struct SReadPicture
{
	CChars			szFileName;
	CColourPicture	cPicture;
	bool			bRead;
};


//Reads PNGs, a few at once and each on a thread of its own.  They're all added, and are then got in the order that they
//were added in.
class CPictureReader
{
protected:
	CArrayTemplate<SReadPicture>	masPictures;
	CWorkerThreadJobs				mcJobs;
	size							muiFirst;		//Those from here,
	size							muiEnd;			//to before here, are the ones that are kept.
	bool							mbThreads;
	bool							mbLocking;		//Whether it's this that has objects locked.

public:
	void			Init(void);
	void			Kill(void);

	void			Add(const char* szFileName);
	CColourPicture*	Get(size uiPicture);
	CColourPicture*	GetSized(size uiPicture, int32 iWidth, int32 iHeight, CChars* pszProblems);
	const char*		GetFileName(size uiPicture);

protected:
	void			StartThreads(void);
	void			ReadMore(void);
	void			Drop(void);
};


#endif // __PICTURE_READER_H__

