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
#include "..\Bearing\BearingModel.h"
#include <System\Exception.h>
#include <System\Checks.h>
#include <System\ExpectThrow.h>
#include <System\StructuredLoadXml.h>
#include <System\StructuredSaveXml.h>
#include <System\XmlMutator.h>
#include <Units\Convert.h>
#include <Windows.h>
#include <limits>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::EngTools;
using WBFL::EAF::UnitMode;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;
using WBFL::System::XStructuredLoad;
using WBFL::Units::ConvertToSysUnits;
using Measure = WBFL::Units::Measure;

namespace BEToolboxUnitTests
{
   // Writes a bearing as the program does, and returns the file
   std::string Save(const CBearingModel& model, UnitMode unitMode = UnitMode::US)
   {
      auto stream = WBFL::System::CreateMemoryStream("");
      WBFL::System::StructuredSaveXml save;
      save.BeginSave(stream.get());
      model.Save(&save, unitMode);
      save.EndSave();
      return WBFL::System::ReadAllBytes(stream.get());
   }

   UnitMode LoadStream(IStream* pStream, CBearingModel& model)
   {
      WBFL::System::StructuredLoadXml load;
      load.BeginLoad(pStream);
      auto unitMode = model.Load(&load);
      load.EndLoad();
      return unitMode;
   }

   UnitMode Load(const std::string& file, CBearingModel& model)
   {
      auto stream = WBFL::System::CreateMemoryStream(file);
      return LoadStream(stream.get(), model);
   }

   std::string Replace(std::string file, const std::string& from, const std::string& to)
   {
      auto pos = file.find(from);
      Assert::IsTrue(pos != std::string::npos, L"The test's file doesn't have the text to replace");
      return file.replace(pos, from.size(), to);
   }

   // Replaces a property's value
   std::string SetValue(const std::string& file, const std::string& name, const std::string& value)
   {
      auto begin = file.find("<" + name + ">");
      auto end = file.find("</" + name + ">");
      Assert::IsTrue(begin != std::string::npos && end != std::string::npos, L"The test's file doesn't have the property");
      begin += name.size() + 2;
      return file.substr(0, begin) + value + file.substr(end);
   }

   // Every value differs from a new document's
   CBearingModel CreateModel(BearingAnalysisMethod method = BearingAnalysisMethod::MethodA)
   {
      Bearing bearing;
      bearing.SetLength(0.25);
      bearing.SetWidth(0.50);
      bearing.SetShearModulusMinimum(0.9e6);
      bearing.SetShearModulusMaximum(1.2e6);
      bearing.SetIntermediateLayerThickness(0.012);
      bearing.SetCoverThickness(0.006);
      bearing.SetSteelShimThickness(0.002);
      bearing.SetYieldStrength(345.0e6);
      bearing.SetFatigueThreshold(165.0e6);
      bearing.SetNumIntLayers(7);
      bearing.SetDensitySteel(7800.0);
      bearing.SetDensityElastomer(1150.0);
      bearing.SetUseExternalPlates(true);

      BearingLoads loads;
      loads.SetDeadLoad(500.0e3);
      loads.SetLiveLoad(300.0e3);
      loads.SetRotationX(0.011);
      loads.SetRotationY(0.003);
      loads.SetStaticRotation(0.007);
      loads.SetCyclicRotation(0.002);
      loads.SetShearDeformation(0.015);
      loads.SetFixedTranslationX(false);
      loads.SetFixedTranslationY(true);

      CBearingModel model;
      model.Set(bearing, loads, method, CBearingModel::Edition::EighthEdition2017);
      return model;
   }

   void AssertEqual(const CBearingModel& expected, const CBearingModel& actual)
   {
      Assert::AreEqual(Save(expected), Save(actual)); // everything the tool keeps is in the file
   }

