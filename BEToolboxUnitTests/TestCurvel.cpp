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
#include <CppUnitTest.h>
#include "..\Curvel\CurvelFile.h"
#include "..\Curvel\CurvelText.h"
#include "..\TemporaryFiles.h"
#include <CoordGeom\Angle.h>
#include <System\Checks.h>
#include <System\ExpectThrow.h>
#include <System\XStructuredLoad.h>
#include <System\XStructuredSave.h>
#include <Units\Convert.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <functional>
#include <limits>
#include <random>
#include <sstream>
#include <tchar.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;
using WBFL::System::XStructuredLoad;
using Measure = WBFL::Units::Measure;

namespace BEToolboxUnitTests
{
   namespace
   {
      Float64 FromFeet(Float64 value) { return WBFL::Units::ConvertToSysUnits(value, Measure::Feet); }
      Float64 ToFeet(Float64 value) { return WBFL::Units::ConvertFromSysUnits(value, Measure::Feet); }

      constexpr auto Normal = SkewLine::RadialFromCrownLine;
      constexpr auto Along = SkewLine::AlongSkewFromLLine;

      // The skew lines in TestFiles\Test1_New.Curvel and the results the program gave in 2013, from
      // TestFiles\Test1_New.Curvel.pdf [ft]
      struct SkewLineTest
      {
         Float64 Station;
         SkewLine::Type OffsetType;
         Float64 Offset;
         LPCTSTR SkewAngle;
         Float64 Radius;
         Float64 CrownOffset;

         Float64 SkewDistance;
         Float64 PointStation;
         Float64 ProfileElevation;
         Float64 PointOffset;
         Float64 Elevation;
      };

      constexpr SkewLineTest SkewLineTests[]
      {
         { 28640, Normal, -32, _T("07 00 30.0 L"), 2100, -4,   -28.208, 28636.6, 66.351, -32.0, 65.951 },
         { 29000, Normal, -17, _T("00 00 00.0 L"), 0, 0,   -17.0, 29000.0, 75.000, -17.0, 74.900 },
         { 28640, Along, -32, _T("07 00 00.0 L"), 2100, -4,   -32.0, 28636.16, 66.341, -35.765, 65.865 },
         { 2900, Along, -17, _T("00 00 00.0 L"), 0, 0,   -17.0, 2900.0, -546.180, -17.0, -546.280 },
         { 28640, Normal, -32, _T("07 00 00.0 L"), 2100, 4,   -36.266, 28635.65, 66.329, -32.0, 65.929 },
         { 28640, Along, -32, _T("07 00 00.0 L"), 2100, 4,   -32.0, 28636.16, 66.341, -27.765, 66.025 },
         { 28640, Normal, 32, _T("07 00 00.0 L"), 2100, -4,   36.275, 28644.5, 66.539, 32.0, 66.139 },
         { 28640, Along, 32, _T("07 00 00.0 L"), 2100, -4,   32.0, 28643.96, 66.526, 27.758, 66.211 },
         { 28640, Normal, 32, _T("07 00 00.0 L"), 2100, 4,   28.213, 28643.48, 66.515, 32.0, 66.115 },
         { 28640, Along, 32, _T("07 00 00.0 L"), 2100, 4,   32.0, 28643.96, 66.526, 35.758, 66.051 },
         { 28600, Normal, -32, _T("07 00 00.0 L"), -2100, -4,   -28.213, 28596.52, 65.397, -32.0, 64.997 },
         { 28600, Along, -32, _T("07 00 00.0 L"), -2100, -4,   -32.0, 28596.04, 65.386, -35.758, 64.911 },
         { 28600, Normal, -32, _T("07 00 00.0 L"), -2100, 4,   -36.275, 28595.5, 65.373, -32.0, 64.973 },
         { 28600, Along, -32, _T("07 00 00.0 L"), -2100, 4,   -32.0, 28596.04, 65.386, -27.758, 65.071 },
         { 28600, Normal, 32, _T("07 00 00.0 L"), -2100, -4,   36.266, 28604.35, 65.583, 32.0, 65.183 },
         { 28600, Along, 32, _T("07 00 00.0 L"), -2100, -4,   32.0, 28603.84, 65.571, 27.765, 65.256 },
         { 28600, Normal, -32, _T("07 00 00.0 R"), 2100, -4,   -28.207, 28603.39, 65.561, -32.0, 65.161 },
         { 28600, Along, -32, _T("07 00 00.0 R"), 2100, -4,   -32.0, 28603.84, 65.571, -35.765, 65.096 },
         { 28600, Normal, -32, _T("07 00 00.0 R"), 2100, 4,   -36.266, 28604.35, 65.583, -32.0, 65.183 },
         { 28600, Along, -32, _T("07 00 00.0 R"), 2100, 4,   -32.0, 28603.84, 65.571, -27.765, 65.256 },
         { 28600, Normal, 32, _T("07 00 00.0 R"), 2100, 4,   28.213, 28596.52, 65.397, 32.0, 64.997 },
         { 28600, Along, 32, _T("07 00 00.0 R"), 2100, 4,   32.0, 28596.04, 65.386, 35.758, 64.911 },
         { 28600, Normal, 32, _T("07 00 00.0 R"), -2100, -4,   36.266, 28595.65, 65.377, 32.0, 64.977 },
         { 28600, Along, 32, _T("07 00 00.0 R"), -2100, -4,   32.0, 28596.16, 65.389, 27.765, 65.073 },
         { 28600, Normal, -32, _T("07 00 00.0 r"), -2100, 4,   -36.275, 28604.5, 65.587, -32.0, 65.187 },
         { 28600, Along, -32, _T("07 00 00.0 r"), -2100, 4,   -32.0, 28603.96, 65.574, -27.758, 65.259 },
      };

