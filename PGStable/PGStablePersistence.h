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

#include <System\CheckedRead.h>
#include <System\IStructuredLoad.h>
#include <System\IStructuredSave.h>
#include <System\XStructuredLoad.h>

/// \file PGStablePersistence.h
/// Used by the source files that read and write parts of a PGStable file

namespace PGStablePersistence
{
   /// Begins a unit and returns its version. Throws XStructuredLoad if the unit isn't next, or if a later version of
   /// the program wrote it.
   inline Float64 BeginUnit(WBFL::System::IStructuredLoad* pLoad, LPCTSTR name, Float64 currentVersion)
   {
      const auto version = WBFL::System::BeginRequiredUnit(pLoad, name);
      if (currentVersion < version)
         THROW_LOAD(BadVersion, pLoad);
      return version;
   }

   inline void EndUnit(WBFL::System::IStructuredLoad* pLoad)
   {
      if (!pLoad->EndUnit())
         THROW_LOAD(InvalidFileFormat, pLoad);
   }

   /// Reads a choice between two values that are saved as 0 and 1
   inline int ReadChoice(WBFL::System::IStructuredLoad* pLoad, LPCTSTR name)
   {
      return static_cast<int>(WBFL::System::ReadIndex(pLoad, name, 2));
   }

   inline Float64 ReadNumber(WBFL::System::IStructuredLoad* pLoad, LPCTSTR name)
   {
      return WBFL::System::Read<Float64>(pLoad, name);
   }
}
