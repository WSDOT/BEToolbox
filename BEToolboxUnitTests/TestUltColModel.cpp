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
#include "..\UltCol\UltColModel.h"
#include <System\Exception.h>
#include <System\Checks.h>
#include <System\ExpectThrow.h>
#include <System\StructuredLoadXml.h>
#include <System\StructuredSaveXml.h>
#include <System\XmlMutator.h>
#include <Units\Convert.h>
#include <limits>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using WBFL::EAF::UnitMode;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;
using WBFL::System::XStructuredLoad;
using WBFL::Units::ConvertToSysUnits;
using Measure = WBFL::Units::Measure;

namespace BEToolboxUnitTests
{
   namespace
   {
      std::string SaveColumn(const CUltColModel& model, UnitMode unitMode = UnitMode::US)
      {
         auto stream = WBFL::System::CreateMemoryStream("");
         WBFL::System::StructuredSaveXml save;
         save.BeginSave(stream.get());
         model.Save(&save, unitMode);
         save.EndSave();
         return WBFL::System::ReadAllBytes(stream.get());
      }

      UnitMode LoadStream(IStream* pStream, CUltColModel& model)
      {
         WBFL::System::StructuredLoadXml load;
         load.BeginLoad(pStream);
         auto unitMode = model.Load(&load);
         load.EndLoad();
         return unitMode;
      }

      UnitMode LoadColumn(const std::string& file, CUltColModel& model)
      {
         auto stream = WBFL::System::CreateMemoryStream(file);
         return LoadStream(stream.get(), model);
      }

      std::string ReplaceText(std::string file, const std::string& from, const std::string& to)
      {
         auto pos = file.find(from);
         Assert::IsTrue(pos != std::string::npos, L"The test's file doesn't have the text");
         return file.replace(pos, from.size(), to);
      }

      std::string SetValue(const std::string& file, const std::string& name, const std::string& value)
      {
         auto begin = file.find("<" + name + ">"), end = file.find("</" + name + ">");
         Assert::IsTrue(begin != std::string::npos && end != std::string::npos, L"The test's file doesn't have the property");
         begin += name.size() + 2;
         return file.substr(0, begin) + value + file.substr(end);
      }

      CUltColModel CreateColumn()
      {
         CUltColModel model;
         model.Column = WBFL::RCSection::CircularColumn(1.5, 0.08, 0.02, 30.0e6, 420.0e6, 200.0e9);
         model.CompressionStrainLimit = 0.0021;
         model.TensionStrainLimit = 0.0055;
         return model;
      }
   }

