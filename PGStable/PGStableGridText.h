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

/// \file PGStableGridText.h
/// The columns, texts and values of PGStable's grids. It doesn't use MFC, so the unit tests can use it without the program.
/// The grid windows are in PGStableGrid.h.

#include "PGStableLongitudinalRebarData.h"
#include "PGStableStrands.h"
#include <Stability\Stability.h>
#include <Units\IndirectMeasure.h>
#include <array>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace PGStableGridText
{
   /// What a column of a grid has
   enum class Kind
   {
      Number,
      Count, ///< a whole number
      Face, ///< a list: Top or Bottom
      BarSize ///< a list
   };

   enum class Unit { None, SpanLength, ComponentDim, Force, Area, MomentOfInertia };

   /// The numbers that a column can have
   enum class Limit { Any, ZeroOrMore, Positive };

   struct Column
   {
      LPCTSTR Group; ///< heading above this and the next columns with the same group, nullptr if there isn't one
      LPCTSTR Name;
      Kind Kind = Kind::Number;
      Unit Unit = Unit::None;
      Limit Limit = Limit::Any;
      bool bAllDigits = false; ///< if false, the number is shown with the precision of the display units
   };
   using Columns = std::span<const Column>;

   Columns GetPrestressColumns();
   Columns GetSectionColumns();
   Columns GetPointLoadColumns();
   Columns GetRebarColumns();
   Columns GetStressPointColumns();

   /// Positions of columns that need special treatment
   constexpr IndexType SectionLengthColumn = 9;
   constexpr IndexType SectionStressPointColumn = 10; ///< the first one
   constexpr IndexType RebarSizeColumn = 1;

   /// The name, with the unit of measure if it has one
   std::_tstring GetHeading(const Column& column, const WBFL::Units::IndirectMeasure& units);

   /// The text for a value. Values are in system units. Faces and bar sizes are the numbers of their enumerations.
   std::_tstring ToText(const Column& column, Float64 value, const WBFL::Units::IndirectMeasure& units);

   /// The value of a text, or nothing if the text isn't right for the column
   std::optional<Float64> FromText(const Column& column, const std::_tstring& text, const WBFL::Units::IndirectMeasure& units);

   /// Tells the user what to enter in the column
   std::_tstring GetRequirement(const Column& column);

   /// A row of a grid has one value for each column
   using Row = std::vector<Float64>;
   using Rows = std::vector<Row>;

   /// Remembers the exact values that a grid shows. The text has fewer digits than the value, so reading a cell that the user
   /// didn't change would round the value.
   class ShownValues
   {
   public:
      explicit ShownValues(Columns columns) : m_Columns(columns) {}

      void Clear() { m_Rows.clear(); m_Removed.clear(); }
      void InsertRow(IndexType index, const Row& row);
      void RemoveRows(IndexType first, IndexType count);
      void SetCells(IndexType row, const Row& values, IndexType firstColumn, IndexType count);

      /// The value of the text in a cell. A text that is shown for an exact value has that value. The cell can have been
      /// copied from another row.
      std::optional<Float64> Read(IndexType row, IndexType column, const std::_tstring& text, const WBFL::Units::IndirectMeasure& units) const;

   private:
      Columns m_Columns;
      Rows m_Rows;
      Rows m_Removed; ///< the user can undo and bring them back
   };

   /// An error in the rows. The text is for the user.
   struct RowError
   {
      IndexType Row;
      IndexType Column;
      std::_tstring Text;
   };

   Rows ToRows(const std::set<CPGStableFpe>& fpe);
   std::set<CPGStableFpe> ToPrestress(const Rows& rows);
   std::optional<RowError> FindPrestressError(const Rows& rows); ///< Two rows can't be at the same location

   /// There are two rows for each section: its start and its end. The length is the one in the first row.
   Rows ToRows(const WBFL::Stability::Girder& girder);

   /// Replaces the sections of the girder. If bStressPoints is false, the stress points in the rows aren't used, and the
   /// stability library computes them from the dimensions.
   void SetSections(const Rows& rows, bool bStressPoints, WBFL::Stability::Girder& girder);
   std::optional<RowError> FindSectionError(const Rows& rows); ///< The girder must have a section

   /// The stress points of a section: top left, top right, bottom left and bottom right
   using StressPoints = std::array<WBFL::Stability::Point, 4>;
   Rows ToRows(const StressPoints& points);
   StressPoints ToStressPoints(const Rows& rows);

   /// The stress points of a prismatic girder. The stability library computes them if the girder doesn't have any.
   StressPoints GetStressPoints(const WBFL::Stability::Girder& girder);

   /// The user enters loads that act downwards as positive numbers
   Rows ToRows(const std::vector<std::pair<Float64, Float64>>& loads);
   std::vector<std::pair<Float64, Float64>> ToPointLoads(const Rows& rows); ///< in the order of their location

   Rows ToRows(const std::vector<CPGStableLongitudinalRebarData::RebarRow>& bars);
   std::vector<CPGStableLongitudinalRebarData::RebarRow> ToRebar(const Rows& rows);
   std::optional<RowError> FindRebarError(const Rows& rows, WBFL::Materials::Rebar::Type type, WBFL::Materials::Rebar::Grade grade);

   /// The names of the bars that are made of a material, separated with new lines
   std::_tstring GetBarSizes(WBFL::Materials::Rebar::Type type, WBFL::Materials::Rebar::Grade grade);
}
