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
#include <EAF\ConsoleProgram.h>
#include <iostream>

int wmain(int argc, wchar_t* argv[])
{
   AfxWinInit(::GetModuleHandle(nullptr), nullptr, ::GetCommandLine(), 0);
   WBFL::EAF::ConsoleProgram program(L"BEToolboxCmd", argc, argv); // unloads the components at the end
   return static_cast<int>(RunBEToolboxCommand(program.GetArguments(), std::wcout, std::wcerr, [] { return LoadTools(GetToolFolders()); }));
}
