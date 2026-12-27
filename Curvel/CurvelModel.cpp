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
#include "CurvelModel.h"
#include <CoordGeom\Alignment.h>
#include <CoordGeom\CompoundCurve.h>
#include <CoordGeom\Profile.h>
#include <CoordGeom\Surface.h>
#include <CoordGeom\VerticalCurve.h>
#include <CoordGeom\XCoordGeom.h>
#include <Math\QuadraticSolver.h>
#include <MathEx.h>
#include <algorithm>
#include <cmath>
#include <format>

namespace
{
   constexpr Float64 MaxValue = 1.0e9; // far more than any roadway needs, and small enough for the calculation

   bool IsReasonable(std::initializer_list<Float64> values)
   {
      return std::ranges::all_of(values, [](Float64 value) { return std::isfinite(value) && fabs(value) <= MaxValue; });
   }

   std::optional<Float64> GetSkewAngle(const SkewLine& skewLine)
   {
      try
      {
         return WBFL::COGO::Angle(skewLine.strSkewAngle).GetValue();
      }
      catch (const WBFL::COGO::XCoordGeom&)
      {
         return std::nullopt;
      }
   }

   // Returns the distance along the skew line, from the "L" Line to the offset. Returns nothing if the skew line
   // doesn't get to the offset.
   std::optional<Float64> GetSkewDistance(const SkewLine& skewLine, Float64 skewAngle)
   {
      if (skewLine.OffsetType == SkewLine::AlongSkewFromLLine)
         return skewLine.Offset;

      if (IsZero(skewLine.Radius))
      {
         const Float64 cosSkew = cos(fabs(skewAngle));
         if (IsZero(cosSkew))
            return std::nullopt;

         return (skewLine.Offset - skewLine.CrownOffset) / cosSkew;
      }

      // Using the law of cosines, compute the distance along the skew line
      const Float64 A = skewLine.Radius - (skewLine.Offset - skewLine.CrownOffset);
      const Float64 B = skewLine.Radius;
      const Float64 a = M_PI - skewAngle;
      const auto roots = WBFL::Math::QuadraticSolver(1.0, -2 * B * cos(a), B * B - A * A).Solve();
      if (roots.empty())
         return std::nullopt;

      return -(skewLine.Radius < 0 ? roots.front() : roots.back());
   }

   // The profile, the crown slopes and, for skew lines, the "L" Line
   class CRoadway
   {
   public:
      explicit CRoadway(const CurvelModel& model);

      const WBFL::COGO::VerticalCurve& GetVerticalCurve() const { return *m_VerticalCurve; }

      CurvelPoint GetPoint(const WBFL::COGO::Station& station, Float64 offset) const;
      CurvelPoint GetCrownPoint(const WBFL::COGO::ProfilePoint& point) const;
      CurvelSkewResult GetSkewResult(const SkewLine& skewLine);

   private:
      void CreateSurface(const CurvelModel& model, Float64 minStation, Float64 maxStation);
      void CreateLLine(const SkewLine& skewLine);

      static constexpr IDType ProfileID = 0;

      Float64 m_ProfileGradeOffset;
      std::shared_ptr<WBFL::COGO::Alignment> m_Alignment = WBFL::COGO::Alignment::Create();
      std::shared_ptr<WBFL::COGO::Profile> m_Profile = WBFL::COGO::Profile::Create();
      std::shared_ptr<WBFL::COGO::VerticalCurve> m_VerticalCurve;
      std::shared_ptr<WBFL::COGO::Surface> m_Surface = WBFL::COGO::Surface::Create();
   };

   CRoadway::CRoadway(const CurvelModel& model) :
      m_ProfileGradeOffset(model.bCorrectForSuperelevation ? model.ProfileGradeOffset : 0.0)
   {
      m_Alignment->AddProfile(ProfileID, m_Profile);

      // points on the back and forward grades, outside the curve
      const Float64 distance = Max(100.0, model.Length);
      const Float64 pbgStation = model.PVIStation - distance;
      const Float64 pfgStation = model.PVIStation + distance;
      m_VerticalCurve = WBFL::COGO::VerticalCurve::Create(
         WBFL::COGO::ProfilePoint(pbgStation, model.PVIElevation - model.EntryGrade * distance),
         WBFL::COGO::ProfilePoint(model.PVIStation, model.PVIElevation),
         WBFL::COGO::ProfilePoint(pfgStation, model.PVIElevation + model.ExitGrade * distance),
         model.Length / 2, model.Length / 2);
      m_Profile->AddProfileElement(m_VerticalCurve);

      CreateSurface(model, pbgStation, pfgStation);
   }

