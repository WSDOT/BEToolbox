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
#include "..\GenComp\GenCompFile.h"
#include "TemporaryFiles.h"
#include <System\Checks.h>
#include <System\ExpectThrow.h>
#include <System\XStructuredLoad.h>
#include <System\XStructuredSave.h>
#include <Units\Convert.h>
#include <filesystem>
#include <fstream>
#include <limits>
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
      // A 1 x 2 rectangle with a 3 x 0.5 slab on top
      GenCompModel CreateSection()
      {
         GenCompModel model;
         model.ModularRatio = 0.5;
         model.BasicSection = { { 0, 0 }, { 1, 0 }, { 1, 2 }, { 0, 2 } };
         model.CompositePiece = { { -1, 2 }, { 2, 2 }, { 2, 2.5 }, { -1, 2.5 } };
         return model;
      }

      std::string ReadText(const std::filesystem::path& path)
      {
         std::ifstream file(path, std::ios::binary);
         std::ostringstream text;
         text << file.rdbuf();
         return text.str();
      }

      std::string SaveText(const GenCompModel& model, WBFL::EAF::UnitMode unitMode = WBFL::EAF::UnitMode::US)
      {
         CTemporaryFiles files;
         const std::filesystem::path path(files.CreateName(_T("test_"), _T("GenComp")).value());
         SaveGenCompFile(path, model, unitMode);
         return ReadText(path);
      }

      WBFL::EAF::UnitMode LoadText(const std::string& text, GenCompModel& model)
      {
         CTemporaryFiles files;
         const std::filesystem::path path(files.CreateName(_T("test_"), _T("GenComp")).value());
         std::ofstream(path, std::ios::binary) << text;
         return LoadGenCompFile(path, model);
      }

      std::string Replace(std::string text, const std::string& from, const std::string& to)
      {
         const auto pos = text.find(from);
         Assert::IsTrue(pos != std::string::npos, L"The test's file doesn't have the text");
         return text.replace(pos, from.size(), to);
      }

      // A file with one shape of three points
      std::string CreateFile(const std::string& declaration, const std::string& points)
      {
         return "<?xml version=\"1.0\"?><GenComp xmlns:bxu=\"http://www.wsdot.wa.gov/WBFL/Units\" version=\"2\">" + declaration
            + "<Units>US</Units><ModularRatio>1</ModularRatio><PrimaryShape version=\"2\">" + points + "</PrimaryShape><SecondaryShape version=\"2\"></SecondaryShape></GenComp>";
      }
   }

   TEST_CLASS(TestGenComp)
   {
   public:
      TEST_METHOD(Properties_HandCalculation)
      {
         const auto model = CreateSection();
         Assert::IsFalse(model.FindError().has_value());

         auto basic = model.ComputeBasicProperties();
         Assert::AreEqual(2.0, basic.GetArea(), 1.0e-9);
         Assert::AreEqual(1.0, basic.GetYtop(), 1.0e-9);
         Assert::AreEqual(8.0 / 12, basic.GetIxx(), 1.0e-9);
         Assert::AreEqual(2.0 / 12, basic.GetIyy(), 1.0e-9);

         // the slab counts for half: area 0.75 at y = 2.25
         const Float64 yb = (2.0 * 1.0 + 0.75 * 2.25) / 2.75;
         const Float64 I = 8.0 / 12 + 2.0 * pow(yb - 1.0, 2) + 0.5 * 3 * pow(0.5, 3) / 12 + 0.75 * pow(2.25 - yb, 2);
         auto composite = model.ComputeCompositeProperties();
         Assert::AreEqual(2.75, composite.GetArea(), 1.0e-9);
         Assert::AreEqual(yb, composite.GetYbottom(), 1.0e-9);
         Assert::AreEqual(2.5 - yb, composite.GetYtop(), 1.0e-9);
         Assert::AreEqual(I, composite.GetIxx(), 1.0e-9);
      }

      TEST_METHOD(Properties_AwayFromTheOrigin)
      {
         // the same section somewhere else has the same properties, except for the centroid
         const auto model = CreateSection();
         auto moved = model;
         for (auto* shape : { &moved.BasicSection, &moved.CompositePiece })
         {
            for (auto& point : *shape)
            {
               point.X += 30.0;
               point.Y += 40.0;
            }
         }
         const auto expected = model.ComputeCompositeProperties();
         const auto actual = moved.ComputeCompositeProperties();
         Assert::AreEqual(expected.GetIxx(), actual.GetIxx(), 1.0e-9);
         Assert::AreEqual(expected.GetYtop(), actual.GetYtop(), 1.0e-9);
         Assert::AreEqual(expected.GetYbottom(), actual.GetYbottom(), 1.0e-9);
         Assert::AreEqual(expected.GetXleft(), actual.GetXleft(), 1.0e-9);
         Assert::AreEqual(expected.GetXright(), actual.GetXright(), 1.0e-9);
      }

      TEST_METHOD(Properties_EitherDirection)
      {
         const auto model = CreateSection();
         auto reversed = model;
         std::reverse(reversed.BasicSection.begin(), reversed.BasicSection.end());
         std::reverse(reversed.CompositePiece.begin(), reversed.CompositePiece.end());
         Assert::AreEqual(model.ComputeCompositeProperties().GetArea(), reversed.ComputeCompositeProperties().GetArea(), 1.0e-9);
         Assert::AreEqual(model.ComputeCompositeProperties().GetIxx(), reversed.ComputeCompositeProperties().GetIxx(), 1.0e-9);
      }

      TEST_METHOD(Properties_NoCompositePiece)
      {
         auto model = CreateSection();
         model.CompositePiece.clear();
         Assert::IsFalse(model.FindError().has_value());
         Assert::AreEqual(2.0, model.ComputeCompositeProperties().GetArea(), 1.0e-9);
         Assert::AreEqual(8.0 / 12, model.ComputeCompositeProperties().GetIxx(), 1.0e-9);
      }

      TEST_METHOD(FindError_SectionsWithoutProperties)
      {
         auto check = [](auto change)
         {
            auto model = CreateSection();
            change(model);
            Assert::IsTrue(model.FindError().has_value());
            ExpectThrow<XProgrammingError>([&] { (void)model.ComputeBasicProperties(); });
            ExpectThrow<XProgrammingError>([&] { (void)model.ComputeCompositeProperties(); });
         };
         const auto nan = std::numeric_limits<Float64>::quiet_NaN();
         check([](auto& m) { m = GenCompModel(); });                                   // a new document
         check([](auto& m) { m.BasicSection.resize(2); });
         check([](auto& m) { m.CompositePiece.resize(1); });
         check([](auto& m) { m.BasicSection = { { 0, 0 }, { 1, 1 }, { 2, 2 } }; });      // on a line
         check([](auto& m) { m.CompositePiece = { { 1, 1 }, { 1, 1 }, { 1, 1 } }; });
         check([](auto& m) { m.ModularRatio = -1; });
         check([&](auto& m) { m.ModularRatio = nan; });
         check([&](auto& m) { m.BasicSection[1].X = nan; });
         check([](auto& m) { m.BasicSection[1].Y = 1.0e300; });
      }

      TEST_METHOD(Grid_Text)
      {
         Float64 value = 5;
         Assert::IsTrue(GenCompGrid::ParseText(_T("-7.25"), Measure::Inch, value));
         Assert::AreEqual(WBFL::Units::ConvertToSysUnits(-7.25, Measure::Inch), value, 1.0e-12);
         Assert::AreEqual(std::_tstring(_T("-7.25")), GenCompGrid::GetText(value, Measure::Inch));

         value = 5;
         for (auto text : { _T(""), _T(" "), _T("abc"), _T("1 2"), _T("3in"), _T("1e999"), _T("1e300"), _T("nan"), _T("X (in)") })
         {
            Assert::IsFalse(GenCompGrid::ParseText(text, Measure::Inch, value));
            Assert::AreEqual(5.0, value);
         }
      }

      TEST_METHOD(File_SaveAndLoad)
      {
         auto model = CreateSection();
         model.BasicSection[1].X = 1.0 / 3.0;
         model.ModularRatio = 0.835;
         for (auto unitMode : { WBFL::EAF::UnitMode::US, WBFL::EAF::UnitMode::SI })
         {
            GenCompModel loaded;
            Assert::IsTrue(LoadText(SaveText(model, unitMode), loaded) == unitMode);
            Assert::AreEqual(0.835, loaded.ModularRatio, 1.0e-12);
            Assert::AreEqual(1.0 / 3.0, loaded.BasicSection[1].X, 1.0e-12);
            Assert::AreEqual(model.BasicSection.size(), loaded.BasicSection.size());
            Assert::IsTrue(loaded.CompositePiece == model.CompositePiece);
         }
      }

      // A document saved before any points are entered must open again
      TEST_METHOD(File_NoPoints)
      {
         GenCompModel loaded = CreateSection();
         LoadText(SaveText(GenCompModel()), loaded);
         Assert::IsTrue(loaded == GenCompModel());
      }

      TEST_METHOD(File_Version1)
      {
         auto create = [](const std::string& units)
         {
            return "<?xml version=\"1.0\"?><BEToolbox version=\"1\"><GenComp version=\"1\"><Units>" + units + "</Units><ModularRatio>0.5</ModularRatio>"
               "<PrimaryShape version=\"1\"><PointCount>3</PointCount><Point version=\"1\"><X>0</X><Y>0</Y></Point><Point version=\"1\"><X>2</X><Y>0</Y></Point><Point version=\"1\"><X>0</X><Y>1</Y></Point></PrimaryShape>"
               "<SecondaryShape version=\"1\"><PointCount>0</PointCount></SecondaryShape></GenComp></BEToolbox>";
         };
         GenCompModel model;
         Assert::IsTrue(LoadText(create("1"), model) == WBFL::EAF::UnitMode::SI);
         Assert::IsTrue(LoadText(create("2"), model) == WBFL::EAF::UnitMode::US);
         Assert::AreEqual(0.5, model.ModularRatio);
         Assert::IsTrue(model.BasicSection == std::vector<GenCompPoint>{ { 0, 0 }, { 2, 0 }, { 0, 1 } });
         Assert::IsTrue(model.CompositePiece.empty());
      }

      // The old program kept the declaration when it saved, and the values were converted again the next time
      TEST_METHOD(File_DeclaredUnits_ConvertedOnce)
      {
         const auto file = CreateFile("<bxu:UnitsDeclaration><ConsistentUnits mass=\"kg\" length=\"ft\" time=\"sec\" temperature=\"C\" angle=\"rad\"/></bxu:UnitsDeclaration>",
            "<Point version=\"1\"><X>0</X><Y>0</Y></Point><Point version=\"1\"><X>10</X><Y>0</Y></Point><Point version=\"1\"><X unit=\"in\">12</X><Y>5</Y></Point>");
         GenCompModel model;
         LoadText(file, model);
         for (int i = 0; i < 3; i++)
         {
            Assert::AreEqual(3.048, model.BasicSection[1].X, 1.0e-9);
            Assert::AreEqual(0.3048, model.BasicSection[2].X, 1.0e-9);
            Assert::AreEqual(1.524, model.BasicSection[2].Y, 1.0e-9);
            const auto saved = SaveText(model);
            LoadText(saved, model);
         }
      }

      TEST_METHOD(File_Rejected_SaysWhyAndModelDoesNotChange)
      {
         auto check = [](const std::string& text)
         {
            auto model = CreateSection();
            ExpectThrow<XStructuredLoad>([&] { (void)LoadText(text, model); });
            Assert::IsTrue(model == CreateSection());
         };
         const auto file = SaveText(CreateSection());
         check("");
         check("this isn't XML");
         check("<?xml version=\"1.0\"?><Other/>");
         check(file.substr(0, file.size() / 2));
         check(Replace(file, "<ModularRatio>0.5</ModularRatio>", ""));
         check(Replace(file, "<ModularRatio>0.5</ModularRatio>", "<ModularRatio>NaN</ModularRatio>"));
         check(Replace(file, "<ModularRatio>0.5</ModularRatio>", "<ModularRatio>0,5</ModularRatio>"));
         check(CreateFile("", "<Point version=\"1\"><X>abc</X><Y>0</Y></Point>"));
         check(Replace(file, "<Units>US</Units>", "<Units>metric</Units>"));
         check(CreateFile("", "<Point version=\"1\"><X unit=\"furlong\">1</X><Y>0</Y></Point>"));

         // the generated reader stops at an unknown element, without an error: the last point would be missing
         const std::string point = "<Point version=\"1\"><X>1</X><Y>0</Y></Point>";
         check(CreateFile("", point + "<Pnt/>" + point));

         // the same with units: ConsistentUnits doesn't have a prefix, and feet would be read as meters
         check(CreateFile("<bxu:UnitsDeclaration><bxu:ConsistentUnits mass=\"kg\" length=\"ft\" time=\"sec\" temperature=\"C\" angle=\"rad\"/></bxu:UnitsDeclaration>", point + point + point));
      }

      TEST_METHOD(File_NotThere)
      {
         GenCompModel model;
         ExpectThrow<XStructuredLoad>([&] { (void)LoadGenCompFile("C:\\no such folder\\file.GenComp", model); });
      }

      // The old program said "Export complete"
      TEST_METHOD(Save_CantBeWritten_Throws)
      {
         ExpectThrow<WBFL::System::XStructuredSave>([] { SaveGenCompFile("C:\\no such folder\\file.GenComp", CreateSection(), WBFL::EAF::UnitMode::US); });
      }
   };
}
