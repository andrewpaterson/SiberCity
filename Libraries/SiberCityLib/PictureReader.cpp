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
#include "BaseLib/FileUtil.h"
#include "BaseLib/NativeThread.h"
#include "StandardLib/Objects.h"
#include "PictureReader.h"


//////////////////////////////////////////////////////////////////////////
//
// One that isn't there isn't read.
//
//////////////////////////////////////////////////////////////////////////
static void ReadPictureJob(void* pvPicture)
{
	CFileUtil		cFileUtil;
	SReadPicture*	psPicture;

	psPicture = (SReadPicture*)pvPicture;
	psPicture->bRead = cFileUtil.Exists(psPicture->szFileName.Text()) && psPicture->cPicture.Load(psPicture->szFileName.Text());
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPictureReader::Init(void)
{
	masPictures.Init();
	muiFirst = 0;
	muiEnd = 0;
	mbThreads = false;
	mbLocking = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPictureReader::Kill(void)
{
	size	ui;

	if (mbThreads)
	{
		mcJobs.Kill();
	}
	if (mbLocking)
	{
		ObjectsLocking(false);
	}
	Drop();
	for (ui = 0; ui < masPictures.NumElements(); ui++)
	{
		masPictures.Get(ui)->szFileName.Kill();
	}
	masPictures.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Before any is got.
//
//////////////////////////////////////////////////////////////////////////
void CPictureReader::Add(const char* szFileName)
{
	SReadPicture*	psPicture;

	psPicture = masPictures.Add();
	psPicture->szFileName.Init(szFileName);
	psPicture->bRead = false;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if it can't be read, or isn't kept any more.  It lasts until one that hasn't been read is asked for.
//
//////////////////////////////////////////////////////////////////////////
CColourPicture* CPictureReader::Get(size uiPicture)
{
	SReadPicture*	psPicture;

	if ((uiPicture < muiFirst) || (uiPicture >= masPictures.NumElements()))
	{
		return NULL;
	}
	while (uiPicture >= muiEnd)
	{
		ReadMore();
	}
	psPicture = masPictures.Get(uiPicture);
	return psPicture->bRead ? &psPicture->cPicture : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The same, and NULL if it isn't that size.  What's wrong is added to pszProblems.
//
//////////////////////////////////////////////////////////////////////////
CColourPicture* CPictureReader::GetSized(size uiPicture, int32 iWidth, int32 iHeight, CChars* pszProblems)
{
	SReadPicture*	psPicture;

	Get(uiPicture);
	psPicture = masPictures.Get(uiPicture);
	psPicture->bRead = psPicture->cPicture.KeepSized(psPicture->bRead, psPicture->szFileName.Text(), iWidth, iHeight, pszProblems);
	return psPicture->bRead ? &psPicture->cPicture : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
const char* CPictureReader::GetFileName(size uiPicture) { return masPictures.Get(uiPicture)->szFileName.Text(); }


//////////////////////////////////////////////////////////////////////////
//
// An image is an object, so each thread has objects of its own while it reads.  Without threads they're read one after
// another.
//
//////////////////////////////////////////////////////////////////////////
void CPictureReader::StartThreads(void)
{
	mbLocking = !IsObjectsLocking();
	if (mbLocking && !ObjectsLocking(true))
	{
		mbLocking = false;
		return;
	}
	mcJobs.Init(Lesser(NumHardwareThreads(), PICTURES_AT_ONCE), ObjectsWorkerInit, ObjectsThreadKill);
	mbThreads = true;
}


//////////////////////////////////////////////////////////////////////////
//
// The next few, instead of those that are kept.
//
//////////////////////////////////////////////////////////////////////////
void CPictureReader::ReadMore(void)
{
	CSerialJobs	cSerial;
	CJobs*		pcJobs;
	size		ui;

	if (!mbThreads)
	{
		StartThreads();
	}
	pcJobs = mbThreads ? (CJobs*)&mcJobs : (CJobs*)&cSerial;
	Drop();
	muiFirst = muiEnd;
	muiEnd = muiFirst + PICTURES_AT_ONCE;
	muiEnd = (muiEnd < masPictures.NumElements()) ? muiEnd : masPictures.NumElements();
	for (ui = muiFirst; ui < muiEnd; ui++)
	{
		masPictures.Get(ui)->cPicture.Init();
		pcJobs->Run(ReadPictureJob, masPictures.Get(ui));
	}
	pcJobs->Wait();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPictureReader::Drop(void)
{
	size	ui;

	for (ui = muiFirst; ui < muiEnd; ui++)
	{
		masPictures.Get(ui)->cPicture.Kill();
	}
}

