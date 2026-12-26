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

/// \file BoxGirder.h
/// The BoxGdr tool's data, calculation, file format, and the text in its grid. It doesn't use MFC, so the
/// unit tests can use it without the program.

#include <EAF\EAFTypes.h>
#include <System\IStructuredLoad.h>
#include <System\IStructuredSave.h>
#include <Units\Units.h>
#include <array>
#include <optional>
#include <string>
#include <vector>

/// Section properties of a box girder
struct BoxGirderProperties
{
   Float64 Area = 0;
   Float64 I = 0;      ///< Moment of inertia about the horizontal centroidal axis
   Float64 Yt = 0;     ///< Centroid to the top
   Float64 Yb = 0;     ///< Centroid to the bottom
   Float64 Zt = 0;     ///< Top section modulus
   Float64 Zb = 0;     ///< Bottom section modulus
   Float64 Weight = 0; ///< Weight per length, for a unit weight of 160 pcf
};

/// Dimensions of a box girder, in system units. The figure in the input panel shows them.
/// The default values are the girder in a new document.
struct BoxGirderDimensions
{
   static constexpr IndexType MaxWebs = 1000;
   static constexpr Float64 MaxDimension = 1000.0; ///< [m] more than any girder, and small enough to compute with

   BoxGirderDimensions();

   Float64 D;   ///< Depth
   Float64 T;   ///< Web thickness
   IndexType N; ///< Number of webs
   Float64 W;   ///< Width of the box
   Float64 ST;  ///< Top slab
   Float64 SB;  ///< Bottom slab
   Float64 FT;  ///< Top fillet
   Float64 FB;  ///< Bottom fillet
   Float64 EL;  ///< Left cantilever
   Float64 CL;  ///< Depth at the left cantilever's end
   Float64 BL;  ///< Depth at the left cantilever's base
   Float64 ER;  ///< Right cantilever
   Float64 CR;  ///< Depth at the right cantilever's end
   Float64 BR;  ///< Depth at the right cantilever's base

   /// Says for the user what is wrong if the section can't be built. No value if the section is all right.
   std::optional<std::_tstring> FindError() const;

   /// Computes the section properties. The section must be one that can be built (see FindError).
   [[nodiscard]] BoxGirderProperties ComputeProperties() const;

   bool operator==(const BoxGirderDimensions&) const = default;
};

/// The grid's columns and the text in its cells.
///
/// Headings, reading, checking and filling all use the one list of columns, so they can't disagree about
/// which column is which. Columns are counted from 0 here; the grid's column 0 has the row numbers.
namespace BoxGirderGrid
{
   enum class Unit { None, SpanLength, ComponentDim };

   struct Column
   {
      LPCTSTR Name;
      Float64 BoxGirderDimensions::* pValue; ///< nullptr for the number of webs
      Unit Units;
      bool bCanBeZero;
   };

   extern const std::array<Column, 14> Columns;

   std::_tstring GetHeading(std::size_t column, const WBFL::Units::IndirectMeasure& units);
   std::_tstring GetText(const BoxGirderDimensions& girder, std::size_t column, const WBFL::Units::IndirectMeasure& units);

   /// Reads a cell. If the text isn't right, returns false, says why for the user in pError, and the girder
   /// is unchanged.
   bool SetText(BoxGirderDimensions& girder, std::size_t column, LPCTSTR text, const WBFL::Units::IndirectMeasure& units, std::_tstring* pError);
}

/// The girders in a document
class CBoxGirderModel
{
public:
   std::vector<BoxGirderDimensions> Girders{ BoxGirderDimensions() };

   /// Writes the girders. The display units are saved with them.
   void Save(WBFL::System::IStructuredSave* pSave, WBFL::EAF::UnitMode unitMode) const;

   /// Reads girders and returns the display units saved with them. A section that can't be built is read, so
   /// the user can correct it. Throws WBFL::System::XStructuredLoad if the file isn't right; this model is
   /// then unchanged.
   [[nodiscard]] WBFL::EAF::UnitMode Load(WBFL::System::IStructuredLoad* pLoad);
};
