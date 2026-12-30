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
#include "..\GirComp\GirCompModel.h"
#include <System\Exception.h>
#include <System\Checks.h>
#include <System\ExpectThrow.h>
#include <System\StructuredLoadXml.h>
#include <System\StructuredSaveXml.h>
#include <System\XmlMutator.h>
#include <Units\Convert.h>
#include <Windows.h>
#include <limits>
#include <random>
#include <set>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using WBFL::EAF::UnitMode;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;
using WBFL::System::XStructuredLoad;
using WBFL::Units::ConvertFromSysUnits;
using WBFL::Units::ConvertToSysUnits;
using BeamType = CompositeGirder::BeamType;
using Measure = WBFL::Units::Measure;

namespace BEToolboxUnitTests
{
   namespace
   {
      std::string SaveModel(const CGirCompModel& model, UnitMode unitMode = UnitMode::US)
      {
         auto stream = WBFL::System::CreateMemoryStream("");
         WBFL::System::StructuredSaveXml save;
         save.BeginSave(stream.get());
         model.Save(&save, unitMode);
         save.EndSave();
         return WBFL::System::ReadAllBytes(stream.get());
      }

      UnitMode LoadStream(IStream* pStream, CGirCompModel& model)
      {
         WBFL::System::StructuredLoadXml load;
         load.BeginLoad(pStream);
         auto unitMode = model.Load(&load);
         load.EndLoad();
         return unitMode;
      }

      UnitMode LoadModel(const std::string& file, CGirCompModel& model)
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

      WBFL::Units::IndirectMeasure CreateUnits(UnitMode unitMode)
      {
         const bool bUS = unitMode == UnitMode::US;
         WBFL::Units::IndirectMeasure units;
         units.ComponentDim.UnitOfMeasure = bUS ? Measure::Inch : Measure::Millimeter;
         units.Area.UnitOfMeasure = bUS ? Measure::Inch2 : Measure::Millimeter2;
         units.MomentOfInertia.UnitOfMeasure = bUS ? Measure::Inch4 : Measure::Millimeter4;
         return units;
      }

      CompositeGirder CreateGirder(BeamType type)
      {
         CompositeGirder girder;
         girder.Type = type;
         if (type != BeamType::BuiltUp) girder.SetRolledSection(*FindRolledSection(_T("W44X335")));
         girder.ClearUnusedValues();
         return girder;
      }

      const BeamType AllTypes[] = { BeamType::Rolled, BeamType::General, BeamType::BuiltUp };

      struct Part { Float64 A, y, I; }; // y from the bottom of the girder

      Part Rectangle(Float64 w, Float64 h, Float64 bottom) { return { w * h, bottom + h / 2, w * h * h * h / 12 }; }

      // The girder's parts, bottom flange first, top flange last
      std::vector<Part> GetSteel(const CompositeGirder& g)
      {
         if (g.Type != BeamType::BuiltUp) return { { g.Area, g.D / 2, g.I } };
         return { Rectangle(g.wBotFlange, g.tBotFlange, 0), Rectangle(g.tWeb, g.D, g.tBotFlange), Rectangle(g.wTopFlange, g.tTopFlange, g.tBotFlange + g.D) };
      }