   void CRoadway::CreateSurface(const CurvelModel& model, Float64 minStation, Float64 maxStation)
   {
      // Four segments: the crown point is in the middle, the two segments next to it end at the profile grade
      // point (on one side), and the outer ones are as wide as the largest offset needs
      m_Surface->SetSurfaceTemplateSegmentCount(4);
      m_Surface->SetAlignmentPoint(2);
      m_Surface->SetProfileGradePoint(0 < m_ProfileGradeOffset ? 3 : (m_ProfileGradeOffset < 0 ? 1 : 2));
      m_Profile->AddSurface(ProfileID, m_Surface);

      // determine the size of the surface
      Float64 width = 0;
      auto include = [&](Float64 start, Float64 end, Float64 offset)
      {
         minStation = Min(minStation, start);
         maxStation = Max(maxStation, end);
         width = Max(width, fabs(offset));
      };
      for (const auto& station : model.IndividualStations) include(station.Station, station.Station, station.Offset);
      for (const auto& range : model.StationRanges) include(range.StartStation, range.EndStation, range.Offset);
      for (const auto& skewLine : model.SkewLines) include(skewLine.Station, skewLine.Station, skewLine.Offset);

      // expand the surface so it will fit without question
      minStation /= 2;
      maxStation *= 2;
      width *= 2;

      auto addTemplate = [&](Float64 station, const SuperelevationProfilePoint& slopes)
      {
         constexpr auto horizontal = WBFL::COGO::SurfaceTemplateSegment::SlopeType::Horizontal;
         auto surfaceTemplate = m_Surface->CreateSurfaceTemplate(station);
         surfaceTemplate->UpdateSegmentParameters(0, width, -slopes.LeftSlope, horizontal);
         surfaceTemplate->UpdateSegmentParameters(1, fabs(m_ProfileGradeOffset), -slopes.LeftSlope, horizontal);
         surfaceTemplate->UpdateSegmentParameters(2, fabs(m_ProfileGradeOffset), slopes.RightSlope, horizontal);
         surfaceTemplate->UpdateSegmentParameters(3, width, slopes.RightSlope, horizontal);
      };

      const auto superelevation = model.bCorrectForSuperelevation ? model.Superelevation : CurvelModel::GetDefaultSuperelevation();
      addTemplate(minStation, superelevation.front());
      for (const auto& point : superelevation)
         addTemplate(point.Station, point);
      addTemplate(maxStation, superelevation.back());
   }

   CurvelPoint CRoadway::GetPoint(const WBFL::COGO::Station& station, Float64 offset) const
   {
      CurvelPoint point;
      point.Station = station.GetValue();
      point.ProfileElevation = m_Profile->Elevation(ProfileID, station, m_ProfileGradeOffset);
      point.Grade = m_Profile->Grade(station);
      point.Offset = offset;
      point.Elevation = m_Profile->Elevation(ProfileID, station, offset);
      point.LeftSlope = -m_Profile->SurfaceTemplateSegmentSlope(ProfileID, station, 1);
      point.RightSlope = m_Profile->SurfaceTemplateSegmentSlope(ProfileID, station, 2);
      return point;
   }

   CurvelPoint CRoadway::GetCrownPoint(const WBFL::COGO::ProfilePoint& profilePoint) const
   {
      auto point = GetPoint(profilePoint.GetStation(), 0.0);
      point.ProfileElevation = profilePoint.GetElevation();
      return point;
   }

   void CRoadway::CreateLLine(const SkewLine& skewLine)
   {
      m_Alignment->ClearPathElements();

      if (IsZero(skewLine.Radius))
      {
         m_Alignment->SetReferenceStation(0.0);
         return; // the alignment is straight without path elements
      }

      const Float64 radius = fabs(skewLine.Radius);
      const Float64 angle = ToRadians(15.0);
      auto curve = WBFL::COGO::CompoundCurve::Create(
         WBFL::Geometry::Point2d(0, 0),
         WBFL::Geometry::Point2d(3 * radius, 0),
         WBFL::Geometry::Point2d(3 * radius + 3 * radius * cos(angle), -3 * skewLine.Radius * sin(angle)),
         radius);
      m_Alignment->AddPathElement(curve);

      // Define the station at the start of the path such that the station under consideration
      // is at the mid point of the curve
      m_Alignment->SetReferenceStation(skewLine.Station - curve->GetTotalLength() / 2);
   }

