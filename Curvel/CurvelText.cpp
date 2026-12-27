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

#include <WBFLTypes.h>
#include "CurvelText.h"
#include <cmath>
#include <CoordGeom\Angle.h>
#include <CoordGeom\Station.h>
#include <CoordGeom\XCoordGeom.h>
#include <System\Tokenizer.h>
#include <MathEx.h>
#include <format>

namespace
{
   using namespace CurvelText;
   using WBFL::Units::IndirectMeasure;

   constexpr LPCTSTR OffsetMeasures[]{ _T("Normal from Crown Line"), _T("Along Skew from L-Line") }; // same order as SkewLine::Type

   std::_tstring Trim(const std::_tstring& text)
   {
      constexpr LPCTSTR space = _T(" \t\r\n");
      const auto first = text.find_first_not_of(space);
      return first == std::_tstring::npos ? std::_tstring() : text.substr(first, text.find_last_not_of(space) - first + 1);
   }

   // The format that a station is shown with is also the one it is read with
   std::optional<Float64> ParseStation(const std::_tstring& text, const IndirectMeasure& units)
   {
      try
      {
         const auto station = WBFL::COGO::Station(Trim(text), units.StationFormat).GetValue();
         if (!std::isfinite(station)) return std::nullopt; // too large a number reads as infinity
         return station;
      }
      catch (const WBFL::COGO::XCoordGeom&)
      {
         return std::nullopt;
      }
   }

   std::_tstring FormatStation(Float64 station, const IndirectMeasure& units)
   {
      return WBFL::COGO::Station(station).AsString(units.StationFormat);
   }

   std::optional<Float64> ParseOffset(const std::_tstring& text, const IndirectMeasure& units)
   {
      auto number = Trim(text);
      Float64 sign = 1;
      if (!number.empty())
      {
         const TCHAR side = number.back();
         const bool bLeft = (side == _T('L') || side == _T('l'));
         if (bLeft || side == _T('R') || side == _T('r'))
         {
            sign = bLeft ? -1 : 1;
            number.pop_back();
            number = Trim(number);
         }
      }

      Float64 value;
      if (!WBFL::System::Tokenizer::ParseDouble(number.c_str(), &value))
         return std::nullopt;

      return WBFL::Units::ConvertToSysUnits(sign * value, units.AlignmentLength.UnitOfMeasure);
   }

   std::_tstring FormatOffset(Float64 offset, const IndirectMeasure& units)
   {
      const auto& length = units.AlignmentLength;
      const Float64 value = IsZero(offset, length.Tol) ? 0.0 : WBFL::Units::ConvertFromSysUnits(offset, length.UnitOfMeasure);
      return std::format(_T("{:.{}f}{}"), fabs(value), (int)length.Precision, value < 0 ? _T(" L") : (0 < value ? _T(" R") : _T("")));
   }

   std::optional<IndexType> ParseSpaces(const std::_tstring& text)
   {
      long value;
      if (!WBFL::System::Tokenizer::ParseLong(Trim(text).c_str(), &value) || value < 0 || (long)StationRange::MaxSpaces < value)
         return std::nullopt;

      return (IndexType)value;
   }

   std::optional<SkewLine::Type> ParseOffsetMeasure(const std::_tstring& text)
   {
      const auto choice = Trim(text);
      for (auto type : { SkewLine::RadialFromCrownLine, SkewLine::AlongSkewFromLLine })
      {
         if (choice == std::to_wstring((int)type) || _tcsicmp(choice.c_str(), OffsetMeasures[type]) == 0)
            return type;
      }
      return std::nullopt;
   }

   std::optional<WBFL::COGO::Angle> ParseAngle(const std::_tstring& text)
   {
      try
      {
         return WBFL::COGO::Angle(Trim(text));
      }
      catch (const WBFL::COGO::XCoordGeom&)
      {
         return std::nullopt;
      }
   }

   constexpr Column IndividualStationColumns[]{ { _T("Station"), Kind::Station }, { _T("Offset"), Kind::Offset } };

   constexpr Column StationRangeColumns[]
   {
      { _T("Start\nStation"), Kind::Station },
      { _T("End\nStation"), Kind::Station },
      { _T("#\nSpaces"), Kind::Spaces },
      { _T("Offset"), Kind::Offset }
   };

   constexpr Column SkewLineColumns[]
   {
      { _T("Station"), Kind::Station },
      { _T("Offset Measure"), Kind::OffsetMeasure },
      { _T("Offset"), Kind::Offset },
      { _T("Skew Angle"), Kind::SkewAngle },
      { _T("L-Line\nRadius"), Kind::Offset },
      { _T("Crown Offset"), Kind::Offset }
   };
}

