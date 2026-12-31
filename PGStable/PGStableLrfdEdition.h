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

/// \file PGStableLrfdEdition.h
/// The edition of the LRFD specifications that PGStable uses

#include <LRFD\AutoVersion.h>

namespace PGStableLrfd
{
   /// PGStable uses the latest edition of the LRFD specifications, and US units.
   ///
   /// The edition is one setting for the whole program, and PGSuper changes it when it opens a project. Have an object of this
   /// class while calling functions of WBFL::LRFD or reporting, so the results don't depend on the project that was open
   /// before. The destructor puts the settings back.
   class LatestEdition
   {
   public:
      LatestEdition()
      {
         using WBFL::LRFD::BDSManager;
         BDSManager::SetEdition(BDSManager::GetLatestEdition());
         BDSManager::SetUnits(BDSManager::Units::US);
      }

   private:
      WBFL::LRFD::BDSAutoVersion m_Restore;
   };
}
