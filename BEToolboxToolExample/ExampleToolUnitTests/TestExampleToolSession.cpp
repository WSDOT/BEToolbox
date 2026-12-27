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

// The tool without its windows

#include <afxwin.h>
#include <CppUnitTest.h>
#include "ExampleTool/ExampleToolSession.h"
#include <ReportManager\ReportFile.h>
#include <System\ExpectThrow.h>
#include <System\XStructuredLoad.h>
#include <format>
#include <fstream>
#include <iterator>

#pragma comment(lib, "BEToolbox.lib")

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using WBFL::System::ExpectThrow;

namespace ExampleToolUnitTests
{
   TEST_CLASS(TestExampleToolSession)
   {
      std::filesystem::path m_Folder;

      static CSimpleBeam CreateBeam()
      {
         CSimpleBeam beam;
         beam.SetSpanLength(20.0);
         beam.SetUniformLoad(12000.0);
         return beam;
      }

      std::string GetReport(const CExampleToolSession& session) const
      {
         const auto file = m_Folder / L"a.html";
         WBFL::ReportMgr::SaveReportAsHtml(*session.CreateReport(_T("Example Tool")), file);
         std::ifstream stream(file, std::ios::binary);
         return std::string((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
      }

   public:
      TEST_METHOD_INITIALIZE(MakeFolder)
      {
         m_Folder = std::filesystem::temp_directory_path() / std::format(L"ExampleTool{}", ::GetCurrentProcessId());
         std::filesystem::create_directories(m_Folder);
      }

      TEST_METHOD_CLEANUP(DeleteFolder)
      {
         std::error_code error;
         std::filesystem::remove_all(m_Folder, error);
      }

      TEST_METHOD(File_SaveAndOpen)
      {
         CExampleToolSession session;
         session.New();
         Assert::IsTrue(session.GetModel() == CSimpleBeam());
         session.SetModel(CreateBeam());
         session.Save(m_Folder / L"a.bet");

         CExampleToolSession opened;
         opened.New();
         opened.Open(m_Folder / L"a.bet");
         Assert::IsTrue(opened.GetModel() == CreateBeam());
         Assert::IsTrue(opened.Check().empty());
      }

      TEST_METHOD(File_ThatIsNotRight_KeepsTheBeam)
      {
         std::ofstream(m_Folder / L"bad.bet") << "<?xml version=\"1.0\"?><BEToolbox version=\"1.0\"></BEToolbox>";
         CExampleToolSession session;
         session.SetModel(CreateBeam());
         ExpectThrow<WBFL::System::XStructuredLoad>([&] { session.Open(m_Folder / L"bad.bet"); });
         Assert::IsTrue(session.GetModel() == CreateBeam());
      }

      TEST_METHOD(Report_HasTheResultsInTheUnits)
      {
         CExampleToolSession session;
         session.SetModel(CreateBeam());
         session.SetUnitMode(WBFL::EAF::UnitMode::SI);
         const auto report = GetReport(session);
         Assert::IsTrue(report.find("600.00") != std::string::npos); // kN-m, calculated by hand in TestSimpleBeam.cpp
         Assert::IsTrue(report.find("kN") != std::string::npos);

         session.SetUnitMode(WBFL::EAF::UnitMode::US);
         Assert::IsTrue(GetReport(session).find("kip") != std::string::npos);
      }
   };
}
