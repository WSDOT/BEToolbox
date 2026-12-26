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

// This file doesn't use the precompiled header (stdafx.h), because the unit test project compiles it too

#include "SimpleBeam.h"
#include <System\CheckedRead.h>
#include <System\Checks.h>

namespace
{
   const TCHAR* const UnitName = _T("ExampleTool");

   // Version 1.0: no data
   // Version 2.0: added SpanLength and UniformLoad
   // When you change what is saved, add a version. Files saved by older versions must still open.
   constexpr Float64 CurrentVersion = 2.0;

   // Reads a value and checks it. A bad value in a file is a rejected file, not a programming error.
   Float64 ReadValue(WBFL::System::IStructuredLoad* pLoad, LPCTSTR name, bool (*isValid)(Float64) noexcept, LPCTSTR expected)
   {
      auto value = WBFL::System::Read<Float64>(pLoad, name); // throws if it's missing, or isn't a number
      if (!isValid(value))
      {
         auto text = std::to_tstring(value);
         WBFL::System::ThrowLoadError(WBFL::System::XStructuredLoad::Reason::BadValue, pLoad, name, &text, expected, std::source_location::current());
      }
      return value;
   }
}

bool CSimpleBeam::IsValidSpanLength(Float64 spanLength) noexcept
{
   return 0 < spanLength && spanLength <= MaxSpanLength; // false for NaN
}

bool CSimpleBeam::IsValidUniformLoad(Float64 uniformLoad) noexcept
{
   return 0 <= uniformLoad && uniformLoad <= MaxUniformLoad; // false for NaN
}

void CSimpleBeam::SetSpanLength(Float64 spanLength)
{
   PRECONDITION(IsValidSpanLength(spanLength));
   m_SpanLength = spanLength;
}

void CSimpleBeam::SetUniformLoad(Float64 uniformLoad)
{
   PRECONDITION(IsValidUniformLoad(uniformLoad));
   m_UniformLoad = uniformLoad;
}

SimpleBeamResults CSimpleBeam::Analyze() const noexcept
{
   SimpleBeamResults results;
   results.EndReaction = m_UniformLoad * m_SpanLength / 2;
   results.MaxMoment = m_UniformLoad * m_SpanLength * m_SpanLength / 8;
   return results;
}

void CSimpleBeam::Save(WBFL::System::IStructuredSave* pSave) const
{
   PRECONDITION_NOT_NULL(pSave);
   pSave->BeginUnit(UnitName, CurrentVersion);
   pSave->Property(_T("SpanLength"), m_SpanLength);
   pSave->Property(_T("UniformLoad"), m_UniformLoad);
   pSave->EndUnit();
}

void CSimpleBeam::Load(WBFL::System::IStructuredLoad* pLoad)
{
   PRECONDITION_NOT_NULL(pLoad);

   CSimpleBeam beam; // read into a new beam, so this one doesn't change if the file is rejected

   auto version = WBFL::System::BeginRequiredUnit(pLoad, UnitName);
   if (!(1.0 <= version && version <= CurrentVersion))
      THROW_LOAD(BadVersion, pLoad);

   if (2.0 <= version)
   {
      beam.m_SpanLength = ReadValue(pLoad, _T("SpanLength"), &IsValidSpanLength, _T("a length greater than zero and not more than 1000 m"));
      beam.m_UniformLoad = ReadValue(pLoad, _T("UniformLoad"), &IsValidUniformLoad, _T("a load from zero to 1.0e+07 N/m"));
   }

   if (!pLoad->EndUnit())
      THROW_LOAD(InvalidFileFormat, pLoad);

   *this = beam;
}
