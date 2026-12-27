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

/// \file CurvelText.h
/// Converts between the locations and the text in the cells of the wizard's grids. No MFC.

#include "CurvelModel.h"
#include <Units\IndirectMeasure.h>
#include <span>

namespace CurvelText
{
   /// What a column of a grid has
   enum class Kind
   {
      Station,
      Offset, ///< with "L" or "R" after the number
      Spaces,
      OffsetMeasure, ///< a list, the text is the position in the list
      SkewAngle
   };

   struct Column
   {
      LPCTSTR Name; ///< Can have more than one line
      Kind Kind;
   };

   /// The columns of a grid
   template <class T> std::span<const Column> GetColumns();
   template <> std::span<const Column> GetColumns<IndividualStation>();
   template <> std::span<const Column> GetColumns<StationRange>();
   template <> std::span<const Column> GetColumns<SkewLine>();

   /// The name, with the unit of measure if it has one
   std::_tstring GetHeading(const Column& column, const WBFL::Units::IndirectMeasure& units);

   /// The choices of a list, separated with new lines
   LPCTSTR GetOffsetMeasures();

   /// Checks the text of a cell. If it isn't right, returns false and says why, for the user, in pError.
   bool Check(Kind kind, const std::_tstring& text, const WBFL::Units::IndirectMeasure& units, std::_tstring* pError);

   /// A row of a grid has one text for each column
   using Row = std::vector<std::_tstring>;

   Row ToRow(const IndividualStation& station, const WBFL::Units::IndirectMeasure& units);
   Row ToRow(const StationRange& range, const WBFL::Units::IndirectMeasure& units);
   Row ToRow(const SkewLine& skewLine, const WBFL::Units::IndirectMeasure& units);

   /// The text in the row must be right, see Check
   void FromRow(const Row& row, const WBFL::Units::IndirectMeasure& units, IndividualStation& station);
   void FromRow(const Row& row, const WBFL::Units::IndirectMeasure& units, StationRange& range);
   void FromRow(const Row& row, const WBFL::Units::IndirectMeasure& units, SkewLine& skewLine);
}
