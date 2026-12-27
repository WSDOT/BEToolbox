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

#include "PGStableGridText.h"
#include <LRFD\RebarPool.h>
#include <System\Checks.h>
#include <System\NumericFormatTool.h>
#include <System\Tokenizer.h>
#include <Units\Convert.h>
#include <MathEx.h>
#include <algorithm>
#include <cmath>
#include <format>

namespace PGStableGridText
{
using WBFL::Units::IndirectMeasure;
using WBFL::Materials::Rebar;
using WBFL::Stability::Section;

namespace
{
   WBFL::Stability::Point MakePoint(Float64 x, Float64 y)
   {
      WBFL::Stability::Point point;
      point.X() = x;
      point.Y() = y;
      return point;
   }

   constexpr LPCTSTR Straight = _T("Straight");
   constexpr LPCTSTR Harped = _T("Harped");
   constexpr LPCTSTR Temporary = _T("Temporary");

   const Column PrestressColumns[] =
   {
      { nullptr, _T("X"), Kind::Number, Unit::SpanLength },
      { Straight, _T("Fpe"), Kind::Number, Unit::Force },
      { Straight, _T("Xps"), Kind::Number, Unit::ComponentDim },
      { Straight, _T("Yps"), Kind::Number, Unit::ComponentDim },
      { Straight, _T("Face"), Kind::Face },
      { Harped, _T("Fpe"), Kind::Number, Unit::Force },
      { Harped, _T("Xps"), Kind::Number, Unit::ComponentDim },
      { Harped, _T("Yps"), Kind::Number, Unit::ComponentDim },
      { Harped, _T("Face"), Kind::Face },
      { Temporary, _T("Fpe"), Kind::Number, Unit::Force },
      { Temporary, _T("Xps"), Kind::Number, Unit::ComponentDim },
      { Temporary, _T("Yps"), Kind::Number, Unit::ComponentDim },
      { Temporary, _T("Face"), Kind::Face },
   };

   const Column SectionColumns[] =
   {
      { nullptr, _T("Height"), Kind::Number, Unit::ComponentDim, Limit::Positive },
      { nullptr, _T("Wtf"), Kind::Number, Unit::ComponentDim, Limit::ZeroOrMore },
      { nullptr, _T("Wbf"), Kind::Number, Unit::ComponentDim, Limit::ZeroOrMore },
      { nullptr, _T("Area"), Kind::Number, Unit::Area, Limit::Positive },
      { nullptr, _T("Ixx"), Kind::Number, Unit::MomentOfInertia, Limit::Positive },
      { nullptr, _T("Iyy"), Kind::Number, Unit::MomentOfInertia, Limit::Positive },
      { nullptr, _T("Ixy"), Kind::Number, Unit::MomentOfInertia },
      { nullptr, _T("Xleft"), Kind::Number, Unit::ComponentDim },
      { nullptr, _T("Ytop"), Kind::Number, Unit::ComponentDim },
      { nullptr, _T("L"), Kind::Number, Unit::SpanLength, Limit::Positive },
      { _T("Top Left"), _T("X"), Kind::Number, Unit::ComponentDim },
      { _T("Top Left"), _T("Y"), Kind::Number, Unit::ComponentDim },
      { _T("Top Right"), _T("X"), Kind::Number, Unit::ComponentDim },
      { _T("Top Right"), _T("Y"), Kind::Number, Unit::ComponentDim },
      { _T("Bottom Left"), _T("X"), Kind::Number, Unit::ComponentDim },
      { _T("Bottom Left"), _T("Y"), Kind::Number, Unit::ComponentDim },
      { _T("Bottom Right"), _T("X"), Kind::Number, Unit::ComponentDim },
      { _T("Bottom Right"), _T("Y"), Kind::Number, Unit::ComponentDim },
   };

   const Column PointLoadColumns[] =
   {
      { nullptr, _T("X"), Kind::Number, Unit::SpanLength, Limit::Any, true },
      { nullptr, _T("P"), Kind::Number, Unit::Force, Limit::Any, true },
   };

