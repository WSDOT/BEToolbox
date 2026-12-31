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
#include "..\PGStable\PGStableBondedReinforcement.h"
#include "..\PGStable\PGStableFile.h"
#include "..\PGStable\PGStableGridText.h"
#include <GenericBridgeModel\AlternativeTensileStress.h>
#include <GeomModel\Rectangle.h>
#include <LRFD\AutoVersion.h>
#include <System\Checks.h>
#include <System\ExpectThrow.h>
#include <System\StructuredLoadXml.h>
#include <System\StructuredSaveXml.h>
#include <System\XmlMutator.h>
#include <System\XStructuredLoad.h>
#include <FEA2D\XFEA2D.h>
#include <Units\Convert.h>
#include <cmath>
#include <functional>
#include <limits>
#include <regex>
#include <tchar.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using WBFL::EAF::UnitMode;
using WBFL::Stability::HaulingSlope;
using WBFL::Stability::Section;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;
using WBFL::System::XStructuredLoad;
using Measure = WBFL::Units::Measure;
namespace Grid = PGStableGridText;

namespace BEToolboxUnitTests
{
   using WBFL::Materials::Rebar; // here, because there is also a global Rebar

   namespace
   {
      Float64 FromFeet(Float64 value) { return WBFL::Units::ConvertToSysUnits(value, Measure::Feet); }
      Float64 FromInches(Float64 value) { return WBFL::Units::ConvertToSysUnits(value, Measure::Inch); }
      Float64 FromKips(Float64 value) { return WBFL::Units::ConvertToSysUnits(value, Measure::Kip); }
      Float64 FromKSI(Float64 value) { return WBFL::Units::ConvertToSysUnits(value, Measure::KSI); }

      void AreClose(Float64 expected, Float64 actual, LPCTSTR what = _T(""))
      {
         Assert::AreEqual(expected, actual, 1e-8 * (std::max)(1.0, std::fabs(expected)), what);
      }

      // Files

      std::string SaveProject(const PGStableProject& project, UnitMode unitMode = UnitMode::US)
      {
         auto stream = WBFL::System::CreateMemoryStream("");
         WBFL::System::StructuredSaveXml save;
         save.BeginSave(stream.get());
         save.BeginUnit(_T("BEToolbox"), 1.0);
         project.Save(&save, unitMode);
         save.EndUnit();
         save.EndSave();
         return WBFL::System::ReadAllBytes(stream.get());
      }

      UnitMode LoadStream(IStream* pStream, PGStableProject& project)
      {
         WBFL::System::StructuredLoadXml load;
         load.BeginLoad(pStream);
         Assert::IsTrue(load.BeginUnit(_T("BEToolbox")));
         const auto unitMode = project.Load(&load);
         load.EndUnit();
         load.EndLoad();
         return unitMode;
      }

      UnitMode LoadProject(const std::string& file, PGStableProject& project)
      {
         auto stream = WBFL::System::CreateMemoryStream(file);
         return LoadStream(stream.get(), project);
      }

      // Changes a file's text. The functions only change the part between the beginning and the end of a unit.
      class FileText
      {
      public:
         explicit FileText(const std::string& text) : m_Text(text) {}
         const std::string& Get() const { return m_Text; }

         FileText& SetVersion(const std::string& unit, int version)
         {
            const auto begin = Find("<" + unit + " version=\"", 0) + unit.size() + 11;
            m_Text.replace(begin, m_Text.find('"', begin) - begin, std::to_string(version));
            return *this;
         }

         FileText& SetValue(const std::string& unit, const std::string& name, const std::string& value)
         {
            const auto [begin, end] = FindProperty(unit, name);
            m_Text.replace(begin, end - begin, "<" + name + ">" + value + "</" + name + ">");
            return *this;
         }

         FileText& Remove(const std::string& unit, const std::string& name)
         {
            const auto [begin, end] = FindProperty(unit, name);
            m_Text.erase(begin, end - begin);
            return *this;
         }

         FileText& InsertBefore(const std::string& unit, const std::string& name, const std::string& text)
         {
            m_Text.insert(FindProperty(unit, name).first, text);
            return *this;
         }

         FileText& Rename(const std::string& unit, const std::string& name, const std::string& newName)
         {
            const auto [begin, end] = FindProperty(unit, name);
            m_Text.replace(end - name.size() - 1, name.size(), newName);
            m_Text.replace(begin + 1, name.size(), newName);
            return *this;
         }

         FileText& RemoveUnit(const std::string& unit)
         {
            const auto begin = Find("<" + unit + " ", 0);
            const auto close = "</" + unit + ">";
            m_Text.erase(begin, Find(close, begin) + close.size() - begin);
            return *this;
         }

      private:
         std::string m_Text;

         size_t Find(const std::string& text, size_t from) const
         {
            const auto found = m_Text.find(text, from);
            Assert::IsTrue(found != std::string::npos, std::wstring(text.begin(), text.end()).c_str());
            return found;
         }

         std::pair<size_t, size_t> FindProperty(const std::string& unit, const std::string& name) const
         {
            const auto unitBegin = Find("<" + unit + " ", 0);
            const auto begin = Find("<" + name + ">", unitBegin);
            const auto close = "</" + name + ">";
            const auto end = Find(close, begin) + close.size();
            Assert::IsTrue(end <= Find("</" + unit + ">", unitBegin), L"The unit doesn't have the property");
            return { begin, end };
         }
      };

      // Girders

      WBFL::Stability::Girder CreateTwoSectionGirder()
      {
         const auto girder = CPGStableModel().GetGirder(Prismatic);
         auto rows = Grid::ToRows(girder);
         rows.push_back(rows[0]);
         rows.push_back(rows[1]);
         rows[0][Grid::SectionLengthColumn] = rows[1][Grid::SectionLengthColumn] = FromFeet(40);
         rows[2][Grid::SectionLengthColumn] = rows[3][Grid::SectionLengthColumn] = FromFeet(60);
         rows[3][0] = FromInches(74); // height
         auto result = girder;
         Grid::SetSections(rows, false, result);
         return result;
      }

      CPGStableStrands CreateDetailedStrands()
      {
         CPGStableStrands strands;
         strands.strandMethod = CPGStableStrands::Detailed;
         strands.m_vFpe.insert(CPGStableFpe(0, FromKips(100), 0, FromInches(3), BOTTOM_STRANDS, FromKips(50), 0, FromInches(4), TOP_STRANDS, FromKips(10), 0, FromInches(2), TOP_STRANDS));
         strands.m_vFpe.insert(CPGStableFpe(FromFeet(50), FromKips(900), 0.01, FromInches(3), BOTTOM_STRANDS, FromKips(400), 0.02, FromInches(5), BOTTOM_STRANDS, FromKips(90), 0.03, FromInches(2), TOP_STRANDS));
         strands.m_vFpe.insert(CPGStableFpe(FromFeet(100), FromKips(100), 0, FromInches(3), BOTTOM_STRANDS, FromKips(50), 0, FromInches(4), TOP_STRANDS, FromKips(10), 0, FromInches(2), TOP_STRANDS));
         return strands;
      }

      /// The girder of a new document with straight and harped strands
      CPGStableModel CreatePrestressedModel()
      {
         CPGStableModel model;
         for (auto modelType : { Lifting, Hauling, OneEndSeated })
         {
            auto strands = model.GetStrands(Prismatic, modelType);
            strands.FpeStraight = 4000000;
            strands.FpeHarped = 1800000;
            model.SetStrands(Prismatic, modelType, strands);
         }
         return model;
      }

