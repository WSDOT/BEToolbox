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

#include "StdAfx.h"
#include "CurvelChapterBuilder.h"
#include "CurvelModel.h"
#include <CoordGeom\Angle.h>
#include <System\Logger.h>

using namespace WBFL::Reporter;

namespace
{
   // Starts a section of the report, and returns the paragraph for its content
   Paragraph* AddSection(Chapter* pChapter, LPCTSTR lpszHeading)
   {
      Paragraph* pPara = new Paragraph(StyleManager::GetHeadingStyle());
      (*pChapter) << pPara;
      *pPara << lpszHeading;

      pPara = new Paragraph;
      (*pChapter) << pPara;
      return pPara;
   }

   // Writes the values with the display units
   class CReportWriter
   {
   public:
      explicit CReportWriter(const WBFL::Units::IndirectMeasure& units);

      void ReportVerticalCurveData(Chapter* pChapter, const CurvelModel& model);
      void ReportSuperelevationData(Chapter* pChapter, const CurvelModel& model);
      void ReportVerticalCurveElevations(Chapter* pChapter, const CurvelResults& results, bool bCrown);
      void ReportElevations(Chapter* pChapter, const CurvelResults& results, bool bCrown);
      void ReportSkewLines(Chapter* pChapter, const CurvelModel& model, const CurvelResults& results);

   private:
      const WBFL::Units::IndirectMeasure& m_Units;
      Scalar m_Scalar;
      std::_tstring m_strSlopeUnit;

      LengthUnitValue GetLength(bool bShowUnitTag) const;
      WBFL::Reporter::Station GetStation(Float64 station) const { return WBFL::Reporter::Station(station, &m_Units.StationFormat); }

      // The columns that all the tables of elevations have. The crown columns are only for a superelevated roadway.
      static ColumnIndexType GetPointColumnCount(bool bCrown) { return bCrown ? 7 : 3; }
      void WritePointHeadings(Table& table, ColumnIndexType col, bool bCrown) const;
      void WritePoint(Table& table, RowIndexType row, ColumnIndexType col, const CurvelPoint& point, bool bCrown);
   };

   CReportWriter::CReportWriter(const WBFL::Units::IndirectMeasure& units) : m_Units(units)
   {
      m_Scalar.SetWidth(7);
      m_Scalar.SetPrecision(4);
      m_Scalar.SetFormat(WBFL::System::NumericFormatTool::Format::Fixed);
      m_Scalar.SetTolerance(1.0e-6);

      const auto strUnit = m_Units.AlignmentLength.UnitOfMeasure.UnitTag();
      m_strSlopeUnit = _T("(") + strUnit + _T("\\") + strUnit + _T(")");
   }

   LengthUnitValue CReportWriter::GetLength(bool bShowUnitTag) const
   {
      INIT_UV_PROTOTYPE(LengthUnitValue, length, m_Units.AlignmentLength, bShowUnitTag);
      return length;
   }

   void CReportWriter::ReportVerticalCurveData(Chapter* pChapter, const CurvelModel& model)
   {
      auto length = GetLength(true);
      auto* pPara = AddSection(pChapter, _T("Vertical Curve Data"));

      *pPara << _T("PVI Station = ") << GetStation(model.PVIStation);
      *pPara << _T(" ");
      *pPara << _T("PVI Elevation = ") << length.SetValue(model.PVIElevation) << rptNewLine;

      *pPara << _T("Length = ") << length.SetValue(model.Length);
      *pPara << _T(" ");
      *pPara << _T("g1 = ") << m_Scalar.SetValue(model.EntryGrade * 100) << _T("%");
      *pPara << _T(" ");
      *pPara << _T("g2 = ") << m_Scalar.SetValue(model.ExitGrade * 100) << _T("%") << rptNewLine;
   }

