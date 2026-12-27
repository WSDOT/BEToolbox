///////////////////////////////////////////////////////////////////////
// BEToolbox
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the Alternate Route Open Source License as 
// published by the Washington State Department of Transportation, 
// Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful, but 
// distribution is AS IS, WITHOUT ANY WARRANTY; without even the implied 
// warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See 
// the Alternate Route Open Source License for more details.
//
// You should have received a copy of the Alternate Route Open Source 
// License along with this program; if not, write to the Washington 
// State Department of Transportation, Bridge and Structures Office, 
// P.O. Box  47340, Olympia, WA 98503, USA or e-mail 
// Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

// The command line program for BEToolbox's tools. Everything it does is in BEToolbox.dll (BEToolboxCommand.h) and the tools.

#include <afxwin.h>
#include "ToolLoader.h"
#include <fcntl.h>
#include <io.h>
#include <iostream>

int wmain(int argc, wchar_t* argv[])
{
   // UTF-8, so any character can be shown or sent to a file
   _setmode(_fileno(stdout), _O_U8TEXT);
   _setmode(_fileno(stderr), _O_U8TEXT);

   // for the tools: MFC and COM
   AfxWinInit(::GetModuleHandle(nullptr), nullptr, ::GetCommandLine(), 0);
   const HRESULT hr = ::CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

   const auto result = RunBEToolboxCommand({ argv + 1, argv + argc }, std::wcout, std::wcerr, [] { return LoadTools(GetToolFolders()); });

   UnloadTools();
   if (SUCCEEDED(hr)) ::CoUninitialize();
   return static_cast<int>(result);
}
