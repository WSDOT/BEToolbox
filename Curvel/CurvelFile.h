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

/// \file CurvelFile.h
/// Reads and writes Curvel files (*.Curvel). The format is described in BEToolboxXML\Curvel_Version_2.0.xsd.
/// No MFC.

#include "CurvelModel.h"
#include <filesystem>

/// Reads a file. Input that can't be computed is read, so the user can correct it. Throws
/// WBFL::System::XStructuredLoad if the file isn't right; the model is then unchanged.
void LoadCurvelFile(const std::filesystem::path& file, CurvelModel& model);

/// Writes a file, in system units. Throws WBFL::System::XStructuredSave if it can't be written.
void SaveCurvelFile(const std::filesystem::path& file, const CurvelModel& model);