      /// A project with something of everything
      PGStableProject CreateFullProject(GirderType girderType)
      {
         PGStableProject project;
         project.Engineer = _T("Engineer & <Co>");
         project.Company = _T("WSDOT");
         project.Job = _T("Job");
         project.Comments = _T("First line\nSecond line");
         project.ProjectCriteria = _T("WSDOT");
         project.HaulTruck = _T("HT40-72");
         project.OneEndSeatedHaulTruck = _T("HT50-72");

         auto& model = project.Model;
         model.SetGirderType(girderType);
         model.SetStressPointType(DEFINE_STRESS_POINTS);
         auto girder = girderType == Nonprismatic ? CreateTwoSectionGirder() : model.GetGirder(Prismatic);
         auto rows = Grid::ToRows(girder);
         rows[0][Grid::SectionStressPointColumn] -= 0.01;
         Grid::SetSections(rows, true, girder);
         girder.SetDragCoefficient(1.9);
         girder.SetPrecamber(0.02);
         girder.AddPointLoad(5, -1000);
         girder.AddPointLoad(9, 2000);
         model.SetGirder(girderType, girder);

         model.SetConcreteType(WBFL::Materials::ConcreteType::AllLightweight);
         model.SetK1(1.1);
         model.SetK2(0.9);

         CPGStableLongitudinalRebarData rebar;
         rebar.BarType = Rebar::Type::A706;
         rebar.MaxCoverToUseHigherTensionStressLimit = 0.07;
         rebar.RebarRows.push_back({ CPGStableLongitudinalRebarData::RebarFace::Bottom, Rebar::Size::bs5, 4, 0.05, 0.1 });
         model.SetPGStableLongitudinalRebarData(rebar);

         auto lifting = model.GetLiftingStabilityProblem();
         lifting.SetCamber(0.05);
         lifting.SetCamberMultiplier(1.25);
         lifting.SetLateralCamber(0.01);
         lifting.IncludeLateralRollAxisOffset(true);
         lifting.SetSupportLocations(2, 2);
         lifting.SetLiftAngle(1.1);
         lifting.SetYRollAxis(0.1);
         lifting.SetSweepGrowth(0.002);
         lifting.SetImpact(0.1, 0.2);
         lifting.SetWindLoading(WBFL::Stability::WindLoadType::Pressure, 300);
         lifting.SetAppurtenanceLoading(0.3, 50);
         model.SetLiftingStabilityProblem(lifting);

         auto hauling = model.GetHaulingStabilityProblem();
         hauling.SetCamberMultiplier(1.5);
         hauling.SetSupportLocations(1.5, 2.5);
         hauling.SetImpactUsage(WBFL::Stability::HaulingImpact::Both);
         hauling.SetVelocity(3);
         hauling.SetTurningRadius(40);
         hauling.SetCentrifugalForceType(WBFL::Stability::CFType::Favorable);
         model.SetHaulingStabilityProblem(hauling);

         auto oneEndSeated = model.GetOneEndSeatedStabilityProblem();
         oneEndSeated.SetCamberMultiplier(1.75);
         oneEndSeated.SetYRollLiftEnd(0.4);
         oneEndSeated.SetLiftPlacementTolerance(0.02);
         oneEndSeated.SetRotationalStiffnessAdjustmentFactor(0.7);
         model.SetOneEndSeatedStabilityProblem(oneEndSeated);

         // both methods, so every value of the file is tested. The girder has one layout for lifting, hauling and one end seated
         auto strands = girderType == Prismatic ? CreateDetailedStrands() : model.GetStrands(girderType, Lifting);
         strands.XferLength = FromInches(42);
         strands.ex = 0.01;
         strands.Xh2 = FromFeet(35);
         strands.Xh2Measure = DISTANCE;
         model.SetStrands(girderType, Lifting, strands);
         strands.FpeStraight = 4000000;
         model.SetStrands(girderType, Hauling, strands);
         if (girderType == Prismatic)
            model.SetStrands(girderType, OneEndSeated, strands);

         model.SetLiftingMaterials(FromKSI(6), false, 500);
         model.SetHaulingMaterials(FromKSI(8), true, 600);
         model.SetOneEndSeatedMaterials(FromKSI(9), false, 700);
         model.SetHeightOfGirderBottomAboveRoadway(Hauling, 1.6);
         model.SetHeightOfGirderBottomAboveRoadway(OneEndSeated, 1.7);

         auto liftingCriteria = model.GetLiftingCriteria();
         liftingCriteria.MinFScr = 1.1;
         liftingCriteria.GetTensionLimit().TensionCoefficient = 400;
         model.SetLiftingCriteria(liftingCriteria);
         auto haulingCriteria = model.GetHaulingCriteria();
         haulingCriteria.MaxGirderWeight = 1000000;
         haulingCriteria.GetTensionLimit().bMaxTension[+HaulingSlope::Superelevation] = true;
         haulingCriteria.GetTensionLimit().MaxTension[+HaulingSlope::Superelevation] = 2000000;
         model.SetHaulingCriteria(haulingCriteria);
         auto oneEndSeatedCriteria = model.GetOneEndSeatedCriteria();
         oneEndSeatedCriteria.CompressionCoefficient_PeakStress = 0.75;
         oneEndSeatedCriteria.GetTensionLimit().TensionCoefficientWithRebar = 800;
         model.SetOneEndSeatedCriteria(oneEndSeatedCriteria);
         return project;
      }

      // Grids

      /// The display units of BEToolbox for the grids
      WBFL::Units::IndirectMeasure CreateGridUnits(bool bUS)
      {
         constexpr auto Fixed = WBFL::System::NumericFormatTool::Format::Fixed;
         WBFL::Units::IndirectMeasure units;
         units.SpanLength = WBFL::Units::LengthData(bUS ? Measure::Feet : Measure::Meter, 0.001, 9, 3, Fixed);
         units.ComponentDim = WBFL::Units::LengthData(bUS ? Measure::Inch : Measure::Millimeter, 0.001, 9, 3, Fixed);
         units.GeneralForce = WBFL::Units::ForceData(bUS ? Measure::Kip : Measure::Kilonewton, 0.01, 9, 2, Fixed);
         units.Area = WBFL::Units::Length2Data(bUS ? Measure::Inch2 : Measure::Millimeter2, 0.001, 10, 3, Fixed);
         units.MomentOfInertia = WBFL::Units::Length4Data(bUS ? Measure::Inch4 : Measure::Millimeter4, 0.1, 12, 1, Fixed);
         return units;
      }

      std::vector<Grid::Columns> GetAllColumns()
      {
         return { Grid::GetPrestressColumns(), Grid::GetSectionColumns(), Grid::GetPointLoadColumns(), Grid::GetRebarColumns(), Grid::GetStressPointColumns() };
      }
   }

