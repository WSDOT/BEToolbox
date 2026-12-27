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

#include "..\BEToolboxLib.h"
#include <WBFLTypes.h>
#include <Materials\Rebar.h>
#include <System\IStructuredLoad.h>
#include <System\IStructuredSave.h>
#include <vector>

/// The longitudinal rebar near one face of the girder. It is used to find out if there is enough of it for the higher
/// tension stress limit.
class BETCLASS CPGStableLongitudinalRebarData
{
public:
   /// The face that a row's cover is measured from
   enum class RebarFace { Top, Bottom };

   class RebarRow
   {
   public:
      RebarFace Face = RebarFace::Top;
      WBFL::Materials::Rebar::Size BarSize = WBFL::Materials::Rebar::Size::bsNone;
      IndexType NumberOfBars = 0;
      Float64 Cover = 0;
      Float64 BarSpacing = 0;

      bool operator==(const RebarRow& other) const = default;
   };

   WBFL::Materials::Rebar::Type BarType = WBFL::Materials::Rebar::Type::A615;
   WBFL::Materials::Rebar::Grade BarGrade = WBFL::Materials::Rebar::Grade::Grade60;
   std::vector<RebarRow> RebarRows;

   Float64 MaxCoverToUseHigherTensionStressLimit = 0;

   bool operator==(const CPGStableLongitudinalRebarData& other) const = default;

   void Save(WBFL::System::IStructuredSave* pSave) const;

   /// Throws WBFL::System::XStructuredLoad if the data isn't right. The rebar is then unchanged.
   void Load(WBFL::System::IStructuredLoad* pLoad);
};