      // The vertical curve and superelevation in TestFiles\Test1_New.Curvel
      CurvelModel CreateModel()
      {
         CurvelModel model;
         model.EntryGrade = 0.0238;
         model.ExitGrade = -0.0416;
         model.PVIStation = FromFeet(30150);
         model.PVIElevation = FromFeet(102.37);
         model.Length = FromFeet(400);
         model.bCorrectForSuperelevation = true;
         model.ProfileGradeOffset = FromFeet(-12);
         model.Superelevation[0] = { FromFeet(29697.1), -0.02, -0.02 };
         model.Superelevation[1] = { FromFeet(29877.1), 0.02, -0.02 };
         model.Superelevation[2] = { FromFeet(30192.1), 0.09, -0.09 };
         return model;
      }

      SkewLine CreateSkewLine(const SkewLineTest& test)
      {
         return { FromFeet(test.Station), test.OffsetType, FromFeet(test.Offset), test.SkewAngle, FromFeet(test.Radius), FromFeet(test.CrownOffset) };
      }

      // A model with something of everything
      CurvelModel CreateFullModel()
      {
         auto model = CreateModel();
         model.IndividualStations = { { FromFeet(30000), FromFeet(-20) }, { FromFeet(30150), 0 } };
         model.StationRanges = { { FromFeet(30000), FromFeet(30400), 4, FromFeet(10) }, { FromFeet(30000), FromFeet(30000), 0, 0 } };
         for (const auto& test : SkewLineTests)
            model.SkewLines.push_back(CreateSkewLine(test));
         return model;
      }

      void CheckPoint(const CurvelPoint& point, Float64 station, Float64 profileElevation, Float64 grade, Float64 offset, Float64 elevation, Float64 leftSlope, Float64 rightSlope)
      {
         Assert::AreEqual(station, ToFeet(point.Station), 0.00501);
         Assert::AreEqual(profileElevation, ToFeet(point.ProfileElevation), 0.000501);
         Assert::AreEqual(grade, point.Grade * 100, 0.0000501);
         Assert::AreEqual(offset, ToFeet(point.Offset), 0.000501);
         Assert::AreEqual(elevation, ToFeet(point.Elevation), 0.000501);
         Assert::AreEqual(leftSlope, point.LeftSlope, 0.0000501);
         Assert::AreEqual(rightSlope, point.RightSlope, 0.0000501);
      }

      // The parts of the program's display units that the grids use
      WBFL::Units::IndirectMeasure CreateUnits(bool bUS)
      {
         WBFL::Units::IndirectMeasure units;
         units.AlignmentLength = WBFL::Units::LengthData(bUS ? Measure::Feet : Measure::Meter, 0.0001, 9, 3, WBFL::System::NumericFormatTool::Format::Fixed);
         units.StationFormat = bUS ? WBFL::Units::StationFormats::US : WBFL::Units::StationFormats::SI;
         return units;
      }

      std::string ReadText(const std::filesystem::path& path)
      {
         std::ifstream file(path, std::ios::binary);
         std::ostringstream text;
         text << file.rdbuf();
         return text.str();
      }

