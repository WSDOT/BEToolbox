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

#pragma once

/// \file ToolLoader.h
/// Finds BEToolbox's tools without an EAF application

#include <BEToolboxCommand.h>
#include <filesystem>
#include <vector>

/// Returns the folders that can have tools, as BridgeLink does: the program's folder and those in the environment variable BRIDGELINK_PATH
std::vector<std::filesystem::path> GetToolFolders();

/// Loads the tools in the manifests (*.Manifest.BEToolbox) of these folders. One that can't be loaded is logged and skipped.
/// BridgeLink's list of disabled tools is for the windows, and isn't used.
LoadedTools LoadTools(const std::vector<std::filesystem::path>& folders);

/// Unloads the DLLs of the tools. Call it before the program ends, when nothing uses a tool any more.
void UnloadTools();
