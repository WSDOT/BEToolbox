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
#include "..\BoxGdr\BoxGirder.h"
#include <System\Exception.h>
#include <System\Checks.h>
#include <System\ExpectThrow.h>
#include <System\StructuredLoadXml.h>
#include <System\StructuredSaveXml.h>
#include <System\XmlMutator.h>
#include <Units\Convert.h>
#include <Windows.h>
#include <limits>
#include <set>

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
      std::string SaveGirders(const CBoxGirderModel& model, UnitMode unitMode = UnitMode::US)
      {
         auto stream = WBFL::System::CreateMemoryStream("");
         WBFL::System::StructuredSaveXml save;
         save.BeginSave(stream.get());
         model.Save(&save, unitMode);
         save.EndSave();
         return WBFL::System::ReadAllBytes(stream.get());
      }

      UnitMode LoadStream(IStream* pStream, CBoxGirderModel& model)
      {
         WBFL::System::StructuredLoadXml load;
         load.BeginLoad(pStream);
         auto unitMode = model.Load(&load);
         load.EndLoad();
         return unitMode;
      }

      UnitMode LoadGirders(const std::string& file, CBoxGirderModel& model)
      {
         auto stream = WBFL::System::CreateMemoryStream(file);
         return LoadStream(stream.get(), model);
      }

      std::string SetValue(const std::string& file, const std::string& name, const std::string& value)
      {
         auto begin = file.find("<" + name + ">"), end = file.find("</" + name + ">");
         Assert::IsTrue(begin != std::string::npos && end != std::string::npos, L"The test's file doesn't have the property");
         begin += name.size() + 2;
         return file.substr(0, begin) + value + file.substr(end);
      }

      // A box in meters without fillets or cantilevers: every value can be checked by hand
      BoxGirderDimensions CreateBox()
      {
         BoxGirderDimensions box;
         box.D = 2.0; box.W = 6.0; box.T = 0.5; box.N = 3; box.ST = 0.3; box.SB = 0.2;
         box.FT = box.FB = box.EL = box.CL = box.BL = box.ER = box.CR = box.BR = 0;
         return box;
      }

      WBFL::Units::IndirectMeasure CreateUnits(UnitMode unitMode)
      {
         WBFL::Units::IndirectMeasure units;
         units.SpanLength.UnitOfMeasure = unitMode == UnitMode::US ? Measure::Feet : Measure::Meter;
         units.ComponentDim.UnitOfMeasure = unitMode == UnitMode::US ? Measure::Inch : Measure::Millimeter;
         return units;
      }

      std::size_t FindColumn(const std::_tstring& name)
      {
         const auto& columns = BoxGirderGrid::Columns;
         for (std::size_t i = 0; i < columns.size(); i++)
            if (name == columns[i].Name) return i;
         Assert::Fail(L"No such column");
      }
   }

   TEST_CLASS(TestBoxGirder)
   {
   public:
      TEST_METHOD(Properties_HandCalculation)
      {
         auto box = CreateBox();
         Assert::IsFalse(box.FindError().has_value());
         auto p = box.ComputeProperties();

         // 2 voids, each (6 - 3*0.5)/2 = 2.25 wide and 2 - 0.3 - 0.2 = 1.5 high, centroid at 0.2 + 0.75 = 0.95
         const Float64 area = 6.0 * 2.0 - 2 * 2.25 * 1.5;               // 5.25
         const Float64 yb = (12.0 * 1.0 - 6.75 * 0.95) / area;
         const Float64 I = (6.0 * 8.0 / 12 + 12.0 * pow(1.0 - yb, 2)) - (4.5 * pow(1.5, 3) / 12 + 6.75 * pow(0.95 - yb, 2));
         Assert::AreEqual(5.25, area, 1.0e-12);
         Assert::AreEqual(area, p.Area, 1.0e-9);
         Assert::AreEqual(yb, p.Yb, 1.0e-9);
         Assert::AreEqual(2.0 - yb, p.Yt, 1.0e-9);
         Assert::AreEqual(I, p.I, 1.0e-9);
         Assert::AreEqual(I / (2.0 - yb), p.Zt, 1.0e-9);
         Assert::AreEqual(I / yb, p.Zb, 1.0e-9);
         Assert::AreEqual(area * ConvertToSysUnits(160.0, Measure::PCF), p.Weight, 1.0e-6);
      }

      TEST_METHOD(Properties_FilletsAndCantilevers)
      {
         auto box = CreateBox();
         box.FT = 0.2; box.FB = 0.1;            // each void loses 2 triangles of 0.2^2/2 and 2 of 0.1^2/2
         box.EL = 1.0; box.CL = 0.2; box.BL = 0.4; // left: 1.0*(0.2 + 0.4)/2
         box.ER = 1.5; box.CR = 0.2; box.BR = 0.3; // right: 1.5*(0.2 + 0.3)/2
         Assert::AreEqual(5.25 + 2 * (0.04 + 0.01) + 0.3 + 0.375, box.ComputeProperties().Area, 1.0e-9);
      }

      TEST_METHOD(Properties_OneWeb_Solid)
      {
         auto box = CreateBox();
         box.N = 1;
         Assert::IsFalse(box.FindError().has_value());
         Assert::AreEqual(12.0, box.ComputeProperties().Area, 1.0e-9);
      }

      TEST_METHOD(Properties_NewDocument)
      {
         BoxGirderDimensions box;
         Assert::IsFalse(box.FindError().has_value());
         auto p = box.ComputeProperties();
         Assert::AreEqual(ConvertToSysUnits(8.0, Measure::Feet), p.Yt + p.Yb, 1.0e-9);
         Assert::IsTrue(0 < p.Area && 0 < p.I);
      }

      // Dimensions that can't be built used to give wrong properties, and no webs never finished
      TEST_METHOD(FindError_ImpossibleSections)
      {
         auto check = [](auto change)
         {
            auto box = CreateBox();
            change(box);
            Assert::IsTrue(box.FindError().has_value());
            ExpectThrow<XProgrammingError>([&] { (void)box.ComputeProperties(); });
         };
         check([](auto& b) { b.N = 0; });
         check([](auto& b) { b.N = INVALID_INDEX; });
         check([](auto& b) { b.D = 0; });
         check([](auto& b) { b.W = -1; });
         check([](auto& b) { b.T = 0; });
         check([](auto& b) { b.T = 2.0; });                 // the webs fill the box
         check([](auto& b) { b.ST = 1.8; });                // the slabs fill the box
         check([](auto& b) { b.FT = 1.2; });                // wider than half of the void
         check([](auto& b) { b.FT = 1.0; b.FB = 0.6; });    // higher than the void
         check([](auto& b) { b.FT = -0.1; });
         check([](auto& b) { b.EL = -1; });
         check([](auto& b) { b.CL = 2.1; });                // deeper than the box
         check([](auto& b) { b.BR = 2.1; });
         check([](auto& b) { b.EL = 1.0e308; });            // the calculation overflows
         check([](auto& b) { b.D = std::numeric_limits<Float64>::quiet_NaN(); });
      }

      TEST_METHOD(FindError_FilletsThatJustFit)
      {
         auto box = CreateBox();
         box.FT = 1.0; box.FB = 0.5; // together the height of the void
         Assert::IsFalse(box.FindError().has_value());
      }

      // Every column shows its own value, in its own units, and nothing else changes when it is entered
      TEST_METHOD(Grid_EveryColumnReadsAndWritesItsOwnValue)
      {
         for (auto unitMode : { UnitMode::US, UnitMode::SI })
         {
            const auto units = CreateUnits(unitMode);
            const BoxGirderDimensions original;
            std::set<const void*> used;
            for (std::size_t c = 0; c < BoxGirderGrid::Columns.size(); c++)
            {
               auto box = original;
               std::_tstring error;
               Assert::IsTrue(BoxGirderGrid::SetText(box, c, _T("9"), units, &error));
               Assert::IsFalse(box == original);
               Assert::AreEqual(std::_tstring(_T("9")), BoxGirderGrid::GetText(box, c, units));

               for (std::size_t other = 0; other < BoxGirderGrid::Columns.size(); other++)
                  if (other != c)
                     Assert::AreEqual(BoxGirderGrid::GetText(original, other, units), BoxGirderGrid::GetText(box, other, units));
            }
         }
      }

      TEST_METHOD(Grid_ColumnOrderAndUnits)
      {
         const auto units = CreateUnits(UnitMode::US);
         const std::vector<std::_tstring> expected{ _T("D (ft)"), _T("T (in)"), _T("No."), _T("W (ft)"), _T("ST (in)"), _T("SB (in)"), _T("FT (in)"), _T("FB (in)"),
            _T("EL (ft)"), _T("CL (in)"), _T("BL (ft)"), _T("ER (ft)"), _T("CR (in)"), _T("BR (ft)") };
         Assert::AreEqual(expected.size(), BoxGirderGrid::Columns.size());
         for (std::size_t c = 0; c < expected.size(); c++)
            Assert::AreEqual(expected[c], BoxGirderGrid::GetHeading(c, units));

         // a new document's values, as they were always shown
         const std::vector<std::_tstring> values{ _T("8"), _T("12"), _T("3"), _T("24"), _T("7.5"), _T("7"), _T("6"), _T("6"), _T("5"), _T("8.5"), _T("1.21"), _T("5"), _T("8.5"), _T("1.21") };
         for (std::size_t c = 0; c < values.size(); c++)
            Assert::AreEqual(values[c], BoxGirderGrid::GetText(BoxGirderDimensions(), c, units));
      }

      // The grid used to check the web thickness for a whole number, and not the number of webs
      TEST_METHOD(Grid_WebThicknessCanHaveAFraction_WebsCannot)
      {
         const auto units = CreateUnits(UnitMode::US);
         BoxGirderDimensions box;
         std::_tstring error;
         Assert::IsTrue(BoxGirderGrid::SetText(box, FindColumn(_T("T")), _T("10.5"), units, &error));
         Assert::AreEqual(ConvertToSysUnits(10.5, Measure::Inch), box.T, 1.0e-12);
         for (auto text : { _T("3.5"), _T("0"), _T("-1"), _T("1001"), _T(""), _T("abc") })
         {
            error.clear();
            Assert::IsFalse(BoxGirderGrid::SetText(box, FindColumn(_T("No.")), text, units, &error));
            Assert::IsFalse(error.empty());
            Assert::IsTrue(box.N == 3);
         }
      }

      TEST_METHOD(Grid_BadText_RejectedAndNoChange)
      {
         const auto units = CreateUnits(UnitMode::SI);
         for (std::size_t c = 0; c < BoxGirderGrid::Columns.size(); c++)
         {
            for (auto text : { _T(""), _T("  "), _T("abc"), _T("1 2"), _T("5ft"), _T("-1"), _T("1e999"), _T("1e308"), _T("nan"), _T("D (ft)") })
            {
               BoxGirderDimensions box;
               std::_tstring error;
               Assert::IsFalse(BoxGirderGrid::SetText(box, c, text, units, &error));
               Assert::IsFalse(error.empty());
               Assert::IsTrue(box == BoxGirderDimensions());
            }
         }
      }

      // Changing the units reads the grid and fills it again
      TEST_METHOD(Grid_ChangingUnitsManyTimes_ValuesStay)
      {
         const BoxGirderDimensions original;
         auto box = original;
         for (int i = 0; i < 100; i++)
         {
            const auto units = CreateUnits(i % 2 ? UnitMode::US : UnitMode::SI);
            for (std::size_t c = 0; c < BoxGirderGrid::Columns.size(); c++)
            {
               std::_tstring error;
               Assert::IsTrue(BoxGirderGrid::SetText(box, c, BoxGirderGrid::GetText(box, c, units).c_str(), units, &error));
            }
         }
         for (std::size_t c = 0; c < BoxGirderGrid::Columns.size(); c++)
            Assert::AreEqual(BoxGirderGrid::GetText(original, c, CreateUnits(UnitMode::US)), BoxGirderGrid::GetText(box, c, CreateUnits(UnitMode::US)));
      }

      TEST_METHOD(File_SaveAndLoad)
      {
         for (std::size_t count : { 0, 1, 3 })
         {
            CBoxGirderModel model;
            std::vector<BoxGirderDimensions> girders(count, CreateBox());
            for (std::size_t i = 0; i < count; i++) girders[i].N = i + 1;
            model.Girders = girders;
            CBoxGirderModel loaded;
            Assert::IsTrue(LoadGirders(SaveGirders(model, UnitMode::SI), loaded) == UnitMode::SI);
            Assert::IsTrue(loaded.Girders == girders);
         }
      }

      // A file as the program wrote it before the file code moved into CBoxGirderModel
      TEST_METHOD(File_Version10)
      {
         CBoxGirderModel loaded;
         auto unitMode = LoadGirders("<?xml version=\"1.0\"?>\n<BoxGdr version=\"1\"><Units>2</Units><ProblemCount>1</ProblemCount><Problems version=\"1\"><Dimensions version=\"1\">"
            "<D>2</D><T>0.5</T><N>3</N><W>6</W><ST>0.3</ST><SB>0.2</SB><FT>0</FT><FB>0</FB><EL>0</EL><CL>0</CL><BL>0</BL><ER>0</ER><CR>0</CR><BR>0</BR>"
            "</Dimensions></Problems></BoxGdr>", loaded);
         Assert::IsTrue(unitMode == UnitMode::US);
         Assert::IsTrue(loaded.Girders == std::vector<BoxGirderDimensions>{ CreateBox() });
      }

      // An impossible section still opens, so the user can correct it. The report says what is wrong.
      TEST_METHOD(File_ImpossibleSection_Opens)
      {
         CBoxGirderModel loaded;
         LoadGirders(SetValue(SaveGirders(CBoxGirderModel()), "ST", "99"), loaded);
         Assert::IsTrue(loaded.Girders.front().FindError().has_value());
      }

      TEST_METHOD(File_Rejected_SaysWhyAndModelDoesNotChange)
      {
         using Reason = XStructuredLoad::Reason;
         const auto file = SaveGirders(CBoxGirderModel());
         auto check = [&](const std::string& damaged, Reason reason, const std::_tstring& property)
         {
            CBoxGirderModel model;
            model.Girders = { CreateBox(), CreateBox() };
            const auto before = model.Girders;
            auto e = ExpectThrow<XStructuredLoad>([&] { LoadGirders(damaged, model); });
            Assert::IsTrue(e.GetReasonCode() == reason);
            const auto* pProperty = e.FindContextValue(_T("property"));
            Assert::IsNotNull(pProperty);
            Assert::AreEqual(property, *pProperty);
            Assert::IsTrue(model.Girders == before);
         };
         check(SetValue(file, "Units", "0"), Reason::BadValue, _T("Units"));
         check(SetValue(file, "N", "0"), Reason::BadValue, _T("N"));
         check(SetValue(file, "N", "4000000000"), Reason::BadValue, _T("N"));
         check(SetValue(file, "D", "abc"), Reason::BadValue, _T("D"));
         check(SetValue(file, "ProblemCount", "4000000000"), Reason::BadValue, _T("ProblemCount"));
         check(SetValue(file, "ProblemCount", "2"), Reason::MissingProperty, _T("unit Dimensions"));
      }

      TEST_METHOD(File_Damaged_LoadsOrIsRejected)
      {
         auto result = WBFL::System::CheckLoadRobustness(SaveGirders(CBoxGirderModel()), 1, 1000, [](IStream* pStream)
         {
            CBoxGirderModel model;
            LoadStream(pStream, model);
            for (const auto& girder : model.Girders)
               if (!girder.FindError()) (void)girder.ComputeProperties();
         });
         for (const auto& failure : result.Failures) Logger::WriteMessage(failure.c_str());
         Assert::IsTrue(result.Failures.empty());
         Assert::IsTrue(0 < result.Loaded);
         Assert::IsTrue(0 < result.Rejected);
      }
   };
}