      std::string SaveText(const CurvelModel& model)
      {
         CTemporaryFiles files;
         const std::filesystem::path path(files.CreateName(_T("test_"), _T("Curvel")).value());
         SaveCurvelFile(path, model);
         return ReadText(path);
      }

      void LoadText(const std::string& text, CurvelModel& model)
      {
         CTemporaryFiles files;
         const std::filesystem::path path(files.CreateName(_T("test_"), _T("Curvel")).value());
         std::ofstream(path, std::ios::binary) << text;
         LoadCurvelFile(path, model);
      }

      // Checks that the text isn't a file, and that the model isn't changed
      void CheckRejected(const std::string& text)
      {
         const auto before = CreateModel();
         auto model = before;
         try
         {
            LoadText(text, model);
         }
         catch (const XStructuredLoad&)
         {
            Assert::IsTrue(before == model);
            return;
         }
         Assert::Fail((L"This was read: " + std::wstring(text.begin(), text.end())).c_str());
      }

      std::string Replace(std::string text, const std::string& from, const std::string& to)
      {
         const auto pos = text.find(from);
         Assert::IsTrue(pos != std::string::npos);
         return text.replace(pos, from.size(), to);
      }

      // A version 1 file
      std::string GetVersion1(const std::string& root, const std::string& correct)
      {
         return "<?xml version=\"1.0\"?>\r\n<" + root + " version=\"1\"><Curvel version=\"1\">"
            "<VerticalCurveData version=\"1\"><g1>0.02</g1><g2>-0.03</g2><PVIStation>1000</PVIStation><PVIElevation>50</PVIElevation><Length>120</Length></VerticalCurveData>"
            "<SuperelevationData version=\"1\"><CorrectForSuperelevation>" + correct + "</CorrectForSuperelevation><ProfileGradeOffset>-3.5</ProfileGradeOffset>"
            "<SuperelevationProfilePoint version=\"1\"><Station>900</Station><LeftSlope>-0.01</LeftSlope><RightSlope>-0.02</RightSlope>"
            "<Station>1000</Station><LeftSlope>0.03</LeftSlope><RightSlope>-0.04</RightSlope>"
            "<Station>1100</Station><LeftSlope>0.05</LeftSlope><RightSlope>-0.06</RightSlope></SuperelevationProfilePoint></SuperelevationData>"
            "<IndividualStations version=\"1\"><NumPoints>1</NumPoints><IndividualStation version=\"1\"><Station>950</Station><Offset>4</Offset></IndividualStation></IndividualStations>"
            "<StationRanges version=\"1\"><NumPoints>0</NumPoints></StationRanges>"
            "<SkewLines version=\"1\"><NumPoints>2</NumPoints>"
            "<SkewLine version=\"1\"><Station>990</Station><OffsetType>0</OffsetType><Offset>-9</Offset><SkewAngle>07 00 30.0 L</SkewAngle><Radius>640</Radius><CrownOffset>-1.5</CrownOffset></SkewLine>"
            "<SkewLine version=\"1\"><Station>995</Station><OffsetType>1</OffsetType><Offset>8</Offset><SkewAngle>5 R</SkewAngle><Radius>0</Radius><CrownOffset>0</CrownOffset></SkewLine>"
            "</SkewLines></Curvel></" + root + ">";
      }
   }

