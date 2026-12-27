///////////////////////////////////////////////////////////////////////
// BEToolboxXML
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

#include <BEToolboxXML.h>
#include <GenComp_Version_2.0.hxx>
#include <Units\DynamicUnitTypeManager.h>

// Creates a default GenComp data model.
std::unique_ptr<GenComp> BETOOLBOXXMLFUNC CreateGenCompModel();

// Creates a GenComp data model from a file. Lengths are converted to docUnitManager's base units.
// Throws WBFL::System::XStructuredLoad if the file isn't right.
std::unique_ptr<GenComp> BETOOLBOXXMLFUNC CreateGenCompModel(LPCTSTR lpszFilePath, const WBFL::Units::DynamicUnitTypeManager& docUnitManager);

// Saves a GenComp model. Throws WBFL::System::XStructuredSave if the file can't be written.
void BETOOLBOXXMLFUNC SaveGenCompModel(LPCTSTR lpszFilePath, const GenComp& genComp);