   void CReportWriter::ReportSuperelevationData(Chapter* pChapter, const CurvelModel& model)
   {
      auto length = GetLength(true);
      auto* pPara = AddSection(pChapter, _T("Superelevation Data"));

      Table* pTable = StyleManager::CreateDefaultTable(3);
      *pPara << pTable << rptNewLine;

      *pPara << _T("The profile grade point is ") << RPT_OFFSET(model.ProfileGradeOffset, length) << _T(" of crown point");

      (*pTable)(0, 0) << _T("Station");
      (*pTable)(0, 1) << _T("Left Slope") << rptNewLine << m_strSlopeUnit;
      (*pTable)(0, 2) << _T("Right Slope") << rptNewLine << m_strSlopeUnit;

      RowIndexType row = pTable->GetNumberOfHeaderRows();
      for (const auto& point : model.Superelevation)
      {
         (*pTable)(row, 0) << GetStation(point.Station);
         (*pTable)(row, 1) << m_Scalar.SetValue(point.LeftSlope);
         (*pTable)(row, 2) << m_Scalar.SetValue(point.RightSlope);
         row++;
      }
   }

   void CReportWriter::WritePointHeadings(Table& table, ColumnIndexType col, bool bCrown) const
   {
      table(0, col++) << COLHDR(_T("Profile") << rptNewLine << _T("Grade") << rptNewLine << _T("Elevation"), LengthUnitTag, m_Units.AlignmentLength);
      table(0, col++) << _T("Grade") << rptNewLine << _T("(%)");
      if (bCrown)
      {
         table(0, col++) << COLHDR(_T("Offset") << rptNewLine << _T("from") << rptNewLine << _T("Crown"), LengthUnitTag, m_Units.AlignmentLength);
         table(0, col++) << COLHDR(_T("Crown") << rptNewLine << _T("Offset") << rptNewLine << _T("Elevation"), LengthUnitTag, m_Units.AlignmentLength);
         table(0, col++) << _T("Crown") << rptNewLine << _T("Slope") << rptNewLine << _T("Left") << rptNewLine << m_strSlopeUnit;
         table(0, col++) << _T("Crown") << rptNewLine << _T("Slope") << rptNewLine << _T("Right") << rptNewLine << m_strSlopeUnit;
      }
   }

   void CReportWriter::WritePoint(Table& table, RowIndexType row, ColumnIndexType col, const CurvelPoint& point, bool bCrown)
   {
      auto length = GetLength(false);
      table(row, col++) << GetStation(point.Station);
      table(row, col++) << length.SetValue(point.ProfileElevation);
      table(row, col++) << m_Scalar.SetValue(point.Grade * 100);
      if (bCrown)
      {
         table(row, col++) << RPT_OFFSET(point.Offset, length);
         table(row, col++) << length.SetValue(point.Elevation);
         table(row, col++) << m_Scalar.SetValue(point.LeftSlope);
         table(row, col++) << m_Scalar.SetValue(point.RightSlope);
      }
   }

   void CReportWriter::ReportVerticalCurveElevations(Chapter* pChapter, const CurvelResults& results, bool bCrown)
   {
      auto* pPara = AddSection(pChapter, _T("Vertical Curve Elevations"));
      Table* pTable = StyleManager::CreateDefaultTable(1 + GetPointColumnCount(bCrown));
      *pPara << pTable << rptNewLine;

      (*pTable)(0, 0) << _T("");
      (*pTable)(0, 1) << _T("Station");
      WritePointHeadings(*pTable, 2, bCrown);

      RowIndexType row = pTable->GetNumberOfHeaderRows();
      for (auto [lpszName, pPoint] : { std::pair(_T("BVC"), &results.BVC), std::pair(_T("EVC"), &results.EVC), std::pair(_T("Low"), &results.Low), std::pair(_T("High"), &results.High) })
      {
         (*pTable)(row, 0) << lpszName;
         WritePoint(*pTable, row++, 1, *pPoint, bCrown);
      }
   }

   void CReportWriter::ReportElevations(Chapter* pChapter, const CurvelResults& results, bool bCrown)
   {
      if (results.IndividualStations.empty() && results.StationRanges.empty())
         return;

      auto* pPara = AddSection(pChapter, _T("Elevations"));
      Table* pTable = StyleManager::CreateDefaultTable(GetPointColumnCount(bCrown));
      *pPara << pTable << rptNewLine;

      (*pTable)(0, 0) << _T("Station");
      WritePointHeadings(*pTable, 1, bCrown);

      RowIndexType row = pTable->GetNumberOfHeaderRows();
      for (const auto& point : results.IndividualStations)
         WritePoint(*pTable, row++, 0, point, bCrown);

      for (const auto& points : results.StationRanges)
      {
         for (const auto& point : points)
            WritePoint(*pTable, row++, 0, point, bCrown);

         row++; // an empty row between the ranges
      }
   }

