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

#include "pch.h"
#include "..\Curvel\CurvelRoadwayData.h"
#include <MathEx.h>
#include <System\ExpectThrow.h>
#include <CppUnitTest.h>
#include <algorithm>
#include <format>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace BEToolboxUnitTests
{
   TEST_CLASS(TestCurvelRoadwayData)
   {
      static ProfileData2 CreateTwoCurveProfile()
      {
         // Starts at 100+00, elevation 100, +3%
         ProfileData2 profile;
         profile.Station = 10000;
         profile.Elevation = 100;
         profile.Grade = 0.03;
         profile.VertCurves = { VertCurveData{ 11000, -0.01, 400, 0 }, VertCurveData{ 12500, 0.02, 300, 300 } };
         return profile;
      }

      static void CheckCurve(const CurvelModel& model, Float64 entryGrade, Float64 exitGrade, Float64 station, Float64 elevation, Float64 length)
      {
         Assert::AreEqual(entryGrade, model.EntryGrade, 1e-9);
         Assert::AreEqual(exitGrade, model.ExitGrade, 1e-9);
         Assert::AreEqual(station, model.PVIStation, 1e-9);
         Assert::AreEqual(elevation, model.PVIElevation, 1e-9);
         Assert::AreEqual(length, model.Length, 1e-9);
      }

      // The slope of the surface in the direction left to right, as PGSuper creates it (BridgeAgent, creation of the surface templates)
      static Float64 GetPGSuperElevation(const RoadwaySectionData& section, IndexType templateIdx, Float64 pglElevation, Float64 offsetFromPGL)
      {
         const auto& t = section.RoadwaySectionTemplates[templateIdx];
         std::vector<Float64> points{ 0.0 }; // location of the points between the segments. The first one is at 0.
         std::vector<Float64> slopes{ -t.LeftSlope };
         for (const auto& segment : t.SegmentDataVec)
         {
            slopes.push_back((points.size() < section.AlignmentPointIdx ? -1 : 1) * segment.Slope);
            points.push_back(points.back() + segment.Length);
         }
         slopes.push_back(t.RightSlope);

         auto elevation = [&](Float64 x)
         {
            Float64 y = Min(x, points.front()) * slopes.front();
            for (std::size_t i = 1; i < points.size(); i++) y += (std::clamp(x, points[i - 1], points[i]) - points[i - 1]) * slopes[i];
            return y + Max(0.0, x - points.back()) * slopes.back();
         };
         const Float64 pgl = points[section.ProfileGradePointIdx - 1];
         return pglElevation + elevation(pgl + offsetFromPGL) - elevation(pgl);
      }

   public:

      TEST_METHOD(Export_FirstCurve)
      {
         CurvelModel model;
         SetVerticalCurve(model, CreateTwoCurveProfile(), 0);
         CheckCurve(model, 0.03, -0.01, 11000, 130, 400);
      }

      // The grade of the profile's start was used for every curve: entry grade 3% and elevation 175
      TEST_METHOD(Export_SecondCurve)
      {
         CurvelModel model;
         SetVerticalCurve(model, CreateTwoCurveProfile(), 1);
         CheckCurve(model, -0.01, 0.02, 12500, 115, 600);
      }

      TEST_METHOD(Export_ProfileStartsAtThePVI)
      {
         auto profile = CreateTwoCurveProfile();
         profile.Station = 11000;
         CurvelModel model;
         SetVerticalCurve(model, profile, 0);
         CheckCurve(model, 0.03, -0.01, 11000, 100, 400);
         SetVerticalCurve(model, profile, 1);
         CheckCurve(model, -0.01, 0.02, 12500, 85, 600);
      }

      TEST_METHOD(Export_NoCurves)
      {
         auto profile = CreateTwoCurveProfile();
         profile.VertCurves.clear();
         CurvelModel model;
         SetVerticalCurve(model, profile, 0);
         CheckCurve(model, 0.03, 0.03, 10000, 100, 0);
      }

      TEST_METHOD(Export_NoSuchCurve)
      {
         CurvelModel model;
         WBFL::System::ExpectThrow<WBFL::System::XProgrammingError>([&] { SetVerticalCurve(model, CreateTwoCurveProfile(), 2); });
      }

      TEST_METHOD(ImportedProfile_IsExportedUnchanged)
      {
         CurvelModel model;
         SetVerticalCurve(model, CreateTwoCurveProfile(), 1);
         CurvelModel copy;
         SetVerticalCurve(copy, CreateProfileData(model), 0);
         Assert::IsTrue(model == copy);
      }

      // The segment between the crown and the profile grade line was on the other side of the profile grade line
      TEST_METHOD(ImportedSections_HaveCurvelsElevations)
      {
         for (const Float64 pglOffset : { 10.0, -10.0, 0.0 })
         {
            CurvelModel model;
            model.EntryGrade = 0.03;
            model.ExitGrade = -0.01;
            model.PVIStation = 10100;
            model.PVIElevation = 100;
            model.Length = 200;
            model.bCorrectForSuperelevation = true;
            model.ProfileGradeOffset = pglOffset;
            model.Superelevation = { SuperelevationProfilePoint{ 10000, -0.02, -0.02 }, { 10100, 0.01, -0.03 }, { 10200, 0.04, -0.05 } };

            const std::vector<Float64> offsets{ -30, -20, -10, -5, 0, 5, 10, 20, 30 }; // from the profile grade line
            for (const auto& point : model.Superelevation)
            {
               for (const auto offset : offsets) model.IndividualStations.push_back({ point.Station, offset + pglOffset });
            }
            const auto results = model.Compute();
            const auto section = CreateRoadwaySectionData(model);
            Assert::AreEqual(model.Superelevation.size(), section.RoadwaySectionTemplates.size());

            std::size_t i = 0;
            for (IndexType templateIdx = 0; templateIdx < model.Superelevation.size(); templateIdx++)
            {
               Assert::AreEqual(model.Superelevation[templateIdx].Station, section.RoadwaySectionTemplates[templateIdx].Station);
               for (const auto offset : offsets)
               {
                  const auto& curvel = results.IndividualStations[i++];
                  Assert::AreEqual(curvel.Elevation, GetPGSuperElevation(section, templateIdx, curvel.ProfileElevation, offset), 1e-6,
                     std::format(L"PGL offset {}, template {}, {} from the PGL", pglOffset, templateIdx, offset).c_str());
               }
            }
         }
      }
   };
}