      // Checks the composite properties against the parallel axis theorem, computed here in steel units
      void CheckComposite(const CompositeGirder& g, std::size_t i)
      {
         const Float64 N = g.N[i];
         auto parts = GetSteel(g);
         const Float64 H = g.GetGirderDepth();
         for (auto slab : { Rectangle(g.wTopFlange, g.G, H), Rectangle(g.wSlab, g.tSlab, H + g.G) })
            parts.push_back({ slab.A / N, slab.y, slab.I / N });

         Float64 A = 0, Ay = 0, I = 0;
         for (const auto& part : parts) { A += part.A; Ay += part.A * part.y; }
         const Float64 y = Ay / A;
         for (const auto& part : parts) I += part.I + part.A * pow(part.y - y, 2);
         auto Q = [&](std::size_t first, std::size_t last) { Float64 q = 0; for (auto p = first; p <= last; p++) q += parts[p].A * (parts[p].y - y); return q; };

         const auto properties = g.ComputeCompositeProperties(i);
         if (abs(H - y) < 1.0e-9) return; // either answer is right
         Assert::AreEqual(y < H, properties.has_value());
         if (!properties) return;

         auto same = [](Float64 expected, Float64 actual) { Assert::AreEqual(expected, actual, 1.0e-6 * (std::max)(abs(expected), 1.0e-4)); };
         same(y, properties->Yb);
         same(H - y, properties->Yt);
         same(H + g.G + g.tSlab - y, properties->Yslab);
         same(I, properties->Steel.I);
         same(I / y, properties->Steel.Sb);
         same(N * I, properties->Concrete.I); // the girder is transformed to concrete, so everything is N times larger
         same(N * I / y, properties->Concrete.Sb);
         if (1.0e-3 < H - y)
         {
            same(I / (H - y), properties->Steel.St);
            same(N * I / (H - y), properties->Concrete.St);
            same(N * I / (H + g.G + g.tSlab - y), properties->SSlab);
         }
         const std::size_t last = parts.size() - 1;
         same(Q(last - 1, last), properties->QSlab);
         if (g.Type == BeamType::BuiltUp)
         {
            same(Q(last - 2, last), properties->QSlabAndTopFlange);
            same(-Q(0, 0), properties->QBottomFlange); // the parts above the flange have the same moment, with the other sign
         }
      }
   }