   const Column RebarColumns[] =
   {
      { nullptr, _T("Cover"), Kind::Number, Unit::ComponentDim, Limit::Positive, true },
      { nullptr, _T("Bar\nSize"), Kind::BarSize },
      { nullptr, _T("# of\nBars"), Kind::Count, Unit::None, Limit::Positive },
      { nullptr, _T("Spacing"), Kind::Number, Unit::ComponentDim, Limit::ZeroOrMore, true },
   };

   const Column StressPointColumns[] =
   {
      { nullptr, _T("X"), Kind::Number, Unit::ComponentDim },
      { nullptr, _T("Y"), Kind::Number, Unit::ComponentDim },
   };

   constexpr Rebar::Size BarSizes[] = { Rebar::Size::bs3, Rebar::Size::bs4, Rebar::Size::bs5, Rebar::Size::bs6, Rebar::Size::bs7, Rebar::Size::bs8,
      Rebar::Size::bs9, Rebar::Size::bs10, Rebar::Size::bs11, Rebar::Size::bs14, Rebar::Size::bs18 };

   constexpr IndexType MaxCount = 10000; ///< more than any girder has, and few enough to draw

   std::_tstring Trim(const std::_tstring& text)
   {
      constexpr LPCTSTR space = _T(" \t\r\n");
      const auto first = text.find_first_not_of(space);
      return first == std::_tstring::npos ? std::_tstring() : text.substr(first, text.find_last_not_of(space) - first + 1);
   }

   /// Calls function(measure) with the display unit of the column
   template <class Function>
   void UseMeasure(Unit unit, const IndirectMeasure& units, Function function)
   {
      switch (unit)
      {
      case Unit::SpanLength: function(units.SpanLength); break;
      case Unit::ComponentDim: function(units.ComponentDim); break;
      case Unit::Force: function(units.GeneralForce); break;
      case Unit::Area: function(units.Area); break;
      case Unit::MomentOfInertia: function(units.MomentOfInertia); break;
      case Unit::None: break;
      }
   }

   bool IsInLimit(Float64 value, Limit limit)
   {
      return limit == Limit::Any || 0 < value || (limit == Limit::ZeroOrMore && value == 0);
   }