   void CReportWriter::ReportSkewLines(Chapter* pChapter, const CurvelModel& model, const CurvelResults& results)
   {
      if (results.SkewLines.empty())
         return;

      auto* pPara = AddSection(pChapter, _T("Skew Line Elevations"));
      Table* pTable = StyleManager::CreateDefaultTable(5 + GetPointColumnCount(true));
      *pPara << pTable << rptNewLine;

      (*pTable)(0, 0) << _T("Skew Angle");
      (*pTable)(0, 1) << COLHDR(_T("Radius"), LengthUnitTag, m_Units.AlignmentLength);
      (*pTable)(0, 2) << COLHDR(_T("Crown") << rptNewLine << _T("Offset"), LengthUnitTag, m_Units.AlignmentLength);
      (*pTable)(0, 3) << _T("L-Line") << rptNewLine << _T("Station");
      (*pTable)(0, 4) << COLHDR(_T("Skew") << rptNewLine << _T("Distance"), LengthUnitTag, m_Units.AlignmentLength);
      (*pTable)(0, 5) << _T("Offset") << rptNewLine << _T("Point") << rptNewLine << _T("Station");
      WritePointHeadings(*pTable, 6, true);

      auto length = GetLength(false);
      RowIndexType row = pTable->GetNumberOfHeaderRows();
      for (std::size_t i = 0; i < results.SkewLines.size(); i++, row++)
      {
         const auto& skewLine = model.SkewLines[i];
         const auto& result = results.SkewLines[i];
         (*pTable)(row, 0) << WBFL::COGO::Angle(result.SkewAngle).AsString();
         (*pTable)(row, 1) << RPT_OFFSET(skewLine.Radius, length);
         (*pTable)(row, 2) << RPT_OFFSET(skewLine.CrownOffset, length);
         (*pTable)(row, 3) << GetStation(skewLine.Station);
         (*pTable)(row, 4) << RPT_OFFSET(result.SkewDistance, length);
         WritePoint(*pTable, row, 5, result.Point, true);
      }
   }
}

CCurvelChapterBuilder::CCurvelChapterBuilder(const CCurvelSession& session) : m_Session(session)
{
}

LPCTSTR CCurvelChapterBuilder::GetName() const
{
   return _T("Curvel");
}

Uint16 CCurvelChapterBuilder::GetMaxLevel() const
{
   return 1;
}

Chapter* CCurvelChapterBuilder::Build(const std::shared_ptr<const WBFL::ReportMgr::ReportSpecification>& pRptSpec,Uint16 level) const
{
   const auto& model = m_Session.GetModel();
   CReportWriter writer(m_Session.GetDisplayUnits());

   Chapter* pChapter = new Chapter;
   writer.ReportVerticalCurveData(pChapter, model);

   const bool bCrown = model.bCorrectForSuperelevation;
   if (bCrown)
      writer.ReportSuperelevationData(pChapter, model);

   // Input that can't be computed can come from a file. The wizard doesn't accept it.
   auto error = model.FindError();
   CurvelResults results;
   if (!error)
   {
      try
      {
         results = model.Compute();
      }
      catch (const WBFL::System::XBase& e)
      {
         WBFL::System::Logger::Exception(_T("BEToolbox.Curvel"), e, WBFL::System::LogSeverity::Warning);
         error = _T("Check the input.");
      }
   }

   if (error)
   {
      auto* pPara = AddSection(pChapter, _T("Elevations"));
      *pPara << _T("The elevations can't be computed. ") << *error << rptNewLine;
      return pChapter;
   }

   writer.ReportVerticalCurveElevations(pChapter, results, bCrown);
   writer.ReportElevations(pChapter, results, bCrown);
   writer.ReportSkewLines(pChapter, model, results);
   return pChapter;
}
