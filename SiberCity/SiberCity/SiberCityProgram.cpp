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
#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/Logger.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/TypeNames.h"
#include "SiberCityLib/SavedCity.h"
#include "StandardLib/Objects.h"
#include "CityWindow.h"
#include "SiberCityProgram.h"


//From the SiberCity/SiberCity directory, which it runs in.  Git ignores the saves.
#define PROGRAM_RESOURCES	"Resources"
#define PROGRAM_SAVED_CITY	"../../Cities/Saves/City"


static SCityWindowOptions	gsOptions;
static CSavedCity			gcSaved;
static ESavedOpen			geOpened;


//////////////////////////////////////////////////////////////////////////
//
// What's told on the command line says which store the program's objects are made in, so it's read before there are any: a snapshot has no city to go on
// with and leaves none.  Run from anywhere else it has no resources either, and makes no folder there.
//
//////////////////////////////////////////////////////////////////////////
bool InitProgramGlobals(int argc, char* argv[])
{
	CFileUtil	cFileUtil;
	bool		bResult;

	gcLogger.Init();
	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();

	gsOptions.Init();
	gcSaved.Init();
	geOpened = SO_Opened;
	bResult = ReadCityWindowOptions(argc, argv, &gsOptions);
	if (bResult && gsOptions.szSnapshot.Empty())
	{
		geOpened = cFileUtil.IsDirectory(PROGRAM_RESOURCES) ? gcSaved.OpenOrPutAside(PROGRAM_SAVED_CITY, DS_Yes) : SO_Refused;
	}
	if (!gcSaved.IsOpen())
	{
		ObjectsInit();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: each program ends what it started, the other way round.
void KillProgramGlobals(void)
{
	if (gcSaved.IsOpen())
	{
		gcSaved.Close();  //The window has saved it.
	}
	else
	{
		ObjectsFlush();
		ObjectsKill();
	}
	gcSaved.Kill();
	gsOptions.Kill();
	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();
	gcLogger.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The root holds the window while it runs on the host's window factory
// and input.  szInputDirectory has WinInputLib's XML device descriptions.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: Melee's window's: each app is rooted while it runs, and they share no base.
bool RunCityWindow(CNativeWindowFactory* pcNativeFactory, CNativeInput* pcNativeInput, const char* szInputDirectory)
{
	Ptr<CCityWindow>	pWindow;
	bool				bResult;

	//Validating every object each time one changes is too slow for the text's glyphs.  They are validated once at the end.
	gcObjects.DisableValidation();

	pWindow = OTMalloc<CCityWindow>();
	ORoot()->Add(pWindow);
	bResult = pWindow->Setup(pcNativeFactory, pcNativeInput, szInputDirectory, &gsOptions, &gcSaved, geOpened);
	bResult = bResult && pWindow->Run();
	ORoot()->Remove(pWindow);
	pWindow = NULL;

	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	return bResult;
}
