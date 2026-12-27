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

#include "PGStableLongitudinalRebarData.h"
#include "PGStablePersistence.h"
#include <System\Checks.h>
#include <utility>

using namespace PGStablePersistence;
using WBFL::Materials::Rebar;

namespace
{
   constexpr Float64 CurrentVersion = 1.0;
   constexpr IndexType MaxRows = 1000; ///< more than this means that the file is damaged
   constexpr IndexType MaxBars = 10000;
}

void CPGStableLongitudinalRebarData::Save(WBFL::System::IStructuredSave* pSave) const
{
   PRECONDITION_NOT_NULL(pSave);
   pSave->BeginUnit(_T("PGStableLongitudinalRebar"), CurrentVersion);
   pSave->Property(_T("BarGrade"), static_cast<Int32>(BarGrade));
   pSave->Property(_T("BarType"), static_cast<Int32>(BarType));
   pSave->Property(_T("MaxCoverToUseHigherTensionStressLimit"), MaxCoverToUseHigherTensionStressLimit);
   pSave->Property(_T("RebarRowCount"), static_cast<Uint64>(RebarRows.size()));
   for (const auto& row : RebarRows)
   {
      pSave->BeginUnit(_T("RebarRow"), 1.0);
      pSave->Property(_T("Face"), static_cast<Int32>(row.Face));
      pSave->Property(_T("Cover"), row.Cover);
      pSave->Property(_T("NumberOfBars"), static_cast<Uint64>(row.NumberOfBars));
      pSave->Property(_T("BarSize"), static_cast<Int32>(row.BarSize));
      pSave->Property(_T("BarSpacing"), row.BarSpacing);
      pSave->EndUnit(); // RebarRow
   }
   pSave->EndUnit(); // PGStableLongitudinalRebar
}

void CPGStableLongitudinalRebarData::Load(WBFL::System::IStructuredLoad* pLoad)
{
   PRECONDITION_NOT_NULL(pLoad);

   CPGStableLongitudinalRebarData data;
   BeginUnit(pLoad, _T("PGStableLongitudinalRebar"), CurrentVersion);
   data.BarGrade = WBFL::System::ReadEnum(pLoad, _T("BarGrade"), { Rebar::Grade40, Rebar::Grade60, Rebar::Grade75, Rebar::Grade80, Rebar::Grade100, Rebar::Grade120 });
   data.BarType = WBFL::System::ReadEnum(pLoad, _T("BarType"), { Rebar::Type::A615, Rebar::Type::A706, Rebar::Type::A1035 });
   data.MaxCoverToUseHigherTensionStressLimit = ReadNumber(pLoad, _T("MaxCoverToUseHigherTensionStressLimit"));

   const auto nRows = WBFL::System::ReadCount(pLoad, _T("RebarRowCount"), MaxRows);
   for (IndexType i = 0; i < nRows; i++)
   {
      RebarRow row;
      BeginUnit(pLoad, _T("RebarRow"), 1.0);
      row.Face = static_cast<RebarFace>(ReadChoice(pLoad, _T("Face")));
      row.Cover = ReadNumber(pLoad, _T("Cover"));
      row.NumberOfBars = WBFL::System::ReadCount(pLoad, _T("NumberOfBars"), MaxBars);
      row.BarSize = WBFL::System::ReadEnum(pLoad, _T("BarSize"), { Rebar::Size::bs3, Rebar::Size::bs4, Rebar::Size::bs5, Rebar::Size::bs6, Rebar::Size::bs7, Rebar::Size::bs8,
         Rebar::Size::bs9, Rebar::Size::bs10, Rebar::Size::bs11, Rebar::Size::bs14, Rebar::Size::bs18, Rebar::Size::bsNone });
      row.BarSpacing = ReadNumber(pLoad, _T("BarSpacing"));
      EndUnit(pLoad); // RebarRow
      data.RebarRows.push_back(row);
   }
   EndUnit(pLoad); // PGStableLongitudinalRebar

   *this = std::move(data);
}
