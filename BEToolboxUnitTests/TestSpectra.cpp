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
#include "..\Spectra\SpectraModel.h"
#include "..\TemporaryFiles.h"
#include <System\Exception.h>
#include <System\Checks.h>
#include <System\ExpectThrow.h>
#include <System\StructuredLoadXml.h>
#include <System\StructuredSaveXml.h>
#include <System\XmlMutator.h>
#include <Windows.h>
#include <fstream>
#include <limits>
#include <sstream>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;
using WBFL::System::XStructuredLoad;
using Result = CSpectraModel::Result;
using SiteFactors::Period;

namespace BEToolboxUnitTests
{
   namespace
   {
      std::string SaveModel(const CSpectraModel& model)
      {
         auto stream = WBFL::System::CreateMemoryStream("");
         WBFL::System::StructuredSaveXml save;
         save.BeginSave(stream.get());
         model.Save(&save);
         save.EndSave();
         return WBFL::System::ReadAllBytes(stream.get());
      }

      void LoadStream(IStream* pStream, CSpectraModel& model)
      {
         WBFL::System::StructuredLoadXml load;
         load.BeginLoad(pStream);
         model.Load(&load);
         load.EndLoad();
      }

      void LoadModel(const std::string& file, CSpectraModel& model)
      {
         auto stream = WBFL::System::CreateMemoryStream(file);
         LoadStream(stream.get(), model);
      }

      std::string SetValue(const std::string& file, const std::string& name, const std::string& value)
      {
         auto begin = file.find("<" + name + ">"), end = file.find("</" + name + ">");
         Assert::IsTrue(begin != std::string::npos && end != std::string::npos, L"The test's file doesn't have the property");
         begin += name.size() + 2;
         return file.substr(0, begin) + value + file.substr(end);
      }

      // The accelerations are planes, so the right value is known at every location
      Float64 S1At(Float64 lat, Float64 lng) { return 0.1 + 0.01 * (lat - 24.6) + 0.002 * (lng + 125); }

      const CSeismicHazardMap& GetPlaneMap()
      {
         static const CSeismicHazardMap map = []
         {
            std::vector<SpectralValues> values;
            values.reserve(SPECTRAL_VALUE_COUNT);
            for (int row = 0; row < RANGE_LATITUDE; row++)
               for (int col = 0; col < RANGE_LONGITUDE; col++)
               {
                  const Float64 lat = MAX_LATITUDE - row * INC_LATITUDE, lng = MIN_LONGITUDE + col * INC_LONGITUDE, S1 = S1At(lat, lng);
                  values.push_back({ lng, lat, S1, 3 * S1, 2 * S1 });
               }
            return CSeismicHazardMap(std::move(values));
         }();
         return map;
      }

      // BEToolbox's build puts the map next to the tests
      std::filesystem::path GetMapFile()
      {
         HMODULE hModule;
         ::GetModuleHandleEx(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCTSTR>(&GetMapFile), &hModule);
         TCHAR file[_MAX_PATH];
         ::GetModuleFileName(hModule, file, _MAX_PATH);
         // joined as text: std::filesystem's own functions for this don't link here (see WBFLUnits.hxx in the project)
         const std::_tstring folder(file, _tcsrchr(file, _T('\\')) + 1);
         return folder + _T("us_hazard_7pc75.2014.bin");
      }
   }

