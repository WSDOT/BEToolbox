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

/// \file UltColModel.h
/// The UltCol tool's data, calculation and file format. It doesn't use MFC, so the unit tests can use it
/// without the program.

#include <EAF\EAFTypes.h>
#include <RCSection\CircularColumn.h>
#include <System\IStructuredLoad.h>
#include <System\IStructuredSave.h>
#include <optional>
#include <string>
#include <vector>

/// One point of the interaction diagram. Compression is positive.
struct UltColPoint
{
   Float64 Mn = 0;  ///< Nominal moment
   Float64 Pn = 0;  ///< Nominal axial force
   Float64 Phi = 0; ///< Resistance factor
   Float64 Mr = 0;  ///< Phi times Mn
   Float64 Pr = 0;  ///< Phi times Pn
};

/// A column and the strain limits for its resistance factor
class CUltColModel
{
public:
   static constexpr IndexType PointCount = 35; ///< Points in the interaction diagram

   /// Creates the column in a new document
   CUltColModel();

   WBFL::RCSection::CircularColumn Column;
   Float64 CompressionStrainLimit; ///< ecl
   Float64 TensionStrainLimit;     ///< etl

   /// Says for the user what is wrong if the column can't be analyzed. No value if it is all right.
   std::optional<std::_tstring> FindError() const;

   /// Computes the interaction diagram. The column must be one that can be analyzed (see FindError).
   [[nodiscard]] std::vector<UltColPoint> ComputeInteraction() const;

   /// Writes the column. The display units are saved with it.
   void Save(WBFL::System::IStructuredSave* pSave, WBFL::EAF::UnitMode unitMode) const;

   /// Reads a column and returns the display units saved with it. A column that can't be analyzed is read, so
   /// the user can correct it. Throws WBFL::System::XStructuredLoad if the file isn't right; this model is
   /// then unchanged.
   [[nodiscard]] WBFL::EAF::UnitMode Load(WBFL::System::IStructuredLoad* pLoad);
};