   TEST_CLASS(TestUltColModel)
   {
   public:
      TEST_METHOD(NewModel)
      {
         CUltColModel model;
         Assert::IsFalse(model.FindError().has_value());
         Assert::AreEqual(ConvertToSysUnits(72.0, Measure::Inch), model.Column.GetDiameter());
         Assert::AreEqual(0.002, model.CompressionStrainLimit);
         Assert::AreEqual(0.005, model.TensionStrainLimit);
         Assert::IsTrue(CUltColModel::PointCount == model.ComputeInteraction().size());
      }

      // At the last point the whole column is in compression
      TEST_METHOD(Interaction_PlainConcrete_FullCompression)
      {
         auto model = CreateColumn();
         model.Column.SetAs(0);
         const auto points = model.ComputeInteraction();
         const Float64 P = 0.85 * 30.0e6 * M_PI * 1.5 * 1.5 / 4;
         Assert::AreEqual(P, points.back().Pn, 0.0005 * P);
         Assert::AreEqual(0.0, points.back().Mn, 1.0e-6 * P);
         Assert::AreEqual(0.75, points.back().Phi, 1.0e-9);
      }

      // Compression is positive, and the factored values are phi times the nominal ones
      TEST_METHOD(Interaction_SignsAndResistanceFactor)
      {
         const auto points = CreateColumn().ComputeInteraction();
         Assert::IsTrue(points.front().Pn < 0); // the steel is in tension, with very little concrete in compression
         Assert::AreEqual(0.90, points.front().Phi, 1.0e-9);
         Assert::IsTrue(0 < points.back().Pn);
         for (const auto& point : points)
         {
            Assert::IsTrue(0.75 - 1.0e-9 <= point.Phi && point.Phi <= 0.90 + 1.0e-9);
            Assert::AreEqual(point.Phi * point.Mn, point.Mr, 1.0e-3);
            Assert::AreEqual(point.Phi * point.Pn, point.Pr, 1.0e-3);
         }
      }

      TEST_METHOD(FindError_ColumnsThatCantBeAnalyzed)
      {
         auto check = [](auto change)
         {
            auto model = CreateColumn();
            change(model);
            Assert::IsTrue(model.FindError().has_value());
            ExpectThrow<XProgrammingError>([&] { (void)model.ComputeInteraction(); });
         };
         const auto nan = std::numeric_limits<Float64>::quiet_NaN();
         for (auto value : { 0.0, -1.0, 1.0e308, nan })
         {
            check([&](auto& m) { m.Column.SetDiameter(value); });
            check([&](auto& m) { m.Column.SetFc(value); });
            check([&](auto& m) { m.Column.SetFy(value); });
            check([&](auto& m) { m.Column.SetEs(value); });
         }
         for (auto value : { -0.01, 0.75, 1.0, nan }) // the ring would have no radius, or a negative one
            check([&](auto& m) { m.Column.SetCover(value); });
         for (auto value : { -0.01, 2.0, nan }) // more steel than column
            check([&](auto& m) { m.Column.SetAs(value); });
         for (auto value : { -0.001, 0.0020, 1.1, nan }) // 0.0020 is less than the compression limit
            check([&](auto& m) { m.TensionStrainLimit = value; });
         check([](auto& m) { m.CompressionStrainLimit = -0.001; });
      }

      TEST_METHOD(FindError_LimitsOfWhatIsAllowed)
      {
         auto model = CreateColumn();
         model.Column.SetCover(0);
         model.Column.SetAs(0);
         model.TensionStrainLimit = model.CompressionStrainLimit;
         Assert::IsFalse(model.FindError().has_value());
         (void)model.ComputeInteraction();
      }

      TEST_METHOD(File_SaveAndLoad)
      {
         const auto file = SaveColumn(CreateColumn(), UnitMode::SI);
         CUltColModel loaded;
         Assert::IsTrue(LoadColumn(file, loaded) == UnitMode::SI);
         Assert::AreEqual(1.5, loaded.Column.GetDiameter());
         Assert::AreEqual(0.08, loaded.Column.GetCover());
         Assert::AreEqual(0.02, loaded.Column.GetAs());
         Assert::AreEqual(30.0e6, loaded.Column.GetFc());
         Assert::AreEqual(420.0e6, loaded.Column.GetFy());
         Assert::AreEqual(200.0e9, loaded.Column.GetEs());
         Assert::AreEqual(0.0021, loaded.CompressionStrainLimit);
         Assert::AreEqual(0.0055, loaded.TensionStrainLimit);
         Assert::AreEqual(file, SaveColumn(loaded, UnitMode::SI));
      }

      // A version 1 file doesn't have the strain limits
      TEST_METHOD(File_Version10)
      {
         auto model = CreateColumn();
         auto unitMode = LoadColumn("<?xml version=\"1.0\"?>\n<UltCol version=\"1\"><Units>2</Units><Diameter>1.2</Diameter><Cover>0.05</Cover><As>0.01</As><fc>28000000</fc><fy>414000000</fy><Es>200000000000</Es></UltCol>", model);
         Assert::IsTrue(unitMode == UnitMode::US);
         Assert::AreEqual(1.2, model.Column.GetDiameter());
         Assert::AreEqual(0.002, model.CompressionStrainLimit);
         Assert::AreEqual(0.005, model.TensionStrainLimit);
      }

      TEST_METHOD(File_ColumnThatCantBeAnalyzed_Opens)
      {
         CUltColModel model;
         LoadColumn(SetValue(SaveColumn(model), "Cover", "50"), model);
         Assert::IsTrue(model.FindError().has_value());

         // the reader takes an empty value as zero
         LoadColumn(SetValue(SaveColumn(CUltColModel()), "etl", ""), model);
         Assert::AreEqual(0.0, model.TensionStrainLimit);
         Assert::IsTrue(model.FindError().has_value());
      }

      TEST_METHOD(File_Rejected_SaysWhyAndModelDoesNotChange)
      {
         using Reason = XStructuredLoad::Reason;
         const auto file = SaveColumn(CUltColModel());
         auto check = [&](const std::string& damaged, Reason reason)
         {
            auto model = CreateColumn();
            auto e = ExpectThrow<XStructuredLoad>([&] { LoadColumn(damaged, model); });
            Assert::IsTrue(e.GetReasonCode() == reason);
            Assert::AreEqual(SaveColumn(CreateColumn()), SaveColumn(model));
         };
         check(SetValue(file, "Units", "0"), Reason::BadValue);
         check(SetValue(file, "Diameter", "abc"), Reason::BadValue);
         check(SetValue(file, "etl", "0.005x"), Reason::BadValue);
         check(ReplaceText(ReplaceText(file, "<fc>", "<fx>"), "</fc>", "</fx>"), Reason::MissingProperty);
         check(ReplaceText(file, "<fc>", "<fx>"), Reason::InvalidFileFormat); // not XML: the tags don't match
         check(ReplaceText(file, "<UltCol version=\"2\"", "<UltCol version=\"3\""), Reason::BadVersion);
      }

      TEST_METHOD(File_Damaged_LoadsOrIsRejected)
      {
         auto result = WBFL::System::CheckLoadRobustness(SaveColumn(CreateColumn()), 1, 1000, [](IStream* pStream)
         {
            CUltColModel model;
            LoadStream(pStream, model);
            if (!model.FindError()) (void)model.ComputeInteraction();
         });
         for (const auto& failure : result.Failures) Logger::WriteMessage(failure.c_str());
         Assert::IsTrue(result.Failures.empty());
         Assert::IsTrue(0 < result.Loaded);
         Assert::IsTrue(0 < result.Rejected);
      }
   };
}
