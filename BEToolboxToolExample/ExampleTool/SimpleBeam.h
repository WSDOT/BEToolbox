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

/// \file SimpleBeam.h
/// The example tool's data, calculation and file format. It doesn't use MFC, so the unit tests can use it
/// without the program. Keep a tool's engineering in classes like this one, not in its document or views.

#include <System\IStructuredLoad.h>
#include <System\IStructuredSave.h>

/// Results for a simple span beam
struct SimpleBeamResults
{
   Float64 EndReaction = 0; ///< Reaction at each support, wL/2
   Float64 MaxMoment = 0;   ///< Moment at mid-span, wL^2/8
};

/// A simple span beam with a uniform load.
///
/// All values are in system units (kg, m, s). They are converted to and from the user's units only where
/// they are displayed or entered.
class CSimpleBeam
{
public:
   static constexpr Float64 MaxSpanLength = 1000.0;  ///< [m]
   static constexpr Float64 MaxUniformLoad = 1.0e+07; ///< [N/m]

   /// The rules for the input, in one place. The input panel, the setters and the file loader all use them.
   static bool IsValidSpanLength(Float64 spanLength) noexcept;
   static bool IsValidUniformLoad(Float64 uniformLoad) noexcept;

   /// Sets the span length. It must be valid: callers check input from users and files first.
   void SetSpanLength(Float64 spanLength);
   Float64 GetSpanLength() const noexcept { return m_SpanLength; }

   /// Sets the uniform load, positive downwards. It must be valid.
   void SetUniformLoad(Float64 uniformLoad);
   Float64 GetUniformLoad() const noexcept { return m_UniformLoad; }

   /// Analyzes the beam
   [[nodiscard]] SimpleBeamResults Analyze() const noexcept;

   /// Writes the beam
   void Save(WBFL::System::IStructuredSave* pSave) const;

   /// Reads a beam. Throws WBFL::System::XStructuredLoad if the file isn't right; this beam is then unchanged.
   void Load(WBFL::System::IStructuredLoad* pLoad);

   bool operator==(const CSimpleBeam&) const = default;

private:
   // the beam in a new document
   Float64 m_SpanLength = 10.0;     // [m]
   Float64 m_UniformLoad = 15000.0; // [N/m]
};