template <> std::span<const CurvelText::Column> CurvelText::GetColumns<IndividualStation>() { return IndividualStationColumns; }
template <> std::span<const CurvelText::Column> CurvelText::GetColumns<StationRange>() { return StationRangeColumns; }
template <> std::span<const CurvelText::Column> CurvelText::GetColumns<SkewLine>() { return SkewLineColumns; }

std::_tstring CurvelText::GetHeading(const Column& column, const IndirectMeasure& units)
{
   if (column.Kind != Kind::Offset)
      return column.Name;

   return std::format(_T("{}\n({})"), column.Name, units.AlignmentLength.UnitOfMeasure.UnitTag());
}

LPCTSTR CurvelText::GetOffsetMeasures()
{
   static const std::_tstring choices = std::_tstring(OffsetMeasures[0]) + _T("\n") + OffsetMeasures[1];
   return choices.c_str();
}

bool CurvelText::Check(Kind kind, const std::_tstring& text, const IndirectMeasure& units, std::_tstring* pError)
{
   PRECONDITION_NOT_NULL(pError);
   switch (kind)
   {
   case Kind::Station:
      if (ParseStation(text, units)) return true;
      *pError = (units.StationFormat.GetUnitOfMeasure() == WBFL::Units::StationFormat::UnitOfMeasure::Feet)
         ? _T("Invalid station value. Enter the station in the following format: xx+yy.zz")
         : _T("Invalid station value. Enter the station in the following format: xx+yyy.zz");
      return false;

   case Kind::Offset:
      if (ParseOffset(text, units)) return true;
      *pError = _T("Invalid value. Enter a number. Put L after it for left or R for right.");
      return false;

   case Kind::Spaces:
      if (ParseSpaces(text)) return true;
      *pError = std::format(_T("Invalid number of spaces. Enter a whole number from 0 to {}."), StationRange::MaxSpaces);
      return false;

   case Kind::OffsetMeasure:
      if (ParseOffsetMeasure(text)) return true;
      *pError = std::format(_T("Invalid offset measure. Select \"{}\" or \"{}\"."), OffsetMeasures[0], OffsetMeasures[1]);
      return false;

   case Kind::SkewAngle:
      if (ParseAngle(text)) return true;
      *pError = _T("Invalid skew angle value. Enter skew angle in one of the following formats:\n(+|-)dd.ddd\ndd.ddd L|R\n(+|-)dd mm ss.ss\ndd mm ss.ss L|R");
      return false;
   }

   CHECK(false); // every kind returns above
   return false;
}

CurvelText::Row CurvelText::ToRow(const IndividualStation& station, const IndirectMeasure& units)
{
   return { FormatStation(station.Station, units), FormatOffset(station.Offset, units) };
}

CurvelText::Row CurvelText::ToRow(const StationRange& range, const IndirectMeasure& units)
{
   return { FormatStation(range.StartStation, units), FormatStation(range.EndStation, units), std::to_wstring(range.nSpaces), FormatOffset(range.Offset, units) };
}

CurvelText::Row CurvelText::ToRow(const SkewLine& skewLine, const IndirectMeasure& units)
{
   // An angle that isn't right can come from a file. It is shown as it is, so the user can correct it.
   const auto angle = ParseAngle(skewLine.strSkewAngle);
   return { FormatStation(skewLine.Station, units), std::to_wstring((int)skewLine.OffsetType), FormatOffset(skewLine.Offset, units),
      angle ? angle->AsString(_T(",,")) : skewLine.strSkewAngle, FormatOffset(skewLine.Radius, units), FormatOffset(skewLine.CrownOffset, units) };
}

void CurvelText::FromRow(const Row& row, const IndirectMeasure& units, IndividualStation& station)
{
   PRECONDITION(row.size() == GetColumns<IndividualStation>().size());
   station = { ParseStation(row[0], units).value(), ParseOffset(row[1], units).value() };
}

void CurvelText::FromRow(const Row& row, const IndirectMeasure& units, StationRange& range)
{
   PRECONDITION(row.size() == GetColumns<StationRange>().size());
   range = { ParseStation(row[0], units).value(), ParseStation(row[1], units).value(), ParseSpaces(row[2]).value(), ParseOffset(row[3], units).value() };
}

void CurvelText::FromRow(const Row& row, const IndirectMeasure& units, SkewLine& skewLine)
{
   PRECONDITION(row.size() == GetColumns<SkewLine>().size());
   PRECONDITION(ParseAngle(row[3]).has_value());
   skewLine = { ParseStation(row[0], units).value(), ParseOffsetMeasure(row[1]).value(), ParseOffset(row[2], units).value(),
      Trim(row[3]), ParseOffset(row[4], units).value(), ParseOffset(row[5], units).value() };
}