   TEST_CLASS(TestCurvel)
   {
   public:
      TEST_METHOD(VerticalCurve2013Results)
      {
         const auto results = CreateModel().Compute();
         CheckPoint(results.BVC, 29950.00, 97.610, 2.3800, 0, 97.176, 0.0362, -0.0362);
         CheckPoint(results.EVC, 30350.00, 94.050, -4.1600, 0, 92.970, 0.0900, -0.0900);
         CheckPoint(results.Low, 30350.00, 94.050, -4.1600, 0, 92.970, 0.0900, -0.0900);
         CheckPoint(results.High, 30095.57, 99.342, 0.0000, 0, 98.520, 0.0685, -0.0685);
      }

      TEST_METHOD(ProfileGradeRightOfCrown2013Results)
      {
         // TestFiles\Test2_New.Curvel
         auto model = CreateModel();
         model.ProfileGradeOffset *= -1;
         const auto results = model.Compute();
         CheckPoint(results.BVC, 29950.00, 97.610, 2.3800, 0, 98.044, 0.0362, -0.0362);
         CheckPoint(results.EVC, 30350.00, 94.050, -4.1600, 0, 95.130, 0.0900, -0.0900);
         CheckPoint(results.High, 30095.57, 99.342, 0.0000, 0, 100.165, 0.0685, -0.0685);
      }

      TEST_METHOD(SkewLines2013Results)
      {
         for (Float64 side : { -1.0, 1.0 }) // the crown slopes are the same on both sides there, so the results are too
         {
            auto model = CreateFullModel();
            model.ProfileGradeOffset = FromFeet(12 * side);
            const auto results = model.Compute();
            Assert::AreEqual(std::size(SkewLineTests), results.SkewLines.size());
            for (std::size_t i = 0; i < results.SkewLines.size(); i++)
            {
               const auto& test = SkewLineTests[i];
               const auto& result = results.SkewLines[i];
               Assert::AreEqual(WBFL::COGO::Angle(test.SkewAngle).GetValue(), result.SkewAngle, 1e-12);
               Assert::AreEqual(test.SkewDistance, ToFeet(result.SkewDistance), 0.000501);
               CheckPoint(result.Point, test.PointStation, test.ProfileElevation, 2.38, test.PointOffset, test.Elevation, -0.02, -0.02);
            }
         }
      }

      TEST_METHOD(StationsByHand)
      {
         // A curve from 0 to 200, from +4% to -4%: y = 10 + 0.04x - 0.0002x^2, with a 2% crown
         CurvelModel model;
         model.EntryGrade = 0.04;
         model.ExitGrade = -0.04;
         model.PVIStation = 100;
         model.PVIElevation = 14;
         model.Length = 200;
         model.bCorrectForSuperelevation = true;
         model.Superelevation = { { { 0, -0.02, -0.02 }, { 100, -0.02, -0.02 }, { 200, -0.02, -0.02 } } };
         model.IndividualStations = { { 50, 5 }, { -50, -5 }, { 250, 0 } };
         model.StationRanges = { { 0, 200, 4, 10 }, { 200, 100, 2, 0 }, { 100, 150, 0, 0 } };

         const auto results = model.Compute();
         auto check = [](const CurvelPoint& point, Float64 station, Float64 profile, Float64 grade, Float64 elevation)
         {
            Assert::AreEqual(station, point.Station, 1e-9);
            Assert::AreEqual(profile, point.ProfileElevation, 1e-9);
            Assert::AreEqual(grade, point.Grade, 1e-9);
            Assert::AreEqual(elevation, point.Elevation, 1e-9);
         };
         Assert::AreEqual((std::size_t)3, results.IndividualStations.size());
         check(results.IndividualStations[0], 50, 11.5, 0.02, 11.4);
         check(results.IndividualStations[1], -50, 8, 0.04, 7.9); // before the curve
         check(results.IndividualStations[2], 250, 8, -0.04, 8); // after the curve

         Assert::AreEqual((std::size_t)3, results.StationRanges.size());
         Assert::AreEqual((std::size_t)5, results.StationRanges[0].size());
         check(results.StationRanges[0][0], 0, 10, 0.04, 9.8);
         check(results.StationRanges[0][2], 100, 12, 0, 11.8);
         check(results.StationRanges[0][4], 200, 10, -0.04, 9.8);
         Assert::AreEqual((std::size_t)3, results.StationRanges[1].size()); // a range can go back on station
         check(results.StationRanges[1][1], 150, 11.5, -0.02, 11.5);
         Assert::AreEqual((std::size_t)1, results.StationRanges[2].size()); // no spaces: only the start
         check(results.StationRanges[2][0], 100, 12, 0, 12);

         check(results.High, 100, 12, 0, 12);
      }

      TEST_METHOD(NoVerticalCurve)
      {
         CurvelModel model; // the default model must give results for a new document's report
         Assert::IsFalse(model.FindError().has_value());
         const auto results = model.Compute();
         Assert::AreEqual(0.0, results.BVC.ProfileElevation, 1e-12);
         Assert::AreEqual(-0.02, results.BVC.LeftSlope, 1e-12);

         // two grades that meet without a curve
         model.EntryGrade = 0.01;
         model.ExitGrade = 0.03;
         model.PVIElevation = 5;
         model.IndividualStations = { { -10, 0 }, { 10, 0 } };
         const auto grades = model.Compute();
         Assert::AreEqual(4.9, grades.IndividualStations[0].ProfileElevation, 1e-12);
         Assert::AreEqual(5.3, grades.IndividualStations[1].ProfileElevation, 1e-12);
      }

      TEST_METHOD(SuperelevationIsOnlyUsedWhenWanted)
      {
         auto model = CreateFullModel();
         model.bCorrectForSuperelevation = false;
         auto plain = model;
         plain.ProfileGradeOffset = 0;
         plain.Superelevation = CurvelModel::GetDefaultSuperelevation();
         const auto a = model.Compute(), b = plain.Compute();
         Assert::AreEqual(b.EVC.Elevation, a.EVC.Elevation);
         Assert::AreEqual(b.SkewLines[0].Point.Elevation, a.SkewLines[0].Point.Elevation);
         Assert::AreEqual(-0.02, a.EVC.LeftSlope, 1e-12);
      }

      TEST_METHOD(Errors)
      {
         Assert::IsFalse(CreateFullModel().FindError().has_value());

         auto check = [](LPCTSTR lpszText, const std::function<void(CurvelModel&)>& change)
         {
            auto model = CreateFullModel();
            change(model);
            const auto error = model.FindError();
            Assert::IsTrue(error.has_value(), lpszText);
            Assert::IsTrue(error->find(lpszText) != std::_tstring::npos, error->c_str());
            ExpectThrow<XProgrammingError>([&] { (void)model.Compute(); });
         };
         constexpr Float64 nan = std::numeric_limits<Float64>::quiet_NaN();
         check(_T("length"), [](auto& m) { m.Length = -1; });
         check(_T("vertical curve"), [](auto& m) { m.EntryGrade = nan; });
         check(_T("vertical curve"), [](auto& m) { m.PVIStation = 1e300; });
         check(_T("increasing"), [](auto& m) { m.Superelevation[1].Station = m.Superelevation[0].Station; });
         check(_T("increasing"), [](auto& m) { m.Superelevation[2].Station = 0; });
         check(_T("superelevation"), [](auto& m) { m.Superelevation[2].LeftSlope = nan; });
         check(_T("Individual station 2"), [](auto& m) { m.IndividualStations[1].Offset = nan; });
         check(_T("Station range 1"), [](auto& m) { m.StationRanges[0].EndStation = nan; });
         check(_T("Station range 2"), [](auto& m) { m.StationRanges[1].nSpaces = StationRange::MaxSpaces + 1; });
         check(_T("Skew line 3"), [](auto& m) { m.SkewLines[2].Radius = nan; });
         check(_T("skew angle"), [](auto& m) { m.SkewLines[2].strSkewAngle = _T("abc"); });
         check(_T("skew angle"), [](auto& m) { m.SkewLines[2].strSkewAngle = _T(""); });

         // a line along the "L" Line never gets to the offset
         check(_T("Skew line 2 doesn't reach"), [](auto& m) { m.SkewLines[1].strSkewAngle = _T("90"); });
         // inside a circle with a radius of 100, a line at 60 degrees gets no closer to the center than 86.6
         check(_T("Skew line 1 doesn't reach"), [](auto& m) { m.SkewLines[0] = { 1000, Normal, 20, _T("60"), 100, 0 }; });

         // the superelevation can be wrong if it isn't used
         auto model = CreateFullModel();
         model.Superelevation[1].Station = 0;
         model.bCorrectForSuperelevation = false;
         Assert::IsFalse(model.FindError().has_value());
         Assert::IsFalse(model.FindRoadwayError().has_value());
      }

      TEST_METHOD(CellText)
      {
         using namespace CurvelText;
         std::_tstring error;

         const auto us = CreateUnits(true), si = CreateUnits(false);

         // a station is read with the format it is shown with
         for (const auto* pUnits : { &us, &si })
         {
            IndividualStation station{ 9051.676, -3.048 };
            const auto row = ToRow(station, *pUnits);
            Assert::AreEqual(pUnits == &us ? _T("296+97.10") : _T("9+051.676"), row[0].c_str());
            Assert::AreEqual(pUnits == &us ? _T("10.000 L") : _T("3.048 L"), row[1].c_str());
            Assert::IsTrue(Check(Kind::Station, row[0], *pUnits, &error));

            IndividualStation read;
            FromRow(row, *pUnits, read);
            Assert::AreEqual(station.Station, read.Station, 0.002);
            Assert::AreEqual(station.Offset, read.Offset, 1e-9);
         }
         Assert::IsFalse(Check(Kind::Station, _T("9+051.676"), us, &error));
         Assert::IsTrue(error.find(_T("xx+yy.zz")) != std::_tstring::npos);
         Assert::IsFalse(Check(Kind::Station, _T("296+97.10"), si, &error));
         Assert::IsTrue(error.find(_T("xx+yyy.zz")) != std::_tstring::npos);
         for (auto text : { _T(""), _T("abc"), _T("12+"), _T("1e999") })
            Assert::IsFalse(Check(Kind::Station, text, us, &error), text);

         IndividualStation station;
         for (auto [text, offset] : { std::pair(_T("12.5"), 12.5), std::pair(_T(" 12.5 R "), 12.5), std::pair(_T("12.5l"), -12.5), std::pair(_T("-12.5"), -12.5), std::pair(_T("0"), 0.0) })
         {
            Assert::IsTrue(Check(Kind::Offset, text, us, &error), text);
            FromRow({ _T("1+00"), text }, us, station);
            Assert::AreEqual(offset, ToFeet(station.Offset), 1e-9);
         }
         for (auto text : { _T(""), _T("L"), _T("abc"), _T("1,234.5"), _T("12 ft"), _T("12 L R"), _T("1e999"), _T("nan") })
            Assert::IsFalse(Check(Kind::Offset, text, us, &error), text);

         for (auto text : { _T("0"), _T("7"), _T("10000") })
            Assert::IsTrue(Check(Kind::Spaces, text, us, &error), text);
         for (auto text : { _T(""), _T("-1"), _T("2.5"), _T("abc"), _T("10001"), _T("99999999999") })
            Assert::IsFalse(Check(Kind::Spaces, text, us, &error), text);

         for (auto text : { _T("0"), _T("1"), _T("Along Skew from L-Line"), _T("normal from crown line") })
            Assert::IsTrue(Check(Kind::OffsetMeasure, text, us, &error), text);
         for (auto text : { _T(""), _T("2"), _T("-1"), _T("Skew") })
            Assert::IsFalse(Check(Kind::OffsetMeasure, text, us, &error), text);

         for (auto text : { _T("12.5"), _T("-12.5"), _T("12.5 L"), _T("7 00 30 R") })
            Assert::IsTrue(Check(Kind::SkewAngle, text, us, &error), text);
         for (auto text : { _T(""), _T("abc"), _T("7 70 00"), _T("-12 L") })
            Assert::IsFalse(Check(Kind::SkewAngle, text, us, &error), text);

         ExpectThrow<XProgrammingError>([&] { FromRow({ _T("1+00") }, us, station); });
         ExpectThrow<XProgrammingError>([&] { Check(Kind::Offset, _T("1"), us, nullptr); });
      }

      TEST_METHOD(RowsKeepTheLocations)
      {
         const auto us = CreateUnits(true), si = CreateUnits(false);
         const auto model = CreateFullModel();
         for (const auto* pUnits : { &us, &si })
         {
            for (const auto& range : model.StationRanges)
            {
               const auto row = CurvelText::ToRow(range, *pUnits);
               StationRange read;
               CurvelText::FromRow(row, *pUnits, read);
               Assert::AreEqual(range.StartStation, read.StartStation, 0.002);
               Assert::AreEqual(range.EndStation, read.EndStation, 0.002);
               Assert::AreEqual(range.nSpaces, read.nSpaces);
               Assert::AreEqual(range.Offset, read.Offset, 0.001);
               Assert::IsTrue(row == CurvelText::ToRow(read, *pUnits)); // reading and showing again changes nothing
            }

            for (const auto& skewLine : model.SkewLines)
            {
               const auto row = CurvelText::ToRow(skewLine, *pUnits);
               const auto columns = CurvelText::GetColumns<SkewLine>();
               std::_tstring error;
               for (std::size_t i = 0; i < columns.size(); i++)
                  Assert::IsTrue(CurvelText::Check(columns[i].Kind, row[i], *pUnits, &error), row[i].c_str());

               SkewLine read;
               CurvelText::FromRow(row, *pUnits, read);
               Assert::IsTrue(skewLine.OffsetType == read.OffsetType);
               Assert::AreEqual(skewLine.Offset, read.Offset, 0.001);
               Assert::AreEqual(skewLine.Radius, read.Radius, 0.001);
               Assert::AreEqual(skewLine.CrownOffset, read.CrownOffset, 0.001);
               Assert::AreEqual(WBFL::COGO::Angle(skewLine.strSkewAngle).GetValue(), WBFL::COGO::Angle(read.strSkewAngle).GetValue(), 1e-7);
               Assert::IsTrue(row == CurvelText::ToRow(read, *pUnits));
            }
         }

         // an angle from a file that isn't right is shown as it is
         SkewLine skewLine;
         skewLine.strSkewAngle = _T("abc");
         Assert::AreEqual(_T("abc"), CurvelText::ToRow(skewLine, us)[3].c_str());
      }

      TEST_METHOD(Headings)
      {
         const auto us = CreateUnits(true), si = CreateUnits(false);
         Assert::AreEqual(_T("Station"), CurvelText::GetHeading(CurvelText::GetColumns<SkewLine>()[0], us).c_str());
         Assert::AreEqual(_T("L-Line\nRadius\n(ft)"), CurvelText::GetHeading(CurvelText::GetColumns<SkewLine>()[4], us).c_str());
         Assert::AreEqual(_T("Offset\n(m)"), CurvelText::GetHeading(CurvelText::GetColumns<StationRange>()[3], si).c_str());
         Assert::AreEqual(_T("Normal from Crown Line\nAlong Skew from L-Line"), CurvelText::GetOffsetMeasures());
      }

      TEST_METHOD(SaveAndLoad)
      {
         for (const auto& model : { CreateFullModel(), CreateModel(), CurvelModel() })
         {
            CurvelModel loaded = CreateFullModel();
            LoadText(SaveText(model), loaded);
            Assert::AreEqual(SaveText(model), SaveText(loaded)); // the file has 15 digits, so the values can differ in the last one
            Assert::AreEqual(model.PVIStation, loaded.PVIStation, 1e-9);
            Assert::AreEqual(model.SkewLines.size(), loaded.SkewLines.size());
         }

         // the superelevation is only in the file if it is used
         auto model = CreateFullModel();
         model.bCorrectForSuperelevation = false;
         CurvelModel loaded;
         LoadText(SaveText(model), loaded);
         Assert::IsFalse(loaded.bCorrectForSuperelevation);
         Assert::AreEqual(0.0, loaded.ProfileGradeOffset);
         Assert::IsTrue(CurvelModel::GetDefaultSuperelevation() == loaded.Superelevation);

         // text with characters that XML uses, and input that can't be computed
         model.SkewLines[0].strSkewAngle = _T("<&>");
         model.Length = -1;
         LoadText(SaveText(model), loaded);
         Assert::AreEqual(_T("<&>"), loaded.SkewLines[0].strSkewAngle.c_str());
         Assert::IsTrue(loaded.FindError().has_value());
      }

      TEST_METHOD(Version1Files)
      {
         // the first files had PGSuper as their root, see TestFiles\Test1_New.Curvel
         for (auto root : { "BEToolbox", "PGSuper" })
         {
            CurvelModel model;
            LoadText(GetVersion1(root, "-1"), model);

            CurvelModel expected;
            expected.EntryGrade = 0.02;
            expected.ExitGrade = -0.03;
            expected.PVIStation = 1000;
            expected.PVIElevation = 50;
            expected.Length = 120;
            expected.bCorrectForSuperelevation = true;
            expected.ProfileGradeOffset = -3.5;
            expected.Superelevation = { { { 900, -0.01, -0.02 }, { 1000, 0.03, -0.04 }, { 1100, 0.05, -0.06 } } };
            expected.IndividualStations = { { 950, 4 } };
            expected.SkewLines = { { 990, Normal, -9, _T("07 00 30.0 L"), 640, -1.5 }, { 995, Along, 8, _T("5 R"), 0, 0 } };
            Assert::IsTrue(expected == model);

            LoadText(GetVersion1(root, "0"), model);
            Assert::IsFalse(model.bCorrectForSuperelevation);
            Assert::IsTrue(expected.SkewLines == model.SkewLines);
         }
      }

      TEST_METHOD(DeclaredUnits)
      {
         // The file's lengths are in feet
         const std::string text = Replace(SaveText(CreateFullModel()), "<VerticalCurveData", "<bxu:UnitsDeclaration xmlns:bxu=\"http://www.wsdot.wa.gov/WBFL/Units\"><ConsistentUnits mass=\"kg\" length=\"ft\" time=\"sec\" temperature=\"C\" angle=\"rad\"/></bxu:UnitsDeclaration><VerticalCurveData");
         CurvelModel model;
         LoadText(text, model);
         const auto expected = CreateFullModel();
         Assert::AreEqual(FromFeet(expected.Length), model.Length, 1e-9);
         Assert::AreEqual(FromFeet(expected.PVIStation), model.PVIStation, 1e-9);
         Assert::AreEqual(FromFeet(expected.ProfileGradeOffset), model.ProfileGradeOffset, 1e-9);
         Assert::AreEqual(FromFeet(expected.Superelevation[2].Station), model.Superelevation[2].Station, 1e-9);
         Assert::AreEqual(FromFeet(expected.IndividualStations[0].Offset), model.IndividualStations[0].Offset, 1e-9);
         Assert::AreEqual(FromFeet(expected.StationRanges[0].EndStation), model.StationRanges[0].EndStation, 1e-9);
         Assert::AreEqual(FromFeet(expected.SkewLines[0].Radius), model.SkewLines[0].Radius, 1e-9);
         Assert::AreEqual(expected.EntryGrade, model.EntryGrade, 1e-12); // has no unit

         // saved again, the lengths are in system units and the declaration is gone
         CurvelModel again;
         LoadText(SaveText(model), again);
         Assert::AreEqual(SaveText(model), SaveText(again));
      }

      TEST_METHOD(DamagedFiles)
      {
         const auto text = SaveText(CreateFullModel());
         CheckRejected("");
         CheckRejected("abc");
         CheckRejected("2.38,-4.16,102.37,400,30150\r\n1\r\n-12\r\n"); // the mainframe program's format, TestFiles\Test1_Old.Curvel
         CheckRejected("<?xml version=\"1.0\"?><Other/>");
         CheckRejected(text.substr(0, text.size() / 2));
         CheckRejected(Replace(text, "<g1>0.0238", "<g1>abc"));
         CheckRejected(Replace(text, "<g1>0.0238", "<g1>INF"));
         CheckRejected(Replace(text, "RadialFromCrownLine", "Sideways"));
         CheckRejected(Replace(text, "<IndividualStations version", "<Unknown/><IndividualStations version")); // hides everything after it
         CheckRejected(Replace(text, "<SkewLine version", "<Unknown/><SkewLine version"));

         const auto first = text.find("<SuperelevationProfilePoint"), last = text.find("</SuperelevationProfilePoint>") + 29;
         CheckRejected(text.substr(0, first) + text.substr(last)); // two points
         CheckRejected(text.substr(0, last) + text.substr(first, last - first) + text.substr(last)); // four points

         for (auto value : { "-4", "2.5", "abc", "" }) // the generated reader gives a number for all of these
            CheckRejected(Replace(text, "<NumSpaces>4", std::string("<NumSpaces>") + value));
         for (auto value : { "", "12x", "1,5" })
            CheckRejected(Replace(text, "<Radius>640.08", std::string("<Radius>") + value));

         CurvelModel model;
         ExpectThrow<XStructuredLoad>([&] { LoadCurvelFile(_T("Z:\\not there\\a.Curvel"), model); });
         ExpectThrow<WBFL::System::XStructuredSave>([&] { SaveCurvelFile(_T("Z:\\not there\\a.Curvel"), model); });
      }

      TEST_METHOD(RandomDamage)
      {
         // Whatever happens to a file, it is read or rejected. What is read is either computed or has an error.
         const auto text = SaveText(CreateFullModel());
         std::mt19937 random(20261226);
         int nRead = 0, nRejected = 0;
         for (int i = 0; i < 200; i++)
         {
            auto damaged = text;
            for (int n = 1 + random() % 3; 0 < n; n--)
            {
               const auto pos = random() % damaged.size();
               switch (random() % 4)
               {
               case 0: damaged[pos] = (char)(32 + random() % 95); break;
               case 1: damaged.erase(pos, 1 + random() % 20); break;
               case 2: damaged.insert(pos, 1, (char)('0' + random() % 10)); break;
               default: damaged.resize(pos + 1); break;
               }
            }

            auto model = CreateModel();
            try
            {
               LoadText(damaged, model);
               nRead++;
               if (!model.FindError())
                  (void)model.Compute();
            }
            catch (const XStructuredLoad&)
            {
               nRejected++;
               Assert::IsTrue(CreateModel() == model);
            }
         }
         Assert::IsTrue(10 < nRead && 100 < nRejected, (std::to_wstring(nRead) + L" read, " + std::to_wstring(nRejected) + L" rejected").c_str());
      }
   };
}
