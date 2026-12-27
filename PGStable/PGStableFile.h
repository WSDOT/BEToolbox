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

#include "PGStableModel.h"
#include <EAF\EAFTypes.h>
#include <System\IStructuredLoad.h>
#include <System\IStructuredSave.h>
#include <string>

/// \file PGStableFile.h
/// The PGStable file. The tool's document and the export from PGSuper and PGSplice both use this, so they write the same file.

/// Everything in a PGStable file
struct BETCLASS PGStableProject
{
   std::_tstring Engineer;
   std::_tstring Company;
   std::_tstring Job;
   std::_tstring Comments;

   // Names of library entries. A name is empty if the user enters the values. The reader doesn't check that the
   // library has the entries.
   std::_tstring ProjectCriteria;
   std::_tstring Girder;
   std::_tstring HaulTruck;
   std::_tstring OneEndSeatedHaulTruck;

   CPGStableModel Model;

   void Save(WBFL::System::IStructuredSave* pSave, WBFL::EAF::UnitMode unitMode) const;

   /// Returns the display units that are saved in the file. Throws WBFL::System::XStructuredLoad if the file isn't right.
   /// The project is then unchanged.
   WBFL::EAF::UnitMode Load(WBFL::System::IStructuredLoad* pLoad);
};

/// Writes a complete file, as the program's Save command does. Throws WBFL::System::XStructuredSave if it can't be written.
void BETCLASS SavePGStableFile(LPCTSTR lpszFile, const PGStableProject& project, WBFL::EAF::UnitMode unitMode);