   TEST_CLASS(TestPGStable)
   {
   public:
      // The next two tests have the results that the program gave before its code was moved out of the windows in 2026

      TEST_METHOD(Results_WithoutPrestress)
      {
         const CPGStableModel model;
         const auto lifting = model.GetLiftingResults();
         AreClose(0, lifting.FScrMin);
         AreClose(3.063224343, lifting.MinFsFailure);
         AreClose(0.03067593011, lifting.ThetaEq[0][0]);
         Assert::AreEqual(6210247.536, lifting.MaxStress, 0.01);
         Assert::AreEqual(-6555997.086, lifting.MinStress, 0.01);
         AreClose(34888581544.885986, model.GetLiftingStabilityProblem().GetConcrete().GetE());
      }

      TEST_METHOD(Results_WithPrestress)
      {
         const auto model = CreatePrestressedModel();
         const auto lifting = model.GetLiftingResults();
         AreClose(1.012899942, lifting.FScrMin);
         AreClose(3.063224343, lifting.MinFsFailure);
         Assert::AreEqual(3861152.364, lifting.MaxStress, 0.01);
         Assert::AreEqual(-27289220.87, lifting.MinStress, 0.01);

         const auto hauling = model.GetHaulingResults();
         constexpr auto crown = +HaulingSlope::CrownSlope;
         constexpr auto super = +HaulingSlope::Superelevation;
         AreClose(1.482824679, hauling.MinFScr[crown]);
         AreClose(3.471284064, hauling.MinFsRollover[crown]);
         Assert::AreEqual(4143997.478, hauling.MaxStress[crown], 0.01);
         Assert::AreEqual(-27659931.21, hauling.MinStress[crown], 0.01);
         AreClose(0, hauling.MinFScr[super]);
         AreClose(2.531723616, hauling.MinFsRollover[super]);
         Assert::AreEqual(6050344.251, hauling.MaxStress[super], 0.01);
         Assert::AreEqual(-28840050.64, hauling.MinStress[super], 0.01);

         const auto oneEndSeated = model.GetOneEndSeatedResults();
         AreClose(1.668990555, oneEndSeated.MinFScr);
         AreClose(4.544758042, oneEndSeated.MinFsRollover);
         Assert::AreEqual(4112634.991, oneEndSeated.MaxStress, 0.01);
         Assert::AreEqual(-27640516.34, oneEndSeated.MinStress, 0.01);
      }

      // The edition is one setting for the whole program. PGSuper changes it when it opens a project.
      TEST_METHOD(Results_DontDependOnTheEditionOfAnotherProject)
      {
         using WBFL::LRFD::BDSManager;
         const WBFL::LRFD::BDSAutoVersion restore;
         BDSManager::SetEdition(BDSManager::Edition::ThirdEdition2004);
         BDSManager::SetUnits(BDSManager::Units::SI);

         const CPGStableModel model;
         AreClose(34888581544.885986, model.GetLiftingStabilityProblem().GetConcrete().GetE()); // of a new model
         AreClose(3.063224343, model.GetLiftingResults().MinFsFailure);
         AreClose(34888581544.885986, model.GetLiftingStabilityProblem().GetConcrete().GetE()); // computed by the analysis

         // PGStable doesn't change the setting for PGSuper
         Assert::IsTrue(BDSManager::Edition::ThirdEdition2004 == BDSManager::GetEdition());
         Assert::IsTrue(BDSManager::Units::SI == BDSManager::GetUnits());
      }

      TEST_METHOD(Results_TwoEqualSections_SameAsOne)
      {
         auto model = CreatePrestressedModel();
         const auto expected = model.GetLiftingResults();

         auto girder = model.GetGirder(Prismatic);
         auto rows = Grid::ToRows(girder);
         rows.push_back(rows[0]);
         rows.push_back(rows[1]);
         for (IndexType i = 0; i < 4; i++)
            rows[i][Grid::SectionLengthColumn] = FromFeet(i < 2 ? 40 : 60);
         Grid::SetSections(rows, false, girder);
         model.SetGirder(Nonprismatic, girder);
         model.SetStrands(Nonprismatic, Lifting, model.GetStrands(Prismatic, Lifting));
         model.SetGirderType(Nonprismatic);

         const auto actual = model.GetLiftingResults();
         Assert::AreEqual(expected.FScrMin, actual.FScrMin, 1e-3);
         Assert::AreEqual(expected.MinFsFailure, actual.MinFsFailure, 1e-3);
         Assert::AreEqual(1.0, actual.MinStress / expected.MinStress, 1e-3);
      }

      // The user can enter Ec. It must not be replaced with the computed one.
      TEST_METHOD(Results_UserEc)
      {
         auto model = CreatePrestressedModel();
         auto problem = model.GetLiftingStabilityProblem();
         problem.GetConcrete().SetE(3.0e10);
         model.SetLiftingStabilityProblem(problem);

         (void)model.GetLiftingResults();
         AreClose(34888581544.885986, model.GetLiftingStabilityProblem().GetConcrete().GetE());

         model.SetLiftingStabilityProblem(problem);
         model.SetLiftingMaterials(FromKSI(5.5), false, 630);
         (void)model.GetLiftingResults();
         Assert::AreEqual(3.0e10, model.GetLiftingStabilityProblem().GetConcrete().GetE());
      }

      // The girder can be supported at its ends
      TEST_METHOD(Results_SupportsAtTheEnds)
      {
         for (auto modelType : { Lifting, Hauling, OneEndSeated })
         {
            for (const auto& [Ll, Lr] : { std::pair(0.0, 0.0), std::pair(0.0, 2.0), std::pair(2.0, 0.0) })
            {
               auto model = CreateFullProject(Prismatic).Model;
               auto set = [&](auto problem) { problem.SetSupportLocations(Ll, Lr); return problem; };
               switch (modelType)
               {
               case Lifting: model.SetLiftingStabilityProblem(set(model.GetLiftingStabilityProblem())); (void)model.GetLiftingResults(); break;
               case Hauling: model.SetHaulingStabilityProblem(set(model.GetHaulingStabilityProblem())); (void)model.GetHaulingResults(); break;
               case OneEndSeated: model.SetOneEndSeatedStabilityProblem(set(model.GetOneEndSeatedStabilityProblem())); (void)model.GetOneEndSeatedResults(); break;
               }
            }
         }
      }

      TEST_METHOD(StrandProfiles_Simplified)
      {
         const CPGStableModel model;
         CPGStableModel::Profile straight, harped, temp;
         model.GetStrandProfiles(model.GetStrands(Prismatic, Lifting), model.GetGirder(Prismatic), &straight, &harped, &temp);

         // elevations are measured from the top of the 72 inch deep girder
         Assert::IsTrue(2 <= straight.size() && 2 <= temp.size());
         for (const auto& [X, Y] : straight) AreClose(FromInches(-69), Y);
         for (const auto& [X, Y] : temp) AreClose(FromInches(-2), Y);
         Assert::IsTrue(4 <= harped.size());
         AreClose(0, harped.front().first);
         AreClose(FromInches(-4), harped.front().second);
         AreClose(FromFeet(100), harped.back().first);
         AreClose(FromInches(-4), harped.back().second);
         Assert::IsTrue(std::any_of(harped.begin(), harped.end(), [](const auto& point) { return IsEqual(point.first, FromFeet(40)) && IsEqual(point.second, FromInches(-67)); }));
      }

      // The girder has only one strand layout. Hauling and one end seated of nonprismatic girders didn't get the harping point
      // elevations and the lateral eccentricity (decided by the user, 2026-12-30)
      TEST_METHOD(Strands_OneLayoutForAllCases)
      {
         for (auto girderType : { Prismatic, Nonprismatic })
         {
            CPGStableModel model;
            auto hauling = model.GetStrands(girderType, Hauling);
            hauling.FpeHarped = 1800000;
            model.SetStrands(girderType, Hauling, hauling);

            auto lifting = model.GetStrands(girderType, Lifting);
            lifting.FpeHarped = 2000000;
            lifting.XferLength = FromInches(42);
            lifting.ex = 0.01;
            lifting.Yh1 = lifting.Yh4 = FromInches(20);
            lifting.Yh2 = lifting.Yh3 = FromInches(9);
            lifting.Yh1Measure = lifting.Yh4Measure = BOTTOM_STRANDS;
            Assert::IsTrue(model.SetStrands(girderType, Lifting, lifting));

            for (auto modelType : { Hauling, OneEndSeated })
            {
               const auto& strands = model.GetStrands(girderType, modelType);
               Assert::AreEqual(lifting.XferLength, strands.XferLength);
               Assert::AreEqual(lifting.ex, strands.ex);
               Assert::AreEqual(lifting.Yh1, strands.Yh1);
               Assert::AreEqual(lifting.Yh2, strands.Yh2);
               Assert::AreEqual(lifting.Yh3, strands.Yh3);
               Assert::AreEqual(lifting.Yh4, strands.Yh4);
               Assert::AreEqual(lifting.Yh1Measure, strands.Yh1Measure);
               Assert::AreEqual(lifting.Yh4Measure, strands.Yh4Measure);
               Assert::AreEqual(modelType == Hauling ? 1800000.0 : 0.0, strands.FpeHarped); // the prestress is each case's own
            }

            // a layout that isn't the one of lifting isn't taken
            hauling.Yh1 = FromInches(1);
            hauling.FpeHarped = 1700000;
            model.SetStrands(girderType, Hauling, hauling);
            Assert::AreEqual(lifting.Yh1, model.GetStrands(girderType, Hauling).Yh1);
            Assert::AreEqual(1700000.0, model.GetStrands(girderType, Hauling).FpeHarped);
         }
      }

      // Files saved with the old fault give the right results without opening the girder tab, also in the command line program
      TEST_METHOD(File_OtherLayoutForHauling_IsCorrected)
      {
         PGStableProject project;
         auto& model = project.Model;
         model.SetGirderType(Nonprismatic);
         model.SetGirder(Nonprismatic, CreateTwoSectionGirder());
         for (auto modelType : { Lifting, Hauling, OneEndSeated })
         {
            auto strands = model.GetStrands(Nonprismatic, modelType);
            strands.FpeStraight = 4000000;
            strands.FpeHarped = 1800000;
            strands.Yh1 = strands.Yh4 = FromInches(12);
            model.SetStrands(Nonprismatic, modelType, strands);
         }

         FileText file(SaveProject(project));
         const auto right = file.Get();
         file.SetValue("HaulingProblem", "Yh1", "0.0254").SetValue("HaulingProblem", "XferLength", "0.5").SetValue("OneEndSeatedProblem", "Yh4", "0.0254");
         Assert::AreNotEqual(right, file.Get());
         PGStableProject loaded;
         LoadProject(file.Get(), loaded);
         Assert::AreEqual(right, SaveProject(loaded));
         AreClose(model.GetHaulingResults().MinStress[0], loaded.Model.GetHaulingResults().MinStress[0]);
         AreClose(model.GetOneEndSeatedResults().MinStress, loaded.Model.GetOneEndSeatedResults().MinStress);
      }

      // A file can have simplified strands for lifting and detailed ones for hauling (a real file has). Hauling's prestress must stay.
      TEST_METHOD(File_TwoStrandMethods_KeepsThePrestress)
      {
         PGStableProject detailed, simplified;
         auto strands = CreateDetailedStrands();
         for (auto modelType : { Lifting, Hauling, OneEndSeated })
            detailed.Model.SetStrands(Prismatic, modelType, strands);
         const auto a = SaveProject(detailed), b = SaveProject(simplified);
         auto unit = [](const std::string& s) { const auto i = s.find("<HaulingProblem"); return std::pair(i, s.find("</HaulingProblem>") - i); };
         auto file = b;
         file.replace(unit(b).first, unit(b).second, a.substr(unit(a).first, unit(a).second));

         PGStableProject loaded;
         LoadProject(file, loaded);
         const auto& hauling = loaded.Model.GetStrands(Prismatic, Hauling);
         Assert::IsTrue(loaded.Model.GetStrands(Prismatic, Lifting).strandMethod == CPGStableStrands::Simplified);
         Assert::IsTrue(hauling.strandMethod == CPGStableStrands::Detailed);
         AreClose(detailed.Model.GetHaulingResults().MinStress[0], loaded.Model.GetHaulingResults().MinStress[0]);
      }

      // The transfer length of detailed strands is an analysis point
      TEST_METHOD(Strands_Detailed_TransferLength)
      {
         PGStableProject project;
         auto strands = CreateDetailedStrands();
         for (auto modelType : { Hauling, OneEndSeated })
            project.Model.SetStrands(Prismatic, modelType, strands);
         strands.XferLength = FromInches(42);
         project.Model.SetStrands(Prismatic, Lifting, strands); // the others get the new length

         auto hasPoint = [](const auto& problem, Float64 X)
         {
            for (const auto& point : problem.GetAnalysisPoints())
               if (IsEqual(point->GetLocation(), X)) return true;
            return false;
         };

         PGStableProject loaded;
         LoadProject(SaveProject(project), loaded);
         for (auto* pModel : { &project.Model, &loaded.Model })
         {
            for (auto modelType : { Lifting, Hauling, OneEndSeated })
               Assert::AreEqual(FromInches(42), pModel->GetStrands(Prismatic, modelType).XferLength);
            (void)pModel->GetLiftingResults();
            (void)pModel->GetHaulingResults();
            Assert::IsTrue(hasPoint(pModel->GetLiftingStabilityProblem(), FromInches(42)));
            Assert::IsTrue(hasPoint(pModel->GetHaulingStabilityProblem(), FromInches(42)));
         }

         // only the transfer length is different: that is a change
         strands.XferLength = FromInches(36);
         Assert::IsTrue(project.Model.SetStrands(Prismatic, Lifting, strands));

         // version 3 didn't have it. It was 36 in.
         FileText file(SaveProject(project));
         for (const auto* problem : { "LiftingProblem", "HaulingProblem", "OneEndSeatedProblem" })
            file.Remove(problem, "XferLength");
         const auto older = std::regex_replace(file.Get(), std::regex("<Strands version=\"[0-9.]+\""), "<Strands version=\"3\"");
         LoadProject(older, loaded);
         Assert::AreEqual(FromInches(36), loaded.Model.GetStrands(Prismatic, Hauling).XferLength);
      }

      TEST_METHOD(StrandProfiles_Detailed)
      {
         const CPGStableModel model;
         CPGStableModel::Profile straight, harped, temp;
         auto strands = CreateDetailedStrands();
         model.GetStrandProfiles(strands, model.GetGirder(Prismatic), &straight, &harped, &temp);
         Assert::AreEqual(size_t(5), harped.size()); // the first and last one are extended to the ends of the girder
         AreClose(0, harped[0].first);
         AreClose(FromFeet(50), harped[2].first);
         AreClose(FromInches(5 - 72), harped[2].second);
         AreClose(FromInches(-4), harped[4].second);

         // locations that aren't on the girder are ignored
         auto fpe = *strands.m_vFpe.begin();
         fpe.X = FromFeet(120);
         strands.m_vFpe.insert(fpe);
         model.GetStrandProfiles(strands, model.GetGirder(Prismatic), &straight, &harped, &temp);
         Assert::AreEqual(size_t(5), harped.size());

         strands.m_vFpe.clear();
         model.GetStrandProfiles(strands, model.GetGirder(Prismatic), &straight, &harped, &temp);
         Assert::IsTrue(straight.empty() && harped.empty() && temp.empty());
      }

      // Input that can't be analyzed

      TEST_METHOD(FindError_SaysWhy)
      {
         auto check = [](LPCTSTR text, const std::function<void(CPGStableModel&)>& change)
         {
            CPGStableModel model;
            Assert::IsFalse(model.FindError(Lifting).has_value());
            change(model);
            const auto error = model.FindError(Lifting);
            Assert::IsTrue(error && error->find(text) != std::_tstring::npos, text);
            (void)ExpectThrow<XProgrammingError>([&] { (void)model.GetLiftingResults(); });
            (void)ExpectThrow<XProgrammingError>([&] { (void)model.GetLiftingCheckArtifact(); });
         };
         auto changeGirder = [](const std::function<void(Grid::Rows&)>& change)
         {
            return [change](CPGStableModel& model)
            {
               auto girder = model.GetGirder(Prismatic);
               auto rows = Grid::ToRows(girder);
               change(rows);
               Grid::SetSections(rows, false, girder);
               model.SetGirder(Prismatic, girder);
            };
         };

         for (Float64 L : { 0.0, -1.0, std::numeric_limits<Float64>::quiet_NaN(), std::numeric_limits<Float64>::infinity() })
            check(_T("length of every girder section"), changeGirder([L](auto& rows) { rows[0][Grid::SectionLengthColumn] = L; }));
         for (IndexType column : { 0, 3, 4, 5 }) // height, area and moments of inertia
         {
            for (IndexType row : { 0, 1 })
               check(_T("height, area and moments of inertia"), changeGirder([=](auto& rows) { rows[row][column] = 0; }));
         }
         check(_T("product of inertia"), changeGirder([](auto& rows) { rows[1][6] = 1; }));
         check(_T("width of a girder flange"), changeGirder([](auto& rows) { rows[0][1] = -1; }));

         for (Float64 L : { -1.0, FromFeet(50), FromFeet(60) })
            check(_T("supported at two different locations"), [L](CPGStableModel& model) { auto p = model.GetLiftingStabilityProblem(); p.SetSupportLocations(L, L); model.SetLiftingStabilityProblem(p); });
         check(_T("concrete strength"), [](CPGStableModel& model) { model.SetLiftingMaterials(0, true, 600); });
         check(_T("modulus of elasticity of the concrete"), [](CPGStableModel& model)
         {
            model.SetLiftingMaterials(FromKSI(5), false, 600);
            auto p = model.GetLiftingStabilityProblem();
            p.GetConcrete().SetE(0);
            model.SetLiftingStabilityProblem(p);
         });
         check(_T("K1 and K2"), [](CPGStableModel& model) { model.SetK1(0); });
         check(_T("K1 and K2"), [](CPGStableModel& model) { model.SetDensity(0); });
         for (Float64 angle : { 0.0, -0.5, 1.6, std::numeric_limits<Float64>::quiet_NaN() })
            check(_T("lift angle"), [angle](CPGStableModel& model) { auto p = model.GetLiftingStabilityProblem(); p.SetLiftAngle(angle); model.SetLiftingStabilityProblem(p); });
         for (Float64 X : { -1.0, FromFeet(101) })
            check(_T("point loads"), [X](CPGStableModel& model) { auto girder = model.GetGirder(Prismatic); girder.AddPointLoad(X, -1000); model.SetGirder(Prismatic, girder); });
         for (Float64 L : { -1.0, FromFeet(101) })
            check(_T("transfer length"), [L](CPGStableModel& model) { auto s = model.GetStrands(Prismatic, Lifting); s.XferLength = L; model.SetStrands(Prismatic, Lifting, s); });
         check(_T("harping points"), [](CPGStableModel& model)
         {
            model.SetGirderType(Nonprismatic);
            model.SetGirder(Nonprismatic, CreateTwoSectionGirder());
            auto s = model.GetStrands(Nonprismatic, Lifting);
            s.Xh4 = 1.1;
            model.SetStrands(Nonprismatic, Lifting, s);
         });
      }

      TEST_METHOD(FindError_TurningRadius)
      {
         for (Float64 radius : { 0.0, -10.0 })
         {
            CPGStableModel model;
            auto problem = model.GetHaulingStabilityProblem();
            problem.SetTurningRadius(radius);
            model.SetHaulingStabilityProblem(problem);
            Assert::IsTrue(model.FindError(Hauling)->find(_T("turning radius")) != std::_tstring::npos);
            Assert::IsFalse(model.FindError(OneEndSeated).has_value());
         }
      }

      // An error in the input of one view doesn't stop the others
      TEST_METHOD(FindError_OnlyTheModelType)
      {
         CPGStableModel model;
         auto problem = model.GetHaulingStabilityProblem();
         problem.SetSupportLocations(FromFeet(60), FromFeet(60));
         model.SetHaulingStabilityProblem(problem);
         Assert::IsFalse(model.FindError(Lifting).has_value());
         Assert::IsTrue(model.FindError(Hauling).has_value());
         Assert::IsFalse(model.FindError(OneEndSeated).has_value());
      }

      // The document is modified only if something changed

      TEST_METHOD(Set_ReturnsIfTheValueChanged)
      {
         CPGStableModel model;
         Assert::IsFalse(model.SetK1(1.0));
         Assert::IsTrue(model.SetK1(1.1));
         Assert::IsFalse(model.SetGirderType(Prismatic));
         Assert::IsFalse(model.SetLiftingCriteria(model.GetLiftingCriteria()));
         Assert::IsFalse(model.SetHaulingCriteria(model.GetHaulingCriteria()));
         Assert::IsFalse(model.SetOneEndSeatedCriteria(model.GetOneEndSeatedCriteria()));
         Assert::IsFalse(model.SetPGStableLongitudinalRebarData(model.GetPGStableLongitudinalRebarData()));
         Assert::IsFalse(model.SetStrands(Prismatic, Lifting, model.GetStrands(Prismatic, Lifting)));
         Assert::IsFalse(model.SetGirder(Prismatic, model.GetGirder(Prismatic)));

         auto criteria = model.GetHaulingCriteria();
         criteria.GetTensionLimit().bMaxTension[+HaulingSlope::Superelevation] = true;
         Assert::IsTrue(model.SetHaulingCriteria(criteria));

         // 1/16 inch in 10 feet is 0.0005, and 1/17 is 0.00049. The difference is less than the stability library's tolerance.
         auto lifting = model.GetLiftingStabilityProblem();
         Assert::IsFalse(model.SetLiftingStabilityProblem(lifting));
         lifting.SetSweepTolerance(lifting.GetSweepTolerance() + 5e-6);
         Assert::IsTrue(model.SetLiftingStabilityProblem(lifting));
         Assert::AreEqual(lifting.GetSweepTolerance(), model.GetLiftingStabilityProblem().GetSweepTolerance());
      }

      // The stability library shares the tension limit between copies
      TEST_METHOD(Criteria_CopiesAreIndependent)
      {
         const CPGStableModel model;
         auto lifting = model.GetLiftingCriteria();
         lifting.GetTensionLimit().TensionCoefficient = 999;
         Assert::AreNotEqual(999.0, model.GetLiftingCriteria().GetTensionLimit().TensionCoefficient);

         auto hauling = model.GetHaulingCriteria();
         hauling.GetTensionLimit().TensionCoefficient[+HaulingSlope::CrownSlope] = 999;
         Assert::AreNotEqual(999.0, model.GetHaulingCriteria().GetTensionLimit().TensionCoefficient[+HaulingSlope::CrownSlope]);

         auto oneEndSeated = model.GetOneEndSeatedCriteria();
         oneEndSeated.GetTensionLimit().TensionCoefficient = 999;
         Assert::AreNotEqual(999.0, model.GetOneEndSeatedCriteria().GetTensionLimit().TensionCoefficient);

         lifting = *&lifting; // assignment to itself
         Assert::AreEqual(999.0, lifting.GetTensionLimit().TensionCoefficient);
      }

      // Files

      TEST_METHOD(File_RoundTrip)
      {
         for (auto girderType : { Prismatic, Nonprismatic })
         {
            for (auto unitMode : { UnitMode::SI, UnitMode::US })
            {
               const auto project = CreateFullProject(girderType);
               const auto file = SaveProject(project, unitMode);

               PGStableProject loaded;
               Assert::IsTrue(LoadProject(file, loaded) == unitMode);
               Assert::AreEqual(file, SaveProject(loaded, unitMode)); // everything in the file was read
               Assert::AreEqual(project.Comments, loaded.Comments);
               Assert::IsTrue(loaded.Girder.empty());
               Assert::AreEqual(project.OneEndSeatedHaulTruck, loaded.OneEndSeatedHaulTruck);

               for (auto modelType : { Lifting, Hauling, OneEndSeated })
                  Assert::IsFalse(loaded.Model.FindError(modelType).has_value());
               AreClose(project.Model.GetLiftingResults().MinStress, loaded.Model.GetLiftingResults().MinStress);
               AreClose(project.Model.GetHaulingResults().MinStress[0], loaded.Model.GetHaulingResults().MinStress[0]);
               AreClose(project.Model.GetOneEndSeatedResults().MinStress, loaded.Model.GetOneEndSeatedResults().MinStress);
            }
         }
      }

      TEST_METHOD(File_CamberMultiplier_IsSavedOnlyIfItIsNeeded)
      {
         PGStableProject project;
         Assert::IsTrue(SaveProject(project).find("CamberMultiplier") == std::string::npos);

         auto problem = project.Model.GetLiftingStabilityProblem();
         problem.SetCamberMultiplier(1.3);
         project.Model.SetLiftingStabilityProblem(problem);
         const auto file = SaveProject(project);
         Assert::IsTrue(file.find("<LiftingProblem version=\"7\">") != std::string::npos);
         Assert::IsTrue(file.find("<HaulingProblem version=\"6\">") != std::string::npos);

         PGStableProject loaded;
         LoadProject(file, loaded);
         Assert::AreEqual(1.3, loaded.Model.GetLiftingStabilityProblem().GetCamberMultiplier());
         Assert::AreEqual(1.0, loaded.Model.GetHaulingStabilityProblem().GetCamberMultiplier());
      }

      // Files that the older versions of the program wrote

      TEST_METHOD(GirderBottomHeight_OnlyChangesItsOwnCase)
      {
         auto project = CreateFullProject(Prismatic);
         auto& model = project.Model;
         const auto hauling = model.GetHaulingResults().MinStress[0];
         const auto oneEndSeated = model.GetOneEndSeatedResults().MinStress;

         model.SetHeightOfGirderBottomAboveRoadway(OneEndSeated, 2.5);
         Assert::AreEqual(1.6, model.GetHeightOfGirderBottomAboveRoadway(Hauling));
         AreClose(hauling, model.GetHaulingResults().MinStress[0]);
         Assert::AreNotEqual(oneEndSeated, model.GetOneEndSeatedResults().MinStress);

         PGStableProject loaded;
         LoadProject(SaveProject(project), loaded);
         Assert::AreEqual(1.6, loaded.Model.GetHeightOfGirderBottomAboveRoadway(Hauling));
         Assert::AreEqual(2.5, loaded.Model.GetHeightOfGirderBottomAboveRoadway(OneEndSeated));
         ExpectThrow<XProgrammingError>([&] { (void)model.GetHeightOfGirderBottomAboveRoadway(Lifting); });
      }

      TEST_METHOD(File_Version3)
      {
         FileText file(SaveProject(PGStableProject()));
         file.SetVersion("PGStable", 3).SetVersion("Girder", 2).RemoveUnit("PGStableLongitudinalRebar");
         PGStableProject loaded;
         LoadProject(file.Get(), loaded);
         Assert::IsTrue(loaded.Model.GetPGStableLongitudinalRebarData().RebarRows.empty());
         Assert::AreEqual(SaveProject(PGStableProject()), SaveProject(loaded));
      }

      // The first version of the file. A symmetric girder had half of the top flange on each side.
      TEST_METHOD(File_Version1)
      {
         PGStableProject project;
         project.HaulTruck = _T("HT40-72");
         FileText file(SaveProject(project));
         file.SetVersion("LibraryReferences", 1).Remove("LibraryReferences", "OneEndSeatedHaulTruck");
         file.SetVersion("PGStable", 1).Remove("PGStable", "StressPointType").Remove("PGStable", "Precamber");
         file.SetVersion("Girder", 1).RemoveUnit("PGStableLongitudinalRebar").Remove("Girder", "ConcreteType");
         for (const auto* face : { "StartFace", "EndFace" })
            file.SetVersion(face, 1).Remove(face, "Ixy").Remove(face, "Xleft").Rename(face, "Ytop", "Yt");

         for (const auto* unit : { "LiftingProblem", "HaulingProblem" })
         {
            file.SetVersion(unit, 1).InsertBefore(unit, "Camber", "<DirectCamber>-1</DirectCamber>");
            for (const auto* name : { "LateralCamber", "SweepGrowth", "BracketEccentricity", "BracketWeight" })
               file.Remove(unit, name);
         }
         file.InsertBefore("LiftingProblem", "WindLoadType", "<PlumbGirderStresses>0</PlumbGirderStresses>");
         file.SetValue("LiftingProblem", "Camber", "0.05");

         file.SetVersion("Strands", 1).Remove("Strands", "ex");
         file.RemoveUnit("OneEndSeatedProblem").RemoveUnit("OneEndSeatedCriteria");

         PGStableProject loaded;
         LoadProject(file.Get(), loaded);
         Assert::AreEqual(project.HaulTruck, loaded.OneEndSeatedHaulTruck);
         Assert::AreEqual(COMPUTE_STRESS_POINTS, loaded.Model.GetStressPointType());
         Assert::AreEqual(0.05, loaded.Model.GetLiftingStabilityProblem().GetCamber());
         Assert::AreEqual(1.0, loaded.Model.GetLiftingStabilityProblem().GetCamberMultiplier());

         // everything else is the same as in a new document
         auto problem = loaded.Model.GetLiftingStabilityProblem();
         problem.SetCamber(0);
         loaded.Model.SetLiftingStabilityProblem(problem);
         loaded.OneEndSeatedHaulTruck.clear();
         project.Model.CopyHaulingToOneEndSeated(); // the file didn't have one end seated
         Assert::AreEqual(SaveProject(project), SaveProject(loaded));
      }

      // Versions 2 to 6 of the problems
      TEST_METHOD(File_OlderProblems)
      {
         const auto current = SaveProject(PGStableProject());
         for (int version = 2; version <= 6; version++)
         {
            FileText file(current);
            for (const auto* unit : { "LiftingProblem", "HaulingProblem" })
            {
               file.SetVersion(unit, version);
               if (version < 3)
                  file.Remove(unit, "LateralCamber");
               if (version < 4)
                  file.InsertBefore(unit, "Camber", "<DirectCamber>0</DirectCamber>").InsertBefore(unit, "WindLoadType", "<EvaluateStressesAtEquilibriumAngle>0</EvaluateStressesAtEquilibriumAngle>");
               if (version < 5)
                  file.Remove(unit, "SweepGrowth");
               if (version < 6)
                  file.Remove(unit, "BracketEccentricity").Remove(unit, "BracketWeight");
            }
            PGStableProject loaded;
            LoadProject(file.Get(), loaded);
            Assert::AreEqual(current, SaveProject(loaded), std::to_wstring(version).c_str());
         }
      }

      // Version 2 of the strands had the lateral eccentricity before the other values, and no lateral locations
      TEST_METHOD(File_OlderStrands)
      {
         {
            FileText file(SaveProject(PGStableProject()));
            file.SetVersion("Strands", 2).Remove("Strands", "ex").InsertBefore("Strands", "XferLength", "<ex>0.02</ex>");
            PGStableProject loaded;
            LoadProject(file.Get(), loaded);
            Assert::AreEqual(0.02, loaded.Model.GetStrands(Prismatic, Lifting).ex);
         }
         {
            PGStableProject project;
            project.Model.SetStrands(Prismatic, Lifting, CreateDetailedStrands());
            FileText file(SaveProject(project));
            file.SetVersion("Strands", 1).Remove("Strands", "XferLength");
            for (int i = 0; i < 3; i++)
            {
               for (const auto* name : { "XpsStraight", "XpsHarped", "XpsTemp" })
                  file.Remove("Strands", name);
            }
            PGStableProject loaded;
            LoadProject(file.Get(), loaded);
            const auto& strands = loaded.Model.GetStrands(Prismatic, Lifting);
            Assert::AreEqual(size_t(3), strands.m_vFpe.size());
            for (const auto& fpe : strands.m_vFpe)
               Assert::AreEqual(0.0, fpe.XpsHarped);
         }
      }

      TEST_METHOD(File_Rejected_SaysWhyAndProjectDoesNotChange)
      {
         struct Test { LPCSTR Unit, Name, Value; };
         const auto file = SaveProject(CreateFullProject(Prismatic));
         const auto before = SaveProject(PGStableProject());
         for (const auto& [unit, name, value] : { Test{ "PGStable", "Units", "3" }, Test{ "PGStable", "GirderType", "2" }, Test{ "PGStable", "StressPointType", "-1" },
            Test{ "Girder", "ConcreteType", "9" }, Test{ "Girder", "BarSize", "3" }, Test{ "Girder", "BarGrade", "5" }, Test{ "Girder", "Density", "abc" },
            Test{ "HaulingProblem", "ImpactUsage", "3" }, Test{ "HaulingProblem", "CFType", "2" }, Test{ "LiftingProblem", "WindLoadType", "2" }, Test{ "LiftingProblem", "DefinitionMethod", "2" } })
         {
            PGStableProject project;
            const auto damaged = FileText(file).SetValue(unit, name, value).Get();
            const auto e = ExpectThrow<XStructuredLoad>([&] { LoadProject(damaged, project); });
            const std::_tstring expected(name, name + strlen(name));
            Assert::IsTrue(e.GetReasonCode() == XStructuredLoad::Reason::BadValue, expected.c_str());
            Assert::AreEqual(expected, *e.FindContextValue(_T("property")));
            Assert::AreEqual(before, SaveProject(project));
         }

         for (const auto* unit : { "PGStable", "Girder", "LiftingProblem", "Strands", "Criteria", "PGStableLongitudinalRebar", "LibraryReferences" })
         {
            PGStableProject project;
            const auto newer = FileText(file).SetVersion(unit, 99).Get();
            Assert::IsTrue(ExpectThrow<XStructuredLoad>([&] { LoadProject(newer, project); }).GetReasonCode() == XStructuredLoad::Reason::BadVersion);
            Assert::AreEqual(before, SaveProject(project));
         }

         PGStableProject project;
         (void)ExpectThrow<XStructuredLoad>([&] { LoadProject(FileText(file).RemoveUnit("Section").Get(), project); });
         Assert::AreEqual(before, SaveProject(project));
      }

      TEST_METHOD(File_Damaged_LoadsOrIsRejected)
      {
         for (auto girderType : { Prismatic, Nonprismatic })
         {
            auto result = WBFL::System::CheckLoadRobustness(SaveProject(CreateFullProject(girderType)), 1, 1000, [](IStream* pStream)
            {
               PGStableProject project;
               LoadStream(pStream, project);
               const auto& model = project.Model;
               const auto units = CreateGridUnits(true);
               (void)Grid::ToRows(model.GetGirder(model.GetGirderType()));
               CPGStableModel::Profile straight, harped, temp;
               for (auto modelType : { Lifting, Hauling, OneEndSeated })
               {
                  if (model.FindError(modelType))
                     continue;
                  model.GetStrandProfiles(model.GetStrands(model.GetGirderType(), modelType), model.GetGirder(model.GetGirderType()), &straight, &harped, &temp);
                  try
                  {
                     switch (modelType)
                     {
                     case Lifting: (void)model.GetLiftingCheckArtifact(); break;
                     case Hauling: (void)model.GetHaulingCheckArtifact(); break;
                     case OneEndSeated: (void)model.GetOneEndSeatedCheckArtifact(); break;
                     }
                  }
                  catch (const WBFL::FEA2D::XFEA2D&)
                  {
                     // The numbers are too large or too small to analyze, for example a load of 1e308. The reports tell the user.
                  }
               }
            });
            for (const auto& failure : result.Failures) Logger::WriteMessage(failure.c_str());
            Assert::IsTrue(result.Failures.empty());
            Assert::IsTrue(0 < result.Loaded);
            Assert::IsTrue(0 < result.Rejected);
         }
      }

      // Grids

      TEST_METHOD(Grid_EveryColumn_ReadsWhatItShows)
      {
         for (bool bUS : { true, false })
         {
            const auto units = CreateGridUnits(bUS);
            for (const auto columns : GetAllColumns())
            {
               for (const auto& column : columns)
               {
                  Float64 value = 1.23456789;
                  switch (column.Kind)
                  {
                  case Grid::Kind::Count: value = 12; break;
                  case Grid::Kind::Face: value = BOTTOM_STRANDS; break;
                  case Grid::Kind::BarSize: value = static_cast<Float64>(Rebar::Size::bs5); break;
                  case Grid::Kind::Number: break;
                  }
                  const auto text = Grid::ToText(column, value, units);
                  const auto read = Grid::FromText(column, _T(" ") + text + _T("\t"), units);
                  Assert::IsTrue(read.has_value(), text.c_str());
                  Assert::AreEqual(text, Grid::ToText(column, *read, units));
                  Assert::IsFalse(Grid::GetHeading(column, units).empty());
               }
            }
         }
      }

      TEST_METHOD(Grid_WrongText_IsNotRead)
      {
         const auto units = CreateGridUnits(true);
         for (const auto columns : GetAllColumns())
         {
            for (const auto& column : columns)
            {
               for (const auto* text : { _T(""), _T("  "), _T("abc"), _T("1x"), _T("1 2"), _T("1e999"), _T("nan"), _T("inf") })
                  Assert::IsFalse(Grid::FromText(column, text, units).has_value(), text);
               Assert::IsFalse(Grid::GetRequirement(column).empty());
               Assert::IsTrue(Grid::GetRequirement(column).find(_T('\n')) == std::_tstring::npos);
            }
         }

         const auto sections = Grid::GetSectionColumns();
         Assert::IsFalse(Grid::FromText(sections[0], _T("0"), units).has_value()); // height
         Assert::IsTrue(Grid::FromText(sections[1], _T("0"), units).has_value()); // a flange can be missing
         Assert::IsFalse(Grid::FromText(sections[1], _T("-1"), units).has_value());
         Assert::IsTrue(Grid::FromText(sections[6], _T("-1"), units).has_value()); // Ixy

         const auto bars = Grid::GetRebarColumns();
         for (const auto* text : { _T("0"), _T("-1"), _T("2.5"), _T("10001") })
            Assert::IsFalse(Grid::FromText(bars[2], text, units).has_value(), text);
         Assert::AreEqual(10000.0, *Grid::FromText(bars[2], _T("10000"), units));
         Assert::IsFalse(Grid::FromText(bars[1], _T("#12"), units).has_value());
      }

      TEST_METHOD(Grid_Face)
      {
         const auto units = CreateGridUnits(true);
         const auto& column = Grid::GetPrestressColumns()[4];
         Assert::AreEqual(Float64(TOP_STRANDS), *Grid::FromText(column, _T("top"), units));
         Assert::AreEqual(Float64(BOTTOM_STRANDS), *Grid::FromText(column, _T("BOTTOM "), units));
         Assert::AreEqual(std::_tstring(_T("Top")), Grid::ToText(column, TOP_STRANDS, units));
      }

      TEST_METHOD(Grid_NoNegativeZero)
      {
         const auto units = CreateGridUnits(true);
         for (const auto columns : GetAllColumns())
         {
            for (const auto& column : columns)
            {
               if (column.Kind == Grid::Kind::Number)
                  Assert::IsTrue(Grid::ToText(column, -1e-15, units).find(_T('-')) == std::_tstring::npos);
            }
         }
      }

      // Reading a cell must not change a value that the user didn't change
      TEST_METHOD(ShownValues_KeepExactValues)
      {
         const auto units = CreateGridUnits(true);
         const auto columns = Grid::GetStressPointColumns();
         const Grid::Row first{ 1.23456789012345, 2.0 / 3.0 }, second{ 0.1 / 3, 7.0 / 9.0 };
         Grid::ShownValues shown(columns);
         shown.InsertRow(0, second);
         shown.InsertRow(0, first);

         for (IndexType column : { 0, 1 })
         {
            Assert::AreEqual(first[column], *shown.Read(0, column, Grid::ToText(columns[column], first[column], units), units));
            Assert::AreEqual(second[column], *shown.Read(1, column, Grid::ToText(columns[column], second[column], units), units));

            // copied from one row to another, or to a new row
            Assert::AreEqual(first[column], *shown.Read(1, column, Grid::ToText(columns[column], first[column], units), units));
            Assert::AreEqual(second[column], *shown.Read(5, column, Grid::ToText(columns[column], second[column], units), units));
         }

         // a new text has its own value
         Assert::AreEqual(FromInches(12), *shown.Read(0, 0, _T("12"), units), 1e-12);
         Assert::IsFalse(shown.Read(0, 0, _T("abc"), units).has_value());

         // the user can undo the removal of a row
         shown.RemoveRows(0, 1);
         Assert::AreEqual(first[0], *shown.Read(1, 0, Grid::ToText(columns[0], first[0], units), units));
         shown.RemoveRows(0, 99); // more than there are
         shown.RemoveRows(99, 1);

         shown.InsertRow(0, first);
         shown.SetCells(0, second, 1, 1);
         Assert::AreEqual(first[0], *shown.Read(0, 0, Grid::ToText(columns[0], first[0], units), units));
         Assert::AreEqual(second[1], *shown.Read(0, 1, Grid::ToText(columns[1], second[1], units), units));

         shown.Clear();
         Assert::AreNotEqual(second[1], *shown.Read(0, 1, Grid::ToText(columns[1], second[1], units), units));
      }

      // The unit changed, so the text isn't the one that was shown
      TEST_METHOD(ShownValues_OtherUnits)
      {
         const auto us = CreateGridUnits(true), si = CreateGridUnits(false);
         const auto columns = Grid::GetStressPointColumns();
         Grid::ShownValues shown(columns);
         shown.InsertRow(0, { 1.0 / 3.0, 0 });
         const auto text = Grid::ToText(columns[0], 1.0 / 3.0, si);
         Assert::AreEqual(1.0 / 3.0, *shown.Read(0, 0, text, si));
         Assert::AreNotEqual(1.0 / 3.0, *shown.Read(0, 0, text, us));
      }

      TEST_METHOD(Rows_Prestress)
      {
         const auto strands = CreateDetailedStrands();
         auto rows = Grid::ToRows(strands.m_vFpe);
         Assert::IsTrue(Grid::ToPrestress(rows) == strands.m_vFpe);
         Assert::IsFalse(Grid::FindPrestressError(rows).has_value());

         std::swap(rows[0], rows[2]); // any order
         Assert::IsTrue(Grid::ToPrestress(rows) == strands.m_vFpe);

         rows.push_back(rows[1]);
         const auto error = Grid::FindPrestressError(rows);
         Assert::IsTrue(error.has_value());
         Assert::AreEqual(IndexType(3), error->Row);
         Assert::AreEqual(IndexType(0), error->Column);
      }

      TEST_METHOD(Rows_Sections)
      {
         const auto girder = CreateTwoSectionGirder();
         auto rows = Grid::ToRows(girder);
         Assert::AreEqual(size_t(4), rows.size());
         Assert::IsFalse(Grid::FindSectionError(rows).has_value());
         AreClose(FromInches(72 - 36.6), rows[0][8], _T("Ytop is shown as a positive number"));

         auto copy = girder;
         Grid::SetSections(rows, false, copy);
         Assert::IsTrue(copy == girder);

         // the user's stress points
         rows[1][Grid::SectionStressPointColumn + 7] = -1.5;
         Grid::SetSections(rows, true, copy);
         WBFL::Stability::Point TL, TR, BL, BR;
         copy.GetStressPoints(0, Section::End, &TL, &TR, &BL, &BR);
         Assert::AreEqual(-1.5, BR.Y());

         rows.pop_back();
         Assert::IsTrue(Grid::FindSectionError(rows).has_value());
         (void)ExpectThrow<XProgrammingError>([&] { Grid::SetSections(rows, false, copy); });
         Assert::IsTrue(Grid::FindSectionError({}).has_value());
      }

      TEST_METHOD(Rows_StressPoints)
      {
         const auto points = Grid::GetStressPoints(CPGStableModel().GetGirder(Prismatic));
         AreClose(FromInches(-21), std::fabs(points[0].X()) * -1);
         const auto rows = Grid::ToRows(points);
         Assert::AreEqual(size_t(4), rows.size());
         const auto copy = Grid::ToStressPoints(rows);
         for (IndexType i = 0; i < 4; i++)
         {
            Assert::AreEqual(points[i].X(), copy[i].X());
            Assert::AreEqual(points[i].Y(), copy[i].Y());
         }
      }

      // The user enters loads that act downwards as positive numbers, in any order
      TEST_METHOD(Rows_PointLoads)
      {
         const std::vector<std::pair<Float64, Float64>> loads{ { 1, -50 }, { 5, -100 }, { 5, 20 }, { 9, 0 } };
         auto rows = Grid::ToRows(loads);
         Assert::AreEqual(50.0, rows[0][1]);
         Assert::IsFalse(std::signbit(rows[3][1]));
         std::reverse(rows.begin(), rows.end());
         Assert::IsTrue(Grid::ToPointLoads(rows) == loads);
         Assert::IsTrue(Grid::ToPointLoads({}).empty());
      }

      TEST_METHOD(Rows_Rebar)
      {
         using Row = CPGStableLongitudinalRebarData::RebarRow;
         const std::vector<Row> bars{ { CPGStableLongitudinalRebarData::RebarFace::Top, Rebar::Size::bs5, 4, 0.05, 0.1 }, { CPGStableLongitudinalRebarData::RebarFace::Top, Rebar::Size::bs11, 1, 0.06, 0 } };
         auto rows = Grid::ToRows(bars);
         Assert::IsTrue(Grid::ToRebar(rows) == bars);
         Assert::IsFalse(Grid::FindRebarError(rows, Rebar::Type::A615, Rebar::Grade::Grade60).has_value());

         // two bars must have a spacing
         rows[1][2] = 2;
         const auto error = Grid::FindRebarError(rows, Rebar::Type::A615, Rebar::Grade::Grade60);
         Assert::IsTrue(error.has_value());
         Assert::AreEqual(IndexType(1), error->Row);
         Assert::AreEqual(IndexType(3), error->Column);
      }

      // The stability analysis wants the center of each bar, measured from the top center of the girder with Y up
      TEST_METHOD(BondedReinforcement_IsAtItsFace)
      {
         using Face = CPGStableLongitudinalRebarData::RebarFace;
         CPGStableLongitudinalRebarData data;
         data.RebarRows = { { Face::Top, Rebar::Size::bs5, 2, 0.05, 0.2 }, { Face::Bottom, Rebar::Size::bs5, 1, 0.04, 0 } };
         const WBFL::Geometry::Rectangle shape(WBFL::Geometry::Point2d(3, 7), 1.0, 2.0); // it can be anywhere
         const auto bars = CPGStableBondedReinforcement(shape, data).GetRebarSection(0);

         Assert::AreEqual(size_t(3), bars.size());
         const Float64 radius = bars[0].Rebar->GetNominalDiameter() / 2;
         Assert::IsTrue(0 < radius);
         Assert::AreEqual(-0.1, bars[0].Location.X(), 1e-9);
         Assert::AreEqual(0.1, bars[1].Location.X(), 1e-9);
         Assert::AreEqual(-0.05 - radius, bars[0].Location.Y(), 1e-9);
         Assert::AreEqual(-0.05 - radius, bars[1].Location.Y(), 1e-9);
         Assert::AreEqual(0.0, bars[2].Location.X(), 1e-9);
         Assert::AreEqual(-2.0 + 0.04 + radius, bars[2].Location.Y(), 1e-9);
      }

      // The higher tension stress limit is for the face in tension, with the bars on that side of the girder
      TEST_METHOD(BondedReinforcement_CountsOnlyOnTheTensionSide)
      {
         using Face = CPGStableLongitudinalRebarData::RebarFace;
         const auto get_area = [](Face face, Float64 cover, Float64 fTop, Float64 fBottom, Float64 maxCover)
         {
            CPGStableLongitudinalRebarData data;
            data.RebarRows = { { face, Rebar::Size::bs5, 2, cover, 0.2 } };
            const Float64 W = 1.0, H = 2.0;
            const auto shape = std::make_shared<WBFL::Geometry::Rectangle>(WBFL::Geometry::Point2d(0, 0), W, H);
            WBFL::GenericBridgeTools::AlternativeTensileStressInput input;
            input.shape = shape;
            input.rebarSection = CPGStableBondedReinforcement(*shape, data).GetRebarSection(0);
            input.fy = input.rebarSection.front().Rebar->GetYieldStrength();
            input.bLimitBarStress = false;
            input.bAdjustForDevelopmentLength = false;
            input.MaxCoverToUseHigherTensionStressLimit = maxCover;
            input.Ytg = H / 2;
            input.pntTopLeft = WBFL::Geometry::Point3d(-W / 2, H / 2, fTop);
            input.pntTopRight = WBFL::Geometry::Point3d(W / 2, H / 2, fTop);
            input.pntBottomLeft = WBFL::Geometry::Point3d(-W / 2, -H / 2, fBottom);
            input.pntBottomRight = WBFL::Geometry::Point3d(W / 2, -H / 2, fBottom);
            return WBFL::GenericBridgeTools::CalculateAlternativeTensileStressRequirements(input).AsProvided / input.rebarSection.front().Rebar->GetNominalArea();
         };

         Assert::AreEqual(2.0, get_area(Face::Top, 0.05, 1, -1, 0), 1e-9);
         Assert::AreEqual(0.0, get_area(Face::Top, 0.05, -1, 1, 0), 1e-9);
         Assert::AreEqual(2.0, get_area(Face::Bottom, 0.05, -1, 1, 0), 1e-9);
         Assert::AreEqual(0.0, get_area(Face::Bottom, 0.05, 1, -1, 0), 1e-9);

         // tension only in the top 0.02: the bars are in compression, so they count only with the largest cover rule
         Assert::AreEqual(0.0, get_area(Face::Top, 0.05, 1, -99, 0), 1e-9);
         Assert::AreEqual(2.0, get_area(Face::Top, 0.05, 1, -99, 0.06), 1e-9);
         Assert::AreEqual(0.0, get_area(Face::Top, 0.07, 1, -99, 0.06), 1e-9);
      }

      // Not every material has every bar. The list and the check must agree.
      TEST_METHOD(BarSizes_OfTheMaterial)
      {
         using Material = std::pair<Rebar::Type, Rebar::Grade>;
         const auto units = CreateGridUnits(true);
         for (const auto& [type, grade] : { Material(Rebar::Type::A615, Rebar::Grade::Grade40), Material(Rebar::Type::A615, Rebar::Grade::Grade60), Material(Rebar::Type::A615, Rebar::Grade::Grade75), Material(Rebar::Type::A706, Rebar::Grade::Grade60), Material(Rebar::Type::A1035, Rebar::Grade::Grade100) })
         {
            const auto sizes = Grid::GetBarSizes(type, grade);
            Assert::IsFalse(sizes.empty());
            for (auto size : { Rebar::Size::bs3, Rebar::Size::bs5, Rebar::Size::bs11, Rebar::Size::bs14, Rebar::Size::bs18 })
            {
               const Grid::Rows rows{ { 0.05, static_cast<Float64>(size), 1, 0 } };
               const auto text = Grid::ToText(Grid::GetRebarColumns()[Grid::RebarSizeColumn], static_cast<Float64>(size), units);
               const bool bListed = (_T("\n") + sizes).find(_T("\n") + text + _T("\n")) != std::_tstring::npos;
               Assert::AreEqual(bListed, !Grid::FindRebarError(rows, type, grade).has_value(), text.c_str());
            }
         }
      }
   };
}