   TEST_CLASS(TestSpectra)
   {
   public:
      TEST_METHOD(Map_EveryPartOfTheMap_IncludingTheEdges)
      {
         const auto& map = GetPlaneMap();
         for (Float64 lat : { 24.6, 24.6 + 1.0e-10, 24.61, 24.65, 33.333, 46.981394, 49.95, 49.99, 50.0 })
            for (Float64 lng : { -125.0, -124.99, -122.91888, -100.0, -77.777, -65.05, -65.01, -65.0 - 1.0e-10, -65.0 })
            {
               Assert::IsTrue(CSeismicHazardMap::IsOnMap(lat, lng));
               const auto acc = map.GetAccelerations(lat, lng);
               const Float64 S1 = S1At(lat, lng);
               Assert::AreEqual(S1, acc.S1, 1.0e-9);
               Assert::AreEqual(3 * S1, acc.Ss, 1.0e-9);
               Assert::AreEqual(2 * S1, acc.PGA, 1.0e-9);
            }
      }

      TEST_METHOD(Map_OutsideTheMap)
      {
         const Float64 nan = std::numeric_limits<Float64>::quiet_NaN();
         for (auto [lat, lng] : { std::pair(24.59, -100.0), std::pair(50.01, -100.0), std::pair(40.0, -125.01), std::pair(40.0, -64.99), std::pair(40.0, 100.0), std::pair(nan, -100.0), std::pair(40.0, nan) })
         {
            Assert::IsFalse(CSeismicHazardMap::IsOnMap(lat, lng));
            ExpectThrow<XProgrammingError>([&] { (void)GetPlaneMap().GetAccelerations(lat, lng); });
            CSpectraModel model;
            model.Latitude = lat;
            model.Longitude = lng;
            CResponseSpectra spectra;
            Assert::IsTrue(model.ComputeSpectra(GetPlaneMap(), &spectra) == Result::InvalidLocation);
         }
      }

      // The program's own map. The accelerations are for the location in a new document.
      TEST_METHOD(Map_ProgramFile)
      {
         const auto map = CSeismicHazardMap::Load(GetMapFile());
         Assert::IsTrue(map.has_value(), L"The map isn't next to the tests. Build BEToolbox first.");
         const CSpectraModel model;
         const auto acc = map->GetAccelerations(model.Latitude, model.Longitude);
         Assert::AreEqual(0.430152605440, acc.PGA, 1.0e-9);
         Assert::AreEqual(0.966724739720, acc.Ss, 1.0e-9);
         Assert::AreEqual(0.299515287440, acc.S1, 1.0e-9);
      }

      TEST_METHOD(Map_WrongFile_NoMap)
      {
         CTemporaryFiles files;
         const auto file = *files.CreateName(_T("map_"), _T("bin"));
         Assert::IsFalse(CSeismicHazardMap::Load(file).has_value()); // not there
         std::ofstream(std::filesystem::path(file)) << "not a map";
         Assert::IsFalse(CSeismicHazardMap::Load(file).has_value());

         // the right size, and nothing in it
         std::filesystem::resize_file(file, SPECTRAL_VALUE_COUNT * sizeof(SpectralValues));
         Assert::IsFalse(CSeismicHazardMap::Load(file).has_value());
      }

      TEST_METHOD(SiteFactors_TablesAreComplete)
      {
         for (auto specification : { WSDOT_BDM, AASHTO_LRFD, AASHTO_SEISMIC })
            for (auto period : { Period::Zero, Period::Short, Period::Long })
            {
               const auto& table = SiteFactors::GetTable(specification, period);
               Assert::AreEqual(std::size_t(specification == WSDOT_BDM ? 6 : 5), table.Accelerations.size());
               for (int i = 0; i < 5; i++)
               {
                  const auto siteClass = static_cast<SiteClass>(i);
                  Assert::AreEqual(table.Accelerations.size(), table.Factors[i].size());
                  for (std::size_t j = 0; j < table.Accelerations.size(); j++)
                     Assert::AreEqual(table.Factors[i][j], SiteFactors::GetFactor(specification, period, siteClass, table.Accelerations[j]), 1.0e-12);
                  Assert::AreEqual(table.Factors[i].front(), SiteFactors::GetFactor(specification, period, siteClass, 0.0), 1.0e-12);
                  Assert::AreEqual(table.Factors[i].back(), SiteFactors::GetFactor(specification, period, siteClass, 9.0), 1.0e-12);
               }
               ExpectThrow<XProgrammingError>([&] { (void)SiteFactors::GetFactor(specification, period, scF, 0.1); });
            }
         Assert::AreEqual(1.5, SiteFactors::GetFactor(AASHTO_LRFD, Period::Zero, scD, 0.15), 1.0e-12); // halfway from 1.6 to 1.4
         Assert::AreEqual(1.35, SiteFactors::GetFactor(WSDOT_BDM, Period::Zero, scD, 0.25), 1.0e-12);
      }

      TEST_METHOD(Spectrum_HandCalculation)
      {
         CResponseSpectra s;
         s.Init(0.4, 1.0, 0.3, 1.1, 1.2, 2.0); // As = 0.44, Sds = 1.2, Sd1 = 0.6, Ts = 0.5, To = 0.1
         Assert::AreEqual(0.44, s.GetAs(), 1.0e-12);
         Assert::AreEqual(1.2, s.GetSds(), 1.0e-12);
         Assert::AreEqual(0.6, s.GetSd1(), 1.0e-12);
         Assert::AreEqual(0.5, s.GetTs(), 1.0e-12);
         Assert::AreEqual(0.1, s.GetTo(), 1.0e-12);
         Assert::AreEqual(0.44, s.GetSa(0), 1.0e-12);
         Assert::AreEqual(0.82, s.GetSa(0.05), 1.0e-12);
         Assert::AreEqual(1.2, s.GetSa(0.1), 1.0e-12);
         Assert::AreEqual(1.2, s.GetSa(0.5), 1.0e-12);
         Assert::AreEqual(0.6, s.GetSa(1.0), 1.0e-12);
         Assert::AreEqual(0.15, s.GetSa(4.0), 1.0e-12);

         const auto values = s.GetSpectraValues(4.0, 0.2);
         Assert::AreEqual(0.0, values.front().first);
         Assert::AreEqual(4.0, values.back().first);
         for (std::size_t i = 1; i < values.size(); i++) Assert::IsTrue(values[i - 1].first < values[i].first);
      }

      TEST_METHOD(Spectrum_DesignCategories)
      {
         auto sdc = [](Float64 Sd1, SpecificationType specification) { CResponseSpectra s; s.Init(1, 1, Sd1, 1, 1, 1); return std::_tstring(s.GetSDC(specification)); };
         const std::pair<Float64, int> limits[] = { { 0.0, 0 }, { 0.149, 0 }, { 0.15, 1 }, { 0.299, 1 }, { 0.30, 2 }, { 0.499, 2 }, { 0.50, 3 }, { 2.0, 3 } };
         for (auto [Sd1, category] : limits)
         {
            Assert::AreEqual(std::_tstring(1, _T('1') + category), sdc(Sd1, AASHTO_LRFD));
            Assert::AreEqual(std::_tstring(1, _T('A') + category), sdc(Sd1, WSDOT_BDM));
            Assert::AreEqual(std::_tstring(1, _T('A') + category), sdc(Sd1, AASHTO_SEISMIC));
         }
      }

      // With a low acceleration, site class F used to read past the end of the site factors
      TEST_METHOD(SiteClassF_AlwaysSiteSpecific)
      {
         for (Float64 lat : { 24.7, 49.9 }) // Ss is about 0.3 and 1.1 on the plane map
         {
            CSpectraModel model;
            model.Latitude = lat;
            model.Class = scF;
            CResponseSpectra spectra;
            Assert::IsTrue(model.ComputeSpectra(GetPlaneMap(), &spectra) == Result::SiteSpecific);
            model.Class = scE;
            Assert::IsTrue(model.ComputeSpectra(GetPlaneMap(), &spectra) == Result::OK);
            Assert::AreEqual(S1At(lat, model.Longitude), spectra.GetS1(), 1.0e-9);
         }
      }

      TEST_METHOD(Export_ForCSiBridge)
      {
         CSpectraModel model;
         model.Class = scD;
         CResponseSpectra spectra;
         spectra.Init(0.4, 1.0, 0.3, 1.1, 1.2, 2.0);
         std::ostringstream os;
         model.Export(os, spectra, _T("December 26, 2026"));
         std::istringstream is(os.str());
         std::string line;
         std::vector<std::string> lines;
         while (std::getline(is, line)) lines.push_back(line);
         Assert::AreEqual(std::string("$ This response spectrum created by BridgeLink-BEToolbox-Spectra, December 26, 2026"), lines[0]);
         Assert::AreEqual(std::string("$ Site Coordinates: 46.9814\xB0 N, 122.919\xB0 W"), lines[1]);
         Assert::AreEqual(std::string("$ Site Soil Classification: Site Class D - Stiff Soil"), lines[2]);
         Assert::AreEqual(std::string("0.25\t0.15"), lines[4]);
         Assert::AreEqual(std::string("1.79769e+308\t0.44"), lines.back());
         Assert::AreEqual(spectra.GetSpectraValues(SPECTRUM_MAX_PERIOD, SPECTRUM_STEP_SIZE).size() + 4, lines.size());
      }

      TEST_METHOD(File_SaveAndLoad)
      {
         for (auto specification : { WSDOT_BDM, AASHTO_LRFD, AASHTO_SEISMIC })
            for (auto siteClass : { scA, scB, scC, scD, scE, scF })
            {
               CSpectraModel model, loaded;
               model.Specification = specification;
               model.Class = siteClass;
               model.Latitude = 40.5;
               model.Longitude = -100.25;
               LoadModel(SaveModel(model), loaded);
               Assert::IsTrue(loaded == model);
            }
      }

      // Version 1 didn't have the specification
      TEST_METHOD(File_Version1_UsesBDM)
      {
         CSpectraModel loaded;
         loaded.Specification = AASHTO_LRFD;
         LoadModel("<?xml version=\"1.0\"?>\n<Spectra version=\"1\"><Latitude>47.5</Latitude><Longitude>-120.5</Longitude><SiteClass>3</SiteClass></Spectra>", loaded);
         Assert::IsTrue(loaded.Specification == WSDOT_BDM);
         Assert::AreEqual(47.5, loaded.Latitude);
         Assert::AreEqual(-120.5, loaded.Longitude);
         Assert::IsTrue(loaded.Class == scD);
      }

      TEST_METHOD(File_Rejected_SaysWhyAndModelDoesNotChange)
      {
         const auto file = SaveModel(CSpectraModel());
         for (const auto& [name, value] : { std::pair("Specification", "3"), std::pair("Specification", "-1"), std::pair("SiteClass", "6"), std::pair("SiteClass", "-1"), std::pair("Latitude", "abc") })
         {
            CSpectraModel model;
            model.Class = scE;
            const auto before = model;
            auto e = ExpectThrow<XStructuredLoad>([&] { LoadModel(SetValue(file, name, value), model); });
            Assert::IsTrue(e.GetReasonCode() == XStructuredLoad::Reason::BadValue);
            Assert::AreEqual(std::_tstring(name, name + strlen(name)), *e.FindContextValue(_T("property")));
            Assert::IsTrue(model == before);
         }
         auto newer = file;
         const auto version = newer.find("version=\"2");
         Assert::IsTrue(version != std::string::npos);
         newer[version + 9] = '3';
         CSpectraModel model;
         Assert::IsTrue(ExpectThrow<XStructuredLoad>([&] { LoadModel(newer, model); }).GetReasonCode() == XStructuredLoad::Reason::BadVersion);
      }

      TEST_METHOD(File_Damaged_LoadsOrIsRejected)
      {
         auto result = WBFL::System::CheckLoadRobustness(SaveModel(CSpectraModel()), 1, 1000, [](IStream* pStream)
         {
            CSpectraModel model;
            LoadStream(pStream, model);
            CResponseSpectra spectra;
            if (model.ComputeSpectra(GetPlaneMap(), &spectra) == Result::OK)
               (void)spectra.GetSpectraValues(SPECTRUM_MAX_PERIOD, SPECTRUM_STEP_SIZE);
         });
         for (const auto& failure : result.Failures) Logger::WriteMessage(failure.c_str());
         Assert::IsTrue(result.Failures.empty());
         Assert::IsTrue(0 < result.Loaded);
         Assert::IsTrue(0 < result.Rejected);
      }
   };
}
