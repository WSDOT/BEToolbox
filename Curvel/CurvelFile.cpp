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
#include "CurvelFile.h"
#include <Curvel.h>
#include <System\XStructuredLoad.h>
#include <Units\UnitsXML.h>
#include <cmath>

namespace
{
   Float64 CheckValue(Float64 value)
   {
      if (!std::isfinite(value)) // XML has INF and NaN
         THROW_LOAD(BadValue, nullptr);
      return value;
   }

   SkewLine::Type GetOffsetType(const OffsetType& type)
   {
      return type == OffsetType::AlongSkewFromLLine ? SkewLine::AlongSkewFromLLine : SkewLine::RadialFromCrownLine;
   }
}

void LoadCurvelFile(const std::filesystem::path& file, CurvelModel& model)
{
   // the values are converted from the file's units to system units
   const auto curvel = CreateCurvelModel(file.c_str(), WBFL::Units::UnitsXML::CreateSystemUnitManager());

   CurvelModel loaded;

   const auto& curve = curvel->VerticalCurveData();
   loaded.EntryGrade = CheckValue(curve.g1());
   loaded.ExitGrade = CheckValue(curve.g2());
   loaded.PVIStation = CheckValue(curve.PVIStation());
   loaded.PVIElevation = CheckValue(curve.PVIElevation());
   loaded.Length = CheckValue(curve.Length());

   if (const auto& superelevation = curvel->SuperelevationData(); superelevation.present())
   {
      const auto& points = superelevation->CrownSlope().SuperelevationProfilePoint();
      if (points.size() != loaded.Superelevation.size())
         THROW_LOAD(InvalidFileFormat, nullptr);

      loaded.bCorrectForSuperelevation = true;
      loaded.ProfileGradeOffset = CheckValue(superelevation->ProfileGradeOffset());
      for (std::size_t i = 0; i < loaded.Superelevation.size(); i++)
         loaded.Superelevation[i] = { CheckValue(points[i].Station()), CheckValue(points[i].LeftSlope()), CheckValue(points[i].RightSlope()) };
   }

   if (const auto& stations = curvel->IndividualStations(); stations.present())
   {
      for (const auto& station : stations->IndividualStation())
         loaded.IndividualStations.push_back({ CheckValue(station.Station()), CheckValue(station.Offset()) });
   }

   if (const auto& ranges = curvel->StationRanges(); ranges.present())
   {
      for (const auto& range : ranges->StationRange())
         loaded.StationRanges.push_back({ CheckValue(range.StartStation()), CheckValue(range.EndStation()), (IndexType)range.NumSpaces(), CheckValue(range.Offset()) });
   }

   if (const auto& skewLines = curvel->SkewLines(); skewLines.present())
   {
      for (const auto& skewLine : skewLines->SkewLine())
      {
         loaded.SkewLines.push_back({ CheckValue(skewLine.Station()), GetOffsetType(skewLine.OffsetType()), CheckValue(skewLine.Offset()),
            skewLine.SkewAngle().c_str(), CheckValue(skewLine.Radius()), CheckValue(skewLine.CrownOffset()) });
      }
   }

   model = std::move(loaded);
}

void SaveCurvelFile(const std::filesystem::path& file, const CurvelModel& model)
{
   // A new object every time. One that was read can have a declaration of units that no longer fits its values.
   const auto curvel = CreateCurvelModel();

   curvel->VerticalCurveData(VerticalCurveDataType(model.EntryGrade, model.ExitGrade, model.PVIStation, model.PVIElevation, model.Length));

   if (model.bCorrectForSuperelevation)
   {
      CrownSlopeType crownSlope;
      for (const auto& point : model.Superelevation)
         crownSlope.SuperelevationProfilePoint().push_back(SuperelevationProfilePointType(point.Station, point.LeftSlope, point.RightSlope));
      curvel->SuperelevationData(SuperelevationDataType(model.ProfileGradeOffset, crownSlope));
   }

   // the schema doesn't have empty lists
   if (!model.IndividualStations.empty())
   {
      IndividualStationsType stations;
      for (const auto& station : model.IndividualStations)
         stations.IndividualStation().push_back(IndividualStationType(station.Station, station.Offset));
      curvel->IndividualStations(stations);
   }

   if (!model.StationRanges.empty())
   {
      StationRangesType ranges;
      for (const auto& range : model.StationRanges)
         ranges.StationRange().push_back(StationRangeType(range.StartStation, range.EndStation, range.nSpaces, range.Offset));
      curvel->StationRanges(ranges);
   }

   if (!model.SkewLines.empty())
   {
      SkewLinesType skewLines;
      for (const auto& skewLine : model.SkewLines)
      {
         const auto type = skewLine.OffsetType == SkewLine::AlongSkewFromLLine ? OffsetType::AlongSkewFromLLine : OffsetType::RadialFromCrownLine;
         skewLines.SkewLine().push_back(SkewLineType(skewLine.Station, type, skewLine.Offset, skewLine.strSkewAngle.c_str(), skewLine.Radius, skewLine.CrownOffset));
      }
      curvel->SkewLines(skewLines);
   }

   SaveCurvelModel(file.c_str(), *curvel);
}