   CPGStableFpe ToFpe(const Row& row)
   {
      PRECONDITION(row.size() == std::size(PrestressColumns));
      return CPGStableFpe(row[0], row[1], row[2], row[3], static_cast<int>(row[4]), row[5], row[6], row[7], static_cast<int>(row[8]), row[9], row[10], row[11], static_cast<int>(row[12]));
   }
}

Columns GetPrestressColumns() { return PrestressColumns; }
Columns GetSectionColumns() { return SectionColumns; }
Columns GetPointLoadColumns() { return PointLoadColumns; }
Columns GetRebarColumns() { return RebarColumns; }
Columns GetStressPointColumns() { return StressPointColumns; }

std::_tstring GetHeading(const Column& column, const IndirectMeasure& units)
{
   std::_tstring heading = column.Name;
   UseMeasure(column.Unit, units, [&heading](const auto& measure) { heading = std::format(_T("{}\n({})"), heading, measure.UnitOfMeasure.UnitTag()); });
   return heading;
}

std::_tstring ToText(const Column& column, Float64 value, const IndirectMeasure& units)
{
   switch (column.Kind)
   {
   case Kind::Number:
   {
      std::_tstring text;
      UseMeasure(column.Unit, units, [&](const auto& measure)
      {
         Float64 number = WBFL::Units::ConvertFromSysUnits(value, measure.UnitOfMeasure);
         if (::IsZero(number, column.bAllDigits ? 1e-10 : measure.Tol))
            number = 0; // not -0.000
         text = column.bAllDigits ? std::format(_T("{:.10g}"), number) : Trim(WBFL::System::NumericFormatTool(measure.Format, measure.Width, measure.Precision).AsString(number));
      });
      return text;
   }
   case Kind::Count: return std::format(_T("{:.0f}"), value);
   case Kind::Face: return value == TOP_STRANDS ? _T("Top") : _T("Bottom");
   case Kind::BarSize: return WBFL::LRFD::RebarPool::GetBarSize(static_cast<Rebar::Size>(static_cast<int>(value)));
   }

   CHECK(false); // every kind returns above
   return {};
}

std::optional<Float64> FromText(const Column& column, const std::_tstring& cellText, const IndirectMeasure& units)
{
   const auto text = Trim(cellText);
   switch (column.Kind)
   {
   case Kind::Number:
   {
      Float64 number;
      if (!WBFL::System::Tokenizer::ParseDouble(text.c_str(), &number) || !std::isfinite(number) || !IsInLimit(number, column.Limit))
         return std::nullopt;

      Float64 value = number;
      UseMeasure(column.Unit, units, [&](const auto& measure) { value = WBFL::Units::ConvertToSysUnits(number, measure.UnitOfMeasure); });
      return value;
   }
   case Kind::Count:
   {
      long number;
      if (!WBFL::System::Tokenizer::ParseLong(text.c_str(), &number) || !IsInLimit(number, column.Limit) || static_cast<long>(MaxCount) < number)
         return std::nullopt;
      return number;
   }
   case Kind::Face:
      if (_tcsicmp(text.c_str(), _T("Top")) == 0) return TOP_STRANDS;
      if (_tcsicmp(text.c_str(), _T("Bottom")) == 0) return BOTTOM_STRANDS;
      return std::nullopt;

   case Kind::BarSize:
      for (auto size : BarSizes)
      {
         if (text == WBFL::LRFD::RebarPool::GetBarSize(size))
            return static_cast<Float64>(size);
      }
      return std::nullopt;
   }

   CHECK(false); // every kind returns above
   return std::nullopt;
}

std::_tstring GetRequirement(const Column& column)
{
   std::_tstring name = column.Name;
   std::replace(name.begin(), name.end(), _T('\n'), _T(' '));
   if (column.Group)
      name = std::format(_T("{} {}"), column.Group, name);

   switch (column.Kind)
   {
   case Kind::Face: return std::format(_T("{} must be Top or Bottom."), name);
   case Kind::BarSize: return std::format(_T("{} must be the size of a bar, for example #5."), name);
   case Kind::Count: return std::format(_T("{} must be a whole number from 1 to {}."), name, MaxCount);
   case Kind::Number: break;
   }

   switch (column.Limit)
   {
   case Limit::Positive: return std::format(_T("{} must be a number that is more than zero."), name);
   case Limit::ZeroOrMore: return std::format(_T("{} must be a number that is zero or more."), name);
   default: return std::format(_T("{} must be a number."), name);
   }
}

void ShownValues::InsertRow(IndexType index, const Row& row)
{
   PRECONDITION(row.size() == m_Columns.size());
   m_Rows.insert(m_Rows.begin() + (std::min)(index, m_Rows.size()), row);
}

void ShownValues::RemoveRows(IndexType first, IndexType count)
{
   const auto size = m_Rows.size();
   first = (std::min)(first, size);
   const auto begin = m_Rows.begin() + first;
   const auto end = begin + (std::min)(count, size - first);
   m_Removed.insert(m_Removed.end(), begin, end);
   m_Rows.erase(begin, end);
}

void ShownValues::SetCells(IndexType row, const Row& values, IndexType firstColumn, IndexType count)
{
   PRECONDITION(values.size() == m_Columns.size());
   PRECONDITION(firstColumn + count <= m_Columns.size());
   if (row < m_Rows.size())
      std::copy_n(values.begin() + firstColumn, count, m_Rows[row].begin() + firstColumn);
}

std::optional<Float64> ShownValues::Read(IndexType row, IndexType column, const std::_tstring& cellText, const IndirectMeasure& units) const
{
   PRECONDITION_INDEX(column, m_Columns.size());
   const auto text = Trim(cellText);
   auto isShown = [&](const Row& shown) { return text == ToText(m_Columns[column], shown[column], units); };

   // the value must also be right. One from a file might not be.
   const auto value = FromText(m_Columns[column], text, units);
   if (!value)
      return std::nullopt;

   if (row < m_Rows.size() && isShown(m_Rows[row]))
      return m_Rows[row][column];

   for (const auto* pRows : { &m_Rows, &m_Removed })
   {
      const auto found = std::find_if(pRows->begin(), pRows->end(), isShown);
      if (found != pRows->end())
         return (*found)[column];
   }
   return value;
}

Rows ToRows(const std::set<CPGStableFpe>& prestress)
{
   Rows rows;
   for (const auto& fpe : prestress)
   {
      rows.push_back({ fpe.X, fpe.FpeStraight, fpe.XpsStraight, fpe.YpsStraight, static_cast<Float64>(fpe.YpsStraightMeasure),
         fpe.FpeHarped, fpe.XpsHarped, fpe.YpsHarped, static_cast<Float64>(fpe.YpsHarpedMeasure),
         fpe.FpeTemp, fpe.XpsTemp, fpe.YpsTemp, static_cast<Float64>(fpe.YpsTempMeasure) });
   }
   return rows;
}

std::set<CPGStableFpe> ToPrestress(const Rows& rows)
{
   std::set<CPGStableFpe> prestress;
   for (const auto& row : rows)
      prestress.insert(ToFpe(row));
   return prestress;
}

std::optional<RowError> FindPrestressError(const Rows& rows)
{
   std::set<CPGStableFpe> prestress;
   for (IndexType i = 0; i < rows.size(); i++)
   {
      if (!prestress.insert(ToFpe(rows[i])).second)
         return RowError{ i, 0, _T("Another row has the same X. The prestress can be defined only once at a location.") };
   }
   return std::nullopt;
}

Rows ToRows(const WBFL::Stability::Girder& girder)
{
   Rows rows;
   for (IndexType i = 0; i < girder.GetSectionCount(); i++)
   {
      for (auto section : { Section::Start, Section::End })
      {
         Float64 Ag, Ixx, Iyy, Ixy, Xleft, Ytop, Hg, Wtf, Wbf;
         girder.GetSectionProperties(i, section, &Ag, &Ixx, &Iyy, &Ixy, &Xleft, &Ytop, &Hg, &Wtf, &Wbf);

         WBFL::Stability::Point TL, TR, BL, BR;
         girder.GetStressPoints(i, section, &TL, &TR, &BL, &BR);

         // Ytop is in section coordinates, where it is negative. The user sees the distance from the top.
         rows.push_back({ Hg, Wtf, Wbf, Ag, Ixx, Iyy, Ixy, Xleft, -Ytop, girder.GetSectionLength(i), TL.X(), TL.Y(), TR.X(), TR.Y(), BL.X(), BL.Y(), BR.X(), BR.Y() });
      }
   }
   return rows;
}

void SetSections(const Rows& rows, bool bStressPoints, WBFL::Stability::Girder& girder)
{
   PRECONDITION(rows.size() % 2 == 0);
   girder.ClearSections();
   for (IndexType i = 0; i < rows.size(); i += 2)
   {
      const auto& s = rows[i];
      const auto& e = rows[i + 1];
      PRECONDITION(s.size() == std::size(SectionColumns));
      PRECONDITION(e.size() == std::size(SectionColumns));
      const auto section = girder.AddSection(s[SectionLengthColumn], s[3], s[4], s[5], s[6], s[7], -s[8], s[0], s[1], s[2], e[3], e[4], e[5], e[6], e[7], -e[8], e[0], e[1], e[2]);
      if (bStressPoints)
      {
         auto point = [](const Row& row, IndexType n) { return MakePoint(row[SectionStressPointColumn + 2 * n], row[SectionStressPointColumn + 2 * n + 1]); };
         girder.SetStressPoints(section, point(s, 0), point(s, 1), point(s, 2), point(s, 3), point(e, 0), point(e, 1), point(e, 2), point(e, 3));
      }
   }
}

std::optional<RowError> FindSectionError(const Rows& rows)
{
   if (rows.empty())
      return RowError{ 0, 0, _T("The girder must have at least one section.") };

   // rows can be added when more rows are pasted than the grid has
   if (rows.size() % 2 != 0)
      return RowError{ rows.size() - 1, 0, _T("Every section must have two rows, for its start and its end.") };

   return std::nullopt;
}

Rows ToRows(const StressPoints& points)
{
   Rows rows;
   for (const auto& point : points)
      rows.push_back({ point.X(), point.Y() });
   return rows;
}

StressPoints ToStressPoints(const Rows& rows)
{
   StressPoints points;
   PRECONDITION(rows.size() == points.size());
   for (IndexType i = 0; i < points.size(); i++)
      points[i] = MakePoint(rows[i].at(0), rows[i].at(1));
   return points;
}

StressPoints GetStressPoints(const WBFL::Stability::Girder& girder)
{
   StressPoints points;
   girder.GetStressPoints(0, Section::Start, &points[0], &points[1], &points[2], &points[3]);
   return points;
}

Rows ToRows(const std::vector<std::pair<Float64, Float64>>& loads)
{
   Rows rows;
   for (const auto& [X, P] : loads)
      rows.push_back({ X, P == 0 ? 0 : -P }); // not -0
   return rows;
}

std::vector<std::pair<Float64, Float64>> ToPointLoads(const Rows& rows)
{
   // This sorts the rows and not the pairs, because WBFLStability.dll exports the functions of this pair. The Debug link fails
   // if std::sort uses them here and another file has its own.
   Rows sorted;
   for (const auto& row : rows)
      sorted.push_back({ row.at(0), row.at(1) == 0 ? 0 : -row.at(1) });
   std::sort(sorted.begin(), sorted.end());

   std::vector<std::pair<Float64, Float64>> loads;
   for (const auto& row : sorted)
      loads.emplace_back(row[0], row[1]);
   return loads;
}

Rows ToRows(const std::vector<CPGStableLongitudinalRebarData::RebarRow>& bars)
{
   Rows rows;
   for (const auto& bar : bars)
      rows.push_back({ bar.Cover, static_cast<Float64>(bar.BarSize), static_cast<Float64>(bar.NumberOfBars), bar.BarSpacing });
   return rows;
}

std::vector<CPGStableLongitudinalRebarData::RebarRow> ToRebar(const Rows& rows)
{
   std::vector<CPGStableLongitudinalRebarData::RebarRow> bars;
   for (const auto& row : rows)
   {
      PRECONDITION(row.size() == std::size(RebarColumns));
      auto& bar = bars.emplace_back();
      bar.Cover = row[0];
      bar.BarSize = static_cast<Rebar::Size>(static_cast<int>(row[1]));
      bar.NumberOfBars = static_cast<decltype(bar.NumberOfBars)>(row[2]);
      bar.BarSpacing = row[3];
   }
   return bars;
}

std::optional<RowError> FindRebarError(const Rows& rows, Rebar::Type type, Rebar::Grade grade)
{
   const auto bars = ToRebar(rows);
   for (IndexType i = 0; i < bars.size(); i++)
   {
      if (!WBFL::LRFD::RebarPool::GetInstance()->FindRebar(type, grade, bars[i].BarSize))
         return RowError{ i, RebarSizeColumn, std::format(_T("{} bars aren't made of the selected material."), WBFL::LRFD::RebarPool::GetBarSize(bars[i].BarSize)) };

      if (1 < bars[i].NumberOfBars && bars[i].BarSpacing <= 0)
         return RowError{ i, 3, _T("Spacing must be more than zero if there is more than one bar.") };
   }
   return std::nullopt;
}

std::_tstring GetBarSizes(Rebar::Type type, Rebar::Grade grade)
{
   std::_tstring sizes;
   for (auto size : BarSizes)
   {
      if (WBFL::LRFD::RebarPool::GetInstance()->FindRebar(type, grade, size))
         sizes += WBFL::LRFD::RebarPool::GetBarSize(size) + _T("\n");
   }
   return sizes;
}
}