   CurvelSkewResult CRoadway::GetSkewResult(const SkewLine& skewLine)
   {
      CreateLLine(skewLine);

      CurvelSkewResult result;
      result.SkewAngle = GetSkewAngle(skewLine).value();
      result.SkewDistance = GetSkewDistance(skewLine, result.SkewAngle).value();

      // the point at the end of the skew line, and its station and offset
      const auto direction = m_Alignment->GetNormal(skewLine.Station).IncrementBy(result.SkewAngle);
      const auto point = m_Alignment->LocatePoint(skewLine.Station, WBFL::COGO::OffsetType::AlongDirection, result.SkewDistance, direction);
      const auto [station, offset] = m_Alignment->StationAndOffset(point);

      result.Point = GetPoint(station, offset + skewLine.CrownOffset);
      return result;
   }
}

std::array<SuperelevationProfilePoint, 3> CurvelModel::GetDefaultSuperelevation()
{
   std::array<SuperelevationProfilePoint, 3> points;
   for (std::size_t i = 0; i < points.size(); i++)
      points[i] = { i * WBFL::Units::ConvertToSysUnits(50.0, WBFL::Units::Measure::Feet), -0.02, -0.02 };
   return points;
}

std::optional<std::_tstring> CurvelModel::FindRoadwayError() const
{
   if (!IsReasonable({ EntryGrade, ExitGrade, PVIStation, PVIElevation, Length }))
      return _T("The vertical curve has a value that is too large.");

   if (Length < 0)
      return _T("The length of the vertical curve can't be less than zero.");

   if (bCorrectForSuperelevation)
   {
      for (const auto& point : Superelevation)
      {
         if (!IsReasonable({ ProfileGradeOffset, point.Station, point.LeftSlope, point.RightSlope }))
            return _T("The superelevation data has a value that is too large.");
      }

      if (!(Superelevation[0].Station < Superelevation[1].Station && Superelevation[1].Station < Superelevation[2].Station))
         return _T("Superelevation Profile Stations must be given in order of increasing station");
   }

   return std::nullopt;
}

std::optional<std::_tstring> CurvelModel::FindError() const
{
   if (auto error = FindRoadwayError())
      return error;

   for (std::size_t i = 0; i < IndividualStations.size(); i++)
   {
      if (!IsReasonable({ IndividualStations[i].Station, IndividualStations[i].Offset }))
         return std::format(_T("Individual station {} has a value that is too large."), i + 1);
   }

   for (std::size_t i = 0; i < StationRanges.size(); i++)
   {
      const auto& range = StationRanges[i];
      if (!IsReasonable({ range.StartStation, range.EndStation, range.Offset }))
         return std::format(_T("Station range {} has a value that is too large."), i + 1);

      if (StationRange::MaxSpaces < range.nSpaces)
         return std::format(_T("Station range {} can't have more than {} spaces."), i + 1, StationRange::MaxSpaces);
   }

   for (std::size_t i = 0; i < SkewLines.size(); i++)
   {
      const auto& skewLine = SkewLines[i];
      if (!IsReasonable({ skewLine.Station, skewLine.Offset, skewLine.Radius, skewLine.CrownOffset }))
         return std::format(_T("Skew line {} has a value that is too large."), i + 1);

      const auto skewAngle = GetSkewAngle(skewLine);
      if (!skewAngle)
         return std::format(_T("Skew line {} has an invalid skew angle."), i + 1);

      if (!GetSkewDistance(skewLine, *skewAngle))
         return std::format(_T("Skew line {} doesn't reach its offset. Check the offset, the skew angle and the radius."), i + 1);
   }

   return std::nullopt;
}

CurvelResults CurvelModel::Compute() const
{
   PRECONDITION(!FindError());

   CRoadway roadway(*this);
   CurvelResults results;

   const auto& curve = roadway.GetVerticalCurve();
   results.BVC = roadway.GetCrownPoint(curve.GetBVC());
   results.EVC = roadway.GetCrownPoint(curve.GetEVC());
   results.Low = roadway.GetCrownPoint(curve.GetLowPoint());
   results.High = roadway.GetCrownPoint(curve.GetHighPoint());

   for (const auto& station : IndividualStations)
      results.IndividualStations.push_back(roadway.GetPoint(station.Station, station.Offset));

   for (const auto& range : StationRanges)
   {
      const Float64 spacing = (range.nSpaces == 0) ? 0.0 : (range.EndStation - range.StartStation) / range.nSpaces;
      auto& points = results.StationRanges.emplace_back();
      Float64 station = range.StartStation;
      for (IndexType i = 0; i <= range.nSpaces; i++, station += spacing)
         points.push_back(roadway.GetPoint(station, range.Offset));
   }

   for (const auto& skewLine : SkewLines)
      results.SkewLines.push_back(roadway.GetSkewResult(skewLine));

   return results;
}
