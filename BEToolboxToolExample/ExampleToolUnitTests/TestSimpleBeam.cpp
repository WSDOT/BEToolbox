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
#include "..\ExampleTool\SimpleBeam.h"
#include <System\Exception.h>
#include <System\Checks.h>
#include <System\ExpectThrow.h>
#include <System\StructuredLoadXml.h>
#include <System\StructuredSaveXml.h>
#include <System\XmlMutator.h>
#include <Windows.h>
#include <limits>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;
using WBFL::System::XStructuredLoad;

namespace ExampleToolUnitTests
{
   // Writes a beam as the program does, and returns the file
   std::string Save(const CSimpleBeam& beam)
   {
      auto stream = WBFL::System::CreateMemoryStream("");
      WBFL::System::StructuredSaveXml save;
      save.BeginSave(stream.get());
      beam.Save(&save);
      save.EndSave();
      return WBFL::System::ReadAllBytes(stream.get());
   }

   void LoadStream(IStream* pStream, CSimpleBeam& beam)
   {
      WBFL::System::StructuredLoadXml load;
      load.BeginLoad(pStream);
      beam.Load(&load);
      load.EndLoad();
   }

   void Load(const std::string& file, CSimpleBeam& beam)
   {
      auto stream = WBFL::System::CreateMemoryStream(file);
      LoadStream(stream.get(), beam);
   }

   std::string Replace(std::string file, const std::string& from, const std::string& to)
   {
      auto pos = file.find(from);
      Assert::IsTrue(pos != std::string::npos, L"The test's file doesn't have the text to replace");
      return file.replace(pos, from.size(), to);
   }

   CSimpleBeam CreateBeam(Float64 spanLength, Float64 uniformLoad)
   {
      CSimpleBeam beam;
      beam.SetSpanLength(spanLength);
      beam.SetUniformLoad(uniformLoad);
      return beam;
   }