   TEST_CLASS(TestGirComp)
   {
   public:
      TEST_METHOD(RolledSections_ListIsSound)
      {
         const auto& sections = GetRolledSections();
         Assert::AreEqual(std::size_t(273), sections.size());
         std::set<std::_tstring> names;
         for (const auto& section : sections)
         {
            Assert::IsTrue(names.insert(section.Name).second);
            Assert::IsTrue(FindRolledSection(section.Name) == &section);

            // W<depth>X<weight>: steel weighs 3.4 lb/ft for each square inch
            const auto x = section.Name.find(_T('X'));
            const Float64 weight = std::stod(section.Name.substr(x + 1)), depth = std::stod(section.Name.substr(1, x - 1));
            Assert::AreEqual(1.0, ConvertFromSysUnits(section.Area, Measure::Inch2) * 3.4 / weight, 0.05);
            const Float64 D = ConvertFromSysUnits(section.D, Measure::Inch);
            Assert::IsTrue(0.85 * depth < D && D < 1.6 * depth);
            const Float64 k = section.I / (section.Area * section.D * section.D);
            Assert::IsTrue(0.12 < k && k < 0.20);
         }
         Assert::IsNull(FindRolledSection(_T("W44")));
         Assert::IsNull(FindRolledSection(_T("")));
      }

      TEST_METHOD(BuiltUp_HandCalculation)
      {
         const CompositeGirder girder; // the one in a new document
         Assert::IsFalse(girder.FindError().has_value());
         const auto parts = GetSteel(girder);
         Float64 A = 0, Ay = 0, I = 0;
         for (const auto& part : parts) { A += part.A; Ay += part.A * part.y; }
         const Float64 y = Ay / A;
         for (const auto& part : parts) I += part.I + part.A * pow(part.y - y, 2);

         const auto p = girder.ComputeGirderProperties();
         const Float64 H = girder.GetGirderDepth();
         Assert::AreEqual(ConvertToSysUnits(125.5, Measure::Inch), H, 1.0e-12);
         Assert::AreEqual(A, p.Area, 1.0e-9);
         Assert::AreEqual(y, p.Yb, 1.0e-9);
         Assert::AreEqual(H - y, p.Yt, 1.0e-9);
         Assert::AreEqual(I, p.I, 1.0e-9);
         Assert::AreEqual(I / y, p.Sb, 1.0e-9);
         Assert::AreEqual(I / (H - y), p.St, 1.0e-9);
         Assert::AreEqual(parts[2].A * (parts[2].y - y), abs(p.QTopFlange), 1.0e-9);
         Assert::AreEqual(parts[0].A * (y - parts[0].y), abs(p.QBottomFlange), 1.0e-9);
      }

      TEST_METHOD(Composite_HandCalculation)
      {
         for (auto type : AllTypes)
            for (std::size_t i = 0; i < CompositeGirder::ModularRatioCount; i++)
               CheckComposite(CreateGirder(type), i);
      }

      TEST_METHOD(Composite_RandomGirders)
      {
         std::mt19937 generator(1);
         std::uniform_real_distribution<Float64> random(0, 1);
         for (int k = 0; k < 500; k++)
         {
            auto girder = CreateGirder(AllTypes[k % 3]);
            if (k % 3 == 0)
               girder.SetRolledSection(GetRolledSections()[generator() % GetRolledSections().size()]);
            else
               for (auto p : { &girder.Area, &girder.I, &girder.D, &girder.tWeb, &girder.wTopFlange, &girder.tTopFlange, &girder.wBotFlange, &girder.tBotFlange })
                  if (*p != 0) *p *= 0.3 + 1.5 * random(generator);
            for (auto p : { &girder.wSlab, &girder.tSlab, &girder.G }) *p *= 0.3 + 3 * random(generator);
            for (auto& N : girder.N) N = 1 + 30 * random(generator);
            for (std::size_t i = 0; i < girder.N.size(); i++) CheckComposite(girder, i);
         }
      }

      // The values that can be zero: no slab, no haunch, no flanges
      TEST_METHOD(Composite_ZeroDimensions)
      {
         auto check = [](auto change)
         {
            CompositeGirder girder;
            change(girder);
            Assert::IsFalse(girder.FindError().has_value());
            (void)girder.ComputeGirderProperties();
            for (std::size_t i = 0; i < girder.N.size(); i++) CheckComposite(girder, i);
         };
         check([](auto& g) { g.G = 0; });
         check([](auto& g) { g.tSlab = 0; });
         check([](auto& g) { g.wSlab = 0; });
         check([](auto& g) { g.wSlab = g.tSlab = g.G = 0; });
         check([](auto& g) { g.tTopFlange = 0; });
         check([](auto& g) { g.wTopFlange = 0; });
         check([](auto& g) { g.tBotFlange = 0; });
         check([](auto& g) { g.wBotFlange = 0; });
      }

      // The results in the user guide's example
      TEST_METHOD(Composite_UserGuideExample)
      {
         const auto girder = CreateGirder(BeamType::Rolled);
         const Float64 expected[3][6] = { // Ic, Sb, St, Yb, Yt, Q
            { 59976.65, 1807.92, 5540.29, 33.17, 10.83, 1100.68 },
            { 49456.91, 1698.37, 3323.78, 29.12, 14.88, 701.35 },
            { 44559.39, 1636.73, 2656.25, 27.22, 16.78, 514.63 } };
         for (std::size_t i = 0; i < 3; i++)
         {
            const auto p = girder.ComputeCompositeProperties(i);
            Assert::IsTrue(p.has_value());
            Assert::AreEqual(expected[i][0], ConvertFromSysUnits(p->Steel.I, Measure::Inch4), 0.1);
            Assert::AreEqual(expected[i][1], ConvertFromSysUnits(p->Steel.Sb, Measure::Inch3), 0.01);
            Assert::AreEqual(expected[i][2], ConvertFromSysUnits(p->Steel.St, Measure::Inch3), 0.01);
            const Float64 expectedConcrete[3][4] = { // Ic, Sb, St, Sslab
               { 479813.22, 14463.33, 44322.32, 26182.75 },
               { 791310.62, 27173.87, 53180.47, 35358.38 },
               { 1069425.3, 39281.42, 63750.04, 44054.07 } };
            Assert::AreEqual(expectedConcrete[i][0], ConvertFromSysUnits(p->Concrete.I, Measure::Inch4), 0.1);
            Assert::AreEqual(expectedConcrete[i][1], ConvertFromSysUnits(p->Concrete.Sb, Measure::Inch3), 0.01);
            Assert::AreEqual(expectedConcrete[i][2], ConvertFromSysUnits(p->Concrete.St, Measure::Inch3), 0.01);
            Assert::AreEqual(expectedConcrete[i][3], ConvertFromSysUnits(p->SSlab, Measure::Inch3), 0.01);
            Assert::AreEqual(expected[i][3], ConvertFromSysUnits(p->Yb, Measure::Inch), 0.01);
            Assert::AreEqual(expected[i][4], ConvertFromSysUnits(p->Yt, Measure::Inch), 0.01);
            Assert::AreEqual(expected[i][5], ConvertFromSysUnits(p->QSlab, Measure::Inch3), 0.01);
         }
      }

      TEST_METHOD(Composite_NeutralAxisInSlab_NoProperties)
      {
         auto girder = CreateGirder(BeamType::Rolled);
         girder.SetRolledSection(*FindRolledSection(_T("W8X31")));
         girder.N[0] = 1;
         Assert::IsFalse(girder.FindError().has_value());
         Assert::IsFalse(girder.ComputeCompositeProperties(0).has_value());
      }

      TEST_METHOD(FindError_ImpossibleGirders)
      {
         auto check = [](BeamType type, auto change)
         {
            auto girder = CreateGirder(type);
            change(girder);
            Assert::IsTrue(girder.FindError().has_value());
            ExpectThrow<XProgrammingError>([&] { (void)girder.ComputeCompositeProperties(0); });
         };
         for (auto type : AllTypes)
         {
            check(type, [](auto& g) { g.D = 0; });
            check(type, [](auto& g) { g.N[2] = 0; }); // a division by zero
            check(type, [](auto& g) { g.N[0] = -8; });
            check(type, [](auto& g) { g.tSlab = -1; });
            check(type, [](auto& g) { g.wSlab = 1.0e308; });
            check(type, [](auto& g) { g.G = std::numeric_limits<Float64>::quiet_NaN(); });
         }
         check(BeamType::General, [](auto& g) { g.Area = 0; });
         check(BeamType::General, [](auto& g) { g.I = 0; });
         check(BeamType::BuiltUp, [](auto& g) { g.tWeb = 0; });
         check(BeamType::Rolled, [](auto& g) { g.RolledSectionName = _T("W1X1"); });
         ExpectThrow<XProgrammingError>([] { (void)CompositeGirder().ComputeCompositeProperties(3); });
         ExpectThrow<XProgrammingError>([] { (void)CreateGirder(BeamType::Rolled).ComputeGirderProperties(); });
      }

      TEST_METHOD(Grid_Headings)
      {
         const std::vector<std::_tstring> expected{ _T("Type"), _T("Shape"), _T("Ax (in^2)"), _T("D (in)"), _T("Ix (in^4)"), _T("D (in)"), _T("t web (in)"),
            _T("width (in)"), _T("thick (in)"), _T("width (in)"), _T("thick (in)"), _T("width (in)"), _T("thick (in)"), _T("G (in)"), _T("N1"), _T("N2"), _T("N3") };
         Assert::AreEqual(expected.size(), GirCompGrid::Columns.size());
         for (std::size_t c = 0; c < expected.size(); c++)
            Assert::AreEqual(expected[c], GirCompGrid::GetHeading(c, CreateUnits(UnitMode::US)));
         Assert::AreEqual(std::_tstring(_T("Rolled\nGeneral\nBuilt-up")), GirCompGrid::GetChoices(GirCompGrid::TypeColumn));
      }

      // Every column has its own value. Hidden cells are empty.
      TEST_METHOD(Grid_EveryColumnReadsAndWritesItsOwnValue)
      {
         for (auto unitMode : { UnitMode::US, UnitMode::SI })
         {
            const auto units = CreateUnits(unitMode);
            for (auto type : { BeamType::General, BeamType::BuiltUp })
            {
               const auto original = CreateGirder(type);
               for (std::size_t c = 2; c < GirCompGrid::Columns.size(); c++)
               {
                  if (GirCompGrid::GetUse(type, c) == GirCompGrid::Use::Hidden)
                  {
                     Assert::AreEqual(std::_tstring(), GirCompGrid::GetText(original, c, units));
                     continue;
                  }
                  auto girder = original;
                  std::_tstring error;
                  Assert::IsTrue(GirCompGrid::SetText(girder, c, _T("9"), units, &error));
                  Assert::IsFalse(girder == original);
                  Assert::AreEqual(std::_tstring(_T("9")), GirCompGrid::GetText(girder, c, units));
                  for (std::size_t other = 0; other < GirCompGrid::Columns.size(); other++)
                     if (other != c)
                        Assert::AreEqual(GirCompGrid::GetText(original, other, units), GirCompGrid::GetText(girder, other, units));
               }
            }
         }
      }

      TEST_METHOD(Grid_Lists_AcceptPositionOrName)
      {
         const auto units = CreateUnits(UnitMode::US);
         std::_tstring error;
         CompositeGirder girder;
         for (auto text : { _T("0"), _T("Rolled"), _T("rolled") })
         {
            girder.Type = BeamType::BuiltUp;
            Assert::IsTrue(GirCompGrid::SetText(girder, GirCompGrid::TypeColumn, text, units, &error));
            Assert::IsTrue(girder.Type == BeamType::Rolled);
         }
         for (std::size_t i = 0; i < GetRolledSections().size(); i++)
         {
            const auto& section = GetRolledSections()[i];
            for (const auto& text : { std::to_tstring(i), section.Name })
            {
               Assert::IsTrue(GirCompGrid::SetText(girder, GirCompGrid::ShapeColumn, text.c_str(), units, &error));
               Assert::AreEqual(section.Name, girder.RolledSectionName);
               Assert::AreEqual(section.I, girder.I);
               Assert::AreEqual(std::to_tstring(i), GirCompGrid::GetText(girder, GirCompGrid::ShapeColumn, units));
            }
         }
      }

      // Pasted text used to be read as the value of the cell before it, and a wrong shape read past the end of the list
      TEST_METHOD(Grid_BadText_RejectedAndNoChange)
      {
         const auto units = CreateUnits(UnitMode::US);
         for (std::size_t c = 0; c < GirCompGrid::Columns.size(); c++)
         {
            for (auto text : { _T(""), _T("  "), _T("abc"), _T("1 2"), _T("5ft"), _T("-1"), _T("1e999"), _T("1e308"), _T("nan"), _T("273"), _T("1.5") })
            {
               const bool bList = c < 2;
               if (!bList && (_tcscmp(text, _T("273")) == 0 || _tcscmp(text, _T("1.5")) == 0)) continue; // these are only wrong for a list
               CompositeGirder girder;
               std::_tstring error;
               Assert::IsFalse(GirCompGrid::SetText(girder, c, text, units, &error));
               Assert::IsFalse(error.empty());
               Assert::IsTrue(girder == CompositeGirder());
            }
         }
      }

      // Three columns are called "width (in)" and three "thick (in)", so the message says which
      TEST_METHOD(Grid_ErrorSaysWhichColumn)
      {
         CompositeGirder girder;
         std::_tstring error;
         Assert::IsFalse(GirCompGrid::SetText(girder, 10, _T("abc"), CreateUnits(UnitMode::US), &error));
         Assert::IsTrue(error.find(_T("Bottom Flange thick")) == 0);
         girder.tBotFlange = -1;
         Assert::IsTrue(girder.FindError()->find(_T("Bottom Flange thick")) == 0);
      }

      // Changing the units reads the grid and fills it again
      TEST_METHOD(Grid_ChangingUnitsManyTimes_ValuesStay)
      {
         for (auto type : AllTypes)
         {
            const auto original = CreateGirder(type);
            auto girder = original;
            for (int i = 0; i < 100; i++)
            {
               const auto units = CreateUnits(i % 2 ? UnitMode::US : UnitMode::SI);
               for (std::size_t c = 0; c < GirCompGrid::Columns.size(); c++)
               {
                  std::_tstring error;
                  if (GirCompGrid::GetUse(type, c) == GirCompGrid::Use::Entered)
                     Assert::IsTrue(GirCompGrid::SetText(girder, c, GirCompGrid::GetText(girder, c, units).c_str(), units, &error));
               }
            }
            for (std::size_t c = 0; c < GirCompGrid::Columns.size(); c++)
               Assert::AreEqual(GirCompGrid::GetText(original, c, CreateUnits(UnitMode::US)), GirCompGrid::GetText(girder, c, CreateUnits(UnitMode::US)));
         }
      }

      TEST_METHOD(File_SaveAndLoad)
      {
         for (std::size_t count : { 0, 1, 3 })
         {
            CGirCompModel model;
            model.Girders.clear();
            for (std::size_t i = 0; i < count; i++) model.Girders.push_back(CreateGirder(AllTypes[i]));
            CGirCompModel loaded;
            Assert::IsTrue(LoadModel(SaveModel(model, UnitMode::SI), loaded) == UnitMode::SI);
            Assert::IsTrue(loaded.Girders == model.Girders);
         }
      }

      // A file as the program wrote it before the file code moved into CGirCompModel. The rolled section has
      // left over numbers in the values it doesn't use.
      TEST_METHOD(File_Version10)
      {
         CGirCompModel loaded;
         auto unitMode = LoadModel("<?xml version=\"1.0\"?>\n<GirComp version=\"1\"><Units>2</Units><ProblemCount>1</ProblemCount><Problems version=\"1\"><Dimensions version=\"1\">"
            "<ProblemType>Rolled</ProblemType><RolledSectionName>W44X335</RolledSectionName><Area>0.063548</Area><MomentOfInertia>0.012945</MomentOfInertia><D>1.1176</D>"
            "<tWeb>789.94</tWeb><wTopFlange>0.40386</wTopFlange><tTopFlange>0.40386</tTopFlange><wBotFlange>0.40386</wBotFlange><tBotFlange>0.40386</tBotFlange>"
            "<G>0.0127</G><tSlab>0.1778</tSlab><wSlab>2.1336</wSlab><N1>8</N1><N2>16</N2><N3>24</N3>"
            "</Dimensions></Problems></GirComp>", loaded);
         Assert::IsTrue(unitMode == UnitMode::US);
         Assert::AreEqual(std::size_t(1), loaded.Girders.size());
         const auto& girder = loaded.Girders.front();
         Assert::IsFalse(girder.FindError().has_value());
         Assert::AreEqual(0.0, girder.tWeb);
         Assert::AreEqual(0.0, girder.tBotFlange);
         Assert::AreEqual(59976.65, ConvertFromSysUnits(girder.ComputeCompositeProperties(0)->Steel.I, Measure::Inch4), 0.1);
      }

      // A girder with an error still opens, so the user can correct it. The report says what is wrong.
      TEST_METHOD(File_ImpossibleGirder_Opens)
      {
         CGirCompModel loaded;
         LoadModel(SetValue(SaveModel(CGirCompModel()), "N2", "0"), loaded);
         Assert::IsTrue(loaded.Girders.front().FindError().has_value());
      }

      TEST_METHOD(File_Rejected_SaysWhyAndModelDoesNotChange)
      {
         using Reason = XStructuredLoad::Reason;
         const auto file = SaveModel(CGirCompModel());
         auto check = [&](const std::string& damaged, Reason reason, const std::_tstring& property)
         {
            CGirCompModel model;
            model.Girders = { CreateGirder(BeamType::Rolled), CreateGirder(BeamType::General) };
            const auto before = model.Girders;
            auto e = ExpectThrow<XStructuredLoad>([&] { LoadModel(damaged, model); });
            Assert::IsTrue(e.GetReasonCode() == reason);
            const auto* pProperty = e.FindContextValue(_T("property"));
            Assert::IsNotNull(pProperty);
            Assert::AreEqual(property, *pProperty);
            Assert::IsTrue(model.Girders == before);
         };
         check(SetValue(file, "Units", "0"), Reason::BadValue, _T("Units"));
         check(SetValue(file, "ProblemType", "Truss"), Reason::BadValue, _T("ProblemType"));
         check(SetValue(file, "ProblemType", "Rolled"), Reason::BadValue, _T("RolledSectionName")); // it has no name
         check(SetValue(file, "tWeb", "abc"), Reason::BadValue, _T("tWeb"));
         check(SetValue(file, "ProblemCount", "4000000000"), Reason::BadValue, _T("ProblemCount"));
         check(SetValue(file, "ProblemCount", "2"), Reason::MissingProperty, _T("unit Dimensions"));
      }

      TEST_METHOD(File_Damaged_LoadsOrIsRejected)
      {
         CGirCompModel original;
         original.Girders = { CreateGirder(BeamType::Rolled), CreateGirder(BeamType::BuiltUp) };
         auto result = WBFL::System::CheckLoadRobustness(SaveModel(original), 1, 1000, [](IStream* pStream)
         {
            CGirCompModel model;
            LoadStream(pStream, model);
            for (const auto& girder : model.Girders)
               if (!girder.FindError())
                  for (std::size_t i = 0; i < girder.N.size(); i++) (void)girder.ComputeCompositeProperties(i);
         });
         for (const auto& failure : result.Failures) Logger::WriteMessage(failure.c_str());
         Assert::IsTrue(result.Failures.empty());
         Assert::IsTrue(0 < result.Loaded);
         Assert::IsTrue(0 < result.Rejected);
      }
   };
}