   TEST_CLASS(TestBearingModel)
   {
   public:

      TEST_METHOD(NewModel)
      {
         CBearingModel model;
         Assert::AreEqual(ConvertToSysUnits(11.0, Measure::Inch), model.GetBearing().GetLength(), 1.0e-9);
         Assert::AreEqual(ConvertToSysUnits(27.0, Measure::Inch), model.GetBearing().GetWidth(), 1.0e-9);
         Assert::AreEqual(ConvertToSysUnits(140.0, Measure::PSI), model.GetBearing().GetShearModulusMinimum(), 1.0e-3);
         Assert::AreEqual(ConvertToSysUnits(190.0, Measure::PSI), model.GetBearing().GetShearModulusMaximum(), 1.0e-3);
         Assert::AreEqual(ConvertToSysUnits(133.0, Measure::Kip), model.GetLoads().GetTotalLoad(), 1.0e-3);
         Assert::IsTrue(model.GetCriteria().AnalysisMethod == BearingAnalysisMethod::MethodB);
         Assert::IsTrue(model.GetCriteria().GetSpecification() == WBFL::LRFD::BDSManager::GetLatestEdition());
      }

      // The allowable values must be for the bearing in the document. When a file was opened they used to be
      // for the default bearing, until the user pressed Update.
      TEST_METHOD(Check_AllowableValuesAreForThisBearing)
      {
         auto check = [](const CBearingModel& model)
         {
            const auto artifact = model.Check(); // the criteria are a part of the artifact
            const auto& criteria = artifact.GetBearingDesignCriteria();

            // Method A, LRFD 14.7.6.3.2: total load/(1.25 ksi) = 800 kN/8618.4466 kPa = 0.0928241 m^2
            Assert::AreEqual(0.0928241, criteria.GetMinimumAllowableArea(), 1.0e-6);
            Assert::AreEqual(0.0928241 / 0.50, criteria.GetMinimumAllowableLength(), 1.0e-6); // area/width
            Assert::AreEqual(0.0928241 / 0.25, criteria.GetMinimumAllowableWidth(), 1.0e-6);  // area/length

            // total load/area = 6.4 MPa; 6.4/(1.25*0.9 MPa) = 5.68889
            Assert::AreEqual(5.688889, criteria.GetMinimumAllowableShapeFactor(), 1.0e-5);
         };

         auto model = CreateModel();
         check(model);

         CBearingModel opened;
         Load(Save(model), opened);
         check(opened);
      }

      TEST_METHOD(Check_NewModel_AllowableValues)
      {
         // A new document's shear modulus is 140 psi. 133 kip/(11 in * 27 in) = 0.447811 ksi; /(1.25*0.140 ksi) = 2.558923
         CBearingModel model;
         Assert::AreEqual(2.558923, model.Check().GetBearingDesignCriteria().GetMinimumAllowableShapeFactor(), 1.0e-5);
      }

      TEST_METHOD(Set_InvalidInput_ProgrammingErrorAndNoChange)
      {
         const CBearingModel before;
         auto model = before;

         auto bearing = before.GetBearing();
         bearing.SetLength(0.0);
         ExpectThrow<XProgrammingError>([&] { model.Set(bearing, before.GetLoads(), BearingAnalysisMethod::MethodA, CBearingModel::OldestEdition); });
         ExpectThrow<XProgrammingError>([&] { model.Set(before.GetBearing(), before.GetLoads(), BearingAnalysisMethod::MethodA, CBearingModel::Edition::LastEdition); });
         AssertEqual(before, model);
      }

      TEST_METHOD(IsValid_Bearing)
      {
         const auto good = CBearingModel().GetBearing();
         Assert::IsTrue(CBearingModel::IsValid(good));

         const auto nan = std::numeric_limits<Float64>::quiet_NaN();
         using Setter = void (Bearing::*)(Float64);

         for (Setter set : { &Bearing::SetLength, &Bearing::SetWidth, &Bearing::SetShearModulusMinimum, &Bearing::SetShearModulusMaximum, &Bearing::SetIntermediateLayerThickness, &Bearing::SetCoverThickness })
         {
            for (auto value : { 0.0, -1.0, nan })
            {
               auto bearing = good;
               (bearing.*set)(value);
               Assert::IsFalse(CBearingModel::IsValid(bearing));
            }
         }

         for (Setter set : { &Bearing::SetSteelShimThickness, &Bearing::SetYieldStrength, &Bearing::SetFatigueThreshold, &Bearing::SetDensitySteel, &Bearing::SetDensityElastomer })
         {
            auto bearing = good;
            (bearing.*set)(0.0);
            Assert::IsTrue(CBearingModel::IsValid(bearing));
            (bearing.*set)(-1.0);
            Assert::IsFalse(CBearingModel::IsValid(bearing));
            (bearing.*set)(nan);
            Assert::IsFalse(CBearingModel::IsValid(bearing));
         }

         auto bearing = good;
         bearing.SetNumIntLayers(0);
         Assert::IsFalse(CBearingModel::IsValid(bearing));
      }

      TEST_METHOD(IsValid_Edition)
      {
         using Edition = CBearingModel::Edition;
         Assert::IsFalse(CBearingModel::IsValid(Edition::FourthEditionWith2008Interims));
         Assert::IsTrue(CBearingModel::IsValid(Edition::FourthEditionWith2009Interims));
         Assert::IsTrue(CBearingModel::IsValid(WBFL::LRFD::BDSManager::GetLatestEdition()));
         Assert::IsFalse(CBearingModel::IsValid(Edition::LastEdition));
      }

      TEST_METHOD(File_SaveAndLoad)
      {
         for (auto method : { BearingAnalysisMethod::MethodA, BearingAnalysisMethod::MethodB })
         {
            for (auto unitMode : { UnitMode::SI, UnitMode::US })
            {
               auto model = CreateModel(method);
               CBearingModel loaded;
               Assert::IsTrue(Load(Save(model, unitMode), loaded) == unitMode);
               AssertEqual(model, loaded);
            }
         }
      }

      // Version 1.2 as the program wrote it before the file code moved into CBearingModel
      TEST_METHOD(File_Version12)
      {
         CBearingModel loaded;
         auto unitMode = Load("<?xml version=\"1.0\"?>\n<Bearing version=\"1.2\"><Specification>22</Specification><Units>1</Units><Analysis_Method>0</Analysis_Method>"
            "<Fixed_X_Translation>0</Fixed_X_Translation><Fixed_Y_Translation>-1</Fixed_Y_Translation><Use_External_Plates>-1</Use_External_Plates>" + Values() + "</Bearing>", loaded);
         Assert::IsTrue(unitMode == UnitMode::SI);
         AssertEqual(CreateModel(), loaded);
      }

      // Version 1.1 doesn't have the specification, and the method has another name
      TEST_METHOD(File_Version11)
      {
         CBearingModel loaded;
         auto unitMode = Load("<?xml version=\"1.0\"?>\n<Bearing version=\"1.1\"><Units>2</Units><Analysis_Method_A>0</Analysis_Method_A>"
            "<Fixed_X_Translation>0</Fixed_X_Translation><Fixed_Y_Translation>-1</Fixed_Y_Translation><Use_External_Plates>-1</Use_External_Plates>" + Values() + "</Bearing>", loaded);
         Assert::IsTrue(unitMode == UnitMode::US);

         auto expected = CreateModel();
         expected.Set(expected.GetBearing(), expected.GetLoads(), BearingAnalysisMethod::MethodA, WBFL::LRFD::BDSManager::GetLatestEdition());
         AssertEqual(expected, loaded);
      }

      // Version 1.0 doesn't have the external plates either
      TEST_METHOD(File_Version10)
      {
         CBearingModel loaded;
         Load("<?xml version=\"1.0\"?>\n<Bearing version=\"1.0\"><Units>2</Units><Analysis_Method_A>1</Analysis_Method_A>"
            "<Fixed_X_Translation>0</Fixed_X_Translation><Fixed_Y_Translation>-1</Fixed_Y_Translation>" + Values() + "</Bearing>", loaded);
         Assert::IsTrue(loaded.GetCriteria().AnalysisMethod == BearingAnalysisMethod::MethodB);
         Assert::IsFalse(loaded.GetBearing().UseExternalPlates());
         Assert::AreEqual(0.25, loaded.GetBearing().GetLength());
         Assert::AreEqual(0.015, loaded.GetLoads().GetShearDeformation());
      }

      TEST_METHOD(File_Rejected_SaysWhyAndModelDoesNotChange)
      {
         using Reason = XStructuredLoad::Reason;
         const auto file = Save(CreateModel());

         auto check = [](const std::string& damaged, Reason reason, const std::_tstring& property)
         {
            const CBearingModel before;
            auto model = before;
            auto e = ExpectThrow<XStructuredLoad>([&] { Load(damaged, model); });
            Assert::IsTrue(e.GetReasonCode() == reason);
            if (!property.empty())
            {
               const auto* pProperty = e.FindContextValue(_T("property"));
               Assert::IsNotNull(pProperty);
               Assert::AreEqual(property, *pProperty);
            }
            AssertEqual(before, model);
         };

         check(Replace(file, "version=\"1.2", "version=\"1.3"), Reason::BadVersion, _T(""));
         check(Replace(file, "version=\"1.2", "version=\"0.9"), Reason::BadVersion, _T(""));
         check(SetValue(file, "Specification", "14"), Reason::BadValue, _T("Specification"));
         check(SetValue(file, "Specification", "99"), Reason::BadValue, _T("Specification"));
         check(SetValue(file, "Units", "3"), Reason::BadValue, _T("Units"));
         check(SetValue(file, "Analysis_Method", "2"), Reason::BadValue, _T("Analysis_Method"));
         check(SetValue(file, "Fixed_X_Translation", "maybe"), Reason::BadValue, _T("Fixed_X_Translation"));
         check(SetValue(file, "n", "0"), Reason::BadValue, _T("n"));
         check(SetValue(file, "n", "-1"), Reason::BadValue, _T("n"));
         check(SetValue(file, "DL", "abc"), Reason::BadValue, _T("DL"));

         for (std::string name : { "Length", "Width", "Gmin", "Gmax", "tlayer", "tcover" })
            check(SetValue(file, name, "0"), Reason::BadValue, std::_tstring(name.begin(), name.end()));

         for (std::string name : { "tshim", "fy", "fth", "ps", "pe" })
            check(SetValue(file, name, "-1"), Reason::BadValue, std::_tstring(name.begin(), name.end()));

         check(Replace(Replace(file, "<shear_def>", "<other>"), "</shear_def>", "</other>"), Reason::MissingProperty, _T("shear_def"));
      }

      // Damages the file in many ways. Every damaged file must load or be rejected; nothing else may happen.
      TEST_METHOD(File_Damaged_LoadsOrIsRejected)
      {
         auto result = WBFL::System::CheckLoadRobustness(Save(CreateModel()), 1, 1000, [](IStream* pStream)
         {
            CBearingModel model;
            LoadStream(pStream, model);
            Assert::IsTrue(CBearingModel::IsValid(model.GetBearing()));
            Assert::IsTrue(CBearingModel::IsValid(model.GetCriteria().GetSpecification()));
            auto artifact = model.Check();
            artifact.MinimumAreaCheck();
         });
         for (const auto& failure : result.Failures)
            Logger::WriteMessage(failure.c_str());
         Assert::IsTrue(result.Failures.empty());
         Assert::IsTrue(0 < result.Loaded);
         Assert::IsTrue(0 < result.Rejected);
      }

   private:
      // CreateModel's values, which are the same in every version
      static std::string Values()
      {
         return "<Length>0.25</Length><Width>0.5</Width><Gmin>900000</Gmin><Gmax>1200000</Gmax><tlayer>0.012</tlayer><tcover>0.006</tcover><tshim>0.002</tshim>"
            "<fy>345000000</fy><fth>165000000</fth><n>7</n><ps>7800</ps><pe>1150</pe><DL>500000</DL><LL>300000</LL><rotx>0.011</rotx><roty>0.003</roty>"
            "<rot_static>0.007</rot_static><rot_cyclic>0.002</rot_cyclic><shear_def>0.015</shear_def>";
      }
   };
}