   TEST_CLASS(TestSimpleBeam)
   {
   public:

      // Compare with values calculated by hand, not with values the program printed
      TEST_METHOD(Analyze_HandCalculation)
      {
         auto results = CreateBeam(20.0, 12000.0).Analyze();
         Assert::AreEqual(120000.0, results.EndReaction, 1.0e-6); // 12 kN/m * 20 m / 2 = 120 kN
         Assert::AreEqual(600000.0, results.MaxMoment, 1.0e-6);   // 12 kN/m * (20 m)^2 / 8 = 600 kN-m
      }

      TEST_METHOD(Analyze_NoLoad)
      {
         auto results = CreateBeam(20.0, 0.0).Analyze();
         Assert::AreEqual(0.0, results.EndReaction);
         Assert::AreEqual(0.0, results.MaxMoment);
      }

      TEST_METHOD(Input_Limits)
      {
         const auto nan = std::numeric_limits<Float64>::quiet_NaN();

         Assert::IsTrue(CSimpleBeam::IsValidSpanLength(0.001));
         Assert::IsTrue(CSimpleBeam::IsValidSpanLength(CSimpleBeam::MaxSpanLength));
         Assert::IsFalse(CSimpleBeam::IsValidSpanLength(0.0));
         Assert::IsFalse(CSimpleBeam::IsValidSpanLength(-1.0));
         Assert::IsFalse(CSimpleBeam::IsValidSpanLength(CSimpleBeam::MaxSpanLength + 0.001));
         Assert::IsFalse(CSimpleBeam::IsValidSpanLength(nan));

         Assert::IsTrue(CSimpleBeam::IsValidUniformLoad(0.0));
         Assert::IsTrue(CSimpleBeam::IsValidUniformLoad(CSimpleBeam::MaxUniformLoad));
         Assert::IsFalse(CSimpleBeam::IsValidUniformLoad(-0.001));
         Assert::IsFalse(CSimpleBeam::IsValidUniformLoad(CSimpleBeam::MaxUniformLoad + 1));
         Assert::IsFalse(CSimpleBeam::IsValidUniformLoad(nan));
      }

      TEST_METHOD(Setters_InvalidValue_ProgrammingErrorAndNoChange)
      {
         CSimpleBeam beam;
         ExpectThrow<XProgrammingError>([&] { beam.SetSpanLength(0.0); });
         ExpectThrow<XProgrammingError>([&] { beam.SetUniformLoad(-1.0); });
         Assert::IsTrue(beam == CSimpleBeam());
      }

      TEST_METHOD(File_SaveAndLoad)
      {
         auto beam = CreateBeam(12.345678901234, 9876.54321);
         CSimpleBeam loaded;
         Load(Save(beam), loaded);
         Assert::AreEqual(beam.GetSpanLength(), loaded.GetSpanLength(), 1.0e-12);
         Assert::AreEqual(beam.GetUniformLoad(), loaded.GetUniformLoad(), 1.0e-8);
      }

      // Version 1.0 of the example tool saved no data
      TEST_METHOD(File_Version1_DefaultBeam)
      {
         auto beam = CreateBeam(50.0, 1.0);
         Load("<?xml version=\"1.0\"?>\n<ExampleTool version=\"1.0\"></ExampleTool>", beam);
         Assert::IsTrue(beam == CSimpleBeam());
      }

      TEST_METHOD(File_Rejected_SaysWhyAndBeamDoesNotChange)
      {
         using Reason = XStructuredLoad::Reason;
         const auto file = Save(CreateBeam(20.0, 12000.0));

         auto check = [](const std::string& damaged, Reason reason, const std::_tstring& property)
         {
            const auto before = CreateBeam(7.0, 8.0);
            auto beam = before;
            auto e = ExpectThrow<XStructuredLoad>([&] { Load(damaged, beam); });
            Assert::IsTrue(e.GetReasonCode() == reason);
            if (!property.empty())
            {
               const auto* pProperty = e.FindContextValue(_T("property"));
               Assert::IsNotNull(pProperty);
               Assert::IsTrue(*pProperty == property);
            }
            Assert::IsTrue(beam == before);
         };

         check(Replace(file, "version=\"2", "version=\"3"), Reason::BadVersion, _T(""));
         check(Replace(Replace(file, "<UniformLoad>", "<Load>"), "</UniformLoad>", "</Load>"), Reason::MissingProperty, _T("UniformLoad"));
         check(Replace(file, "<SpanLength>", "<SpanLength>-"), Reason::BadValue, _T("SpanLength"));
         check(Replace(file, "<SpanLength>", "<SpanLength>abc"), Reason::BadValue, _T("SpanLength"));
         check(Replace(file, "<UniformLoad>", "<UniformLoad>-"), Reason::BadValue, _T("UniformLoad"));
      }

      // The reader skips items it doesn't know at the end of a unit
      TEST_METHOD(File_UnknownItemAtEnd_Ignored)
      {
         const auto beam = CreateBeam(20.0, 12000.0);
         CSimpleBeam loaded;
         Load(Replace(Save(beam), "</UniformLoad>", "</UniformLoad><Extra>1</Extra>"), loaded);
         Assert::IsTrue(loaded == beam);
      }

      // Damages the file in many ways. Every damaged file must load or be rejected; nothing else may happen.
      TEST_METHOD(File_Damaged_LoadsOrIsRejected)
      {
         auto result = WBFL::System::CheckLoadRobustness(Save(CreateBeam(20.0, 12000.0)), 1, 500, [](IStream* pStream)
         {
            CSimpleBeam beam;
            LoadStream(pStream, beam);
            Assert::IsTrue(CSimpleBeam::IsValidSpanLength(beam.GetSpanLength()));
            Assert::IsTrue(CSimpleBeam::IsValidUniformLoad(beam.GetUniformLoad()));
         });
         for (const auto& failure : result.Failures)
            Logger::WriteMessage(failure.c_str());
         Assert::IsTrue(result.Failures.empty());
         Assert::IsTrue(0 < result.Loaded);
         Assert::IsTrue(0 < result.Rejected);
      }
   };
}
