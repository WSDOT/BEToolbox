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
#include <afxwin.h>
#include <CppUnitTest.h>
#include "ToolLoader.h"
#include <EAF\ComponentManager.h>
#include <Reporter\HtmlReportVisitor.h>
#include <Reporter\ReportImages.h>
#include <Reporter\Reporter.h>
#include <System\ExpectThrow.h>
#include <System\XStructuredLoad.h>
#include <initguid.h>
#include <BEToolboxCLSID.h>
#include <algorithm>
#include <format>
#include <fstream>
#include <iterator>
#include <sstream>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using WBFL::EAF::ComponentManager;
using WBFL::EAF::UnitMode;
using WBFL::System::ExpectThrow;

namespace BEToolboxCmdUnitTests
{
   struct ToolInfo { const TCHAR* Name; CLSID Id; };
   const std::vector<ToolInfo> AllTools
   {
      { _T("BoxGdr"), CLSID_BoxGdrTool }, { _T("GenComp"), CLSID_GenCompTool }, { _T("GirComp"), CLSID_GirCompTool }, { _T("UltCol"), CLSID_UltColTool },
      { _T("Curvel"), CLSID_CurvelTool }, { _T("PGStable"), CLSID_PGStableTool }, { _T("Spectra"), CLSID_SpectraTool }, { _T("BrgCalc"), CLSID_BearingTool }
   };

   TEST_CLASS(CommandTests)
   {
      std::filesystem::path m_Folder; // for the files of a test, and a manifest
      std::wstring m_Output, m_Errors;

      static std::filesystem::path GetProgramFolder()
      {
         wchar_t module[MAX_PATH];
         ::GetModuleFileNameW(::GetModuleHandleW(L"BEToolbox.dll"), module, MAX_PATH);
         return std::filesystem::path(module).parent_path();
      }

      LoadedTools Load() const { return LoadTools({ m_Folder, GetProgramFolder() }); }

      ToolExitCode Run(const std::vector<std::wstring>& arguments)
      {
         std::wostringstream output, errors;
         const auto code = RunBEToolboxCommand(arguments, output, errors, [&] { return Load(); });
         m_Output = output.str();
         m_Errors = errors.str();
         return code;
      }

      static void AreEqual(ToolExitCode expected, ToolExitCode actual, const std::wstring& message = L"") { Assert::AreEqual(static_cast<int>(expected), static_cast<int>(actual), message.c_str()); }
      static void Contains(const std::wstring& text, const std::wstring& part) { Assert::IsTrue(text.find(part) != std::wstring::npos, (L"\"" + part + L"\" isn't in: " + text).c_str()); }

      static std::shared_ptr<IHeadlessTool> Find(const LoadedTools& tools, const std::wstring& name)
      {
         for (const auto& tool : tools)
            if (tool.Tool && tool.Tool->GetDescription().Name == name) return tool.Tool;
         Assert::Fail((name + L" isn't a tool that can be used without its windows").c_str());
      }

      /// Writes a file with the input of a new document, or changes it first
      std::wstring MakeFile(const std::wstring& name, UnitMode units = UnitMode::US) const
      {
         const auto tools = Load();
         const auto tool = Find(tools, name);
         auto session = tool->CreateSession();
         session->New();
         session->SetUnitMode(units);
         const auto file = m_Folder / (L"a" + tool->GetDescription().Extension);
         session->Save(file);
         return file.wstring();
      }

      static std::string ReadFile(const std::filesystem::path& file)
      {
         std::ifstream stream(file, std::ios::binary);
         return std::string((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
      }

      static bool IsNewInputAllRight(const std::wstring& name) { return name != L"GenComp"; } // it starts with a section without points

   public:
      TEST_CLASS_INITIALIZE(UseBridgeLinksImages)
      {
         // the program finds them in its own folder. Here the program is Visual Studio's.
         WBFL::Reporter::ReportImages::SetImagePath((GetProgramFolder() / L"..\\..\\..\\Images").lexically_normal().c_str());
      }

      TEST_METHOD_INITIALIZE(MakeFolder)
      {
         static int count = 0;
         m_Folder = std::filesystem::temp_directory_path() / std::format(L"BEToolboxCmd{}_{}", ::GetCurrentProcessId(), count++);
         std::filesystem::create_directories(m_Folder);

         auto& manager = ComponentManager::GetInstance();
         manager.Reset();
         for (const auto& tool : AllTools)
            manager.RegisterComponent(tool.Name, tool.Id, _T("BEToolbox.dll"), CATID_BEToolboxTool);
         manager.Save((m_Folder / L"Test.Manifest.BEToolbox").wstring());
         manager.Reset();
      }

      TEST_METHOD_CLEANUP(DeleteFolder)
      {
         UnloadTools();
         std::error_code error;
         std::filesystem::remove_all(m_Folder, error);
      }

      TEST_METHOD(EveryTool_WorksWithoutWindows)
      {
         const auto tools = Load();
         for (const auto& tool : AllTools)
         {
            const auto description = Find(tools, tool.Name)->GetDescription();
            Assert::IsFalse(description.Summary.empty());
            Assert::IsFalse(description.Summary.ends_with(L"."), description.Summary.c_str());
            Assert::IsTrue(description.Extension.starts_with(L"."));
         }
      }

      TEST_METHOD(Tools_ListsThem)
      {
         AreEqual(ToolExitCode::Done, Run({ L"tools" }));
         for (const auto& tool : AllTools) Contains(m_Output, tool.Name);
         Assert::AreEqual(std::wstring(), m_Errors);

         AreEqual(ToolExitCode::Done, Run({ L"--version" }));
         Contains(m_Output, L"BEToolboxCmd ");
         Contains(m_Output, L"UltCol");
      }

      TEST_METHOD(Help)
      {
         for (const auto& arguments : std::vector<std::vector<std::wstring>>{ { L"--help" }, { L"-h" }, { L"/?" }, { L"help" } })
         {
            AreEqual(ToolExitCode::Done, Run(arguments));
            Contains(m_Output, L"Usage: BEToolboxCmd <command> [options]");
         }
         AreEqual(ToolExitCode::Done, Run({ L"help", L"report" }));
         Contains(m_Output, L"--out");
         const auto help = m_Output;
         AreEqual(ToolExitCode::Done, Run({ L"report", L"--help" }));
         Assert::AreEqual(help, m_Output);

         AreEqual(ToolExitCode::Done, Run({ L"help", L"ultcol" }));
         Contains(m_Output, L"UltCol: Find the capacity of circular columns.");
         Contains(m_Output, L"Files:    .UltCol");
         Contains(m_Output, L"Reports:  UltCol");
         AreEqual(ToolExitCode::Done, Run({ L"help", L"PGStable" }));
         Contains(m_Output, L"Hauling, Lifting, OneEndSeated");
      }

      TEST_METHOD(BadCommands)
      {
         const auto check = [&](const std::vector<std::wstring>& arguments, const std::wstring& message)
         {
            AreEqual(ToolExitCode::BadCommand, Run(arguments), message);
            Contains(m_Errors, message);
            Contains(m_Errors, L"See \"BEToolboxCmd ");
            Assert::AreEqual(std::wstring(), m_Output);
         };
         check({ L"walk" }, L"\"walk\" isn't a command.");
         check({ L"check" }, L"The file is missing.");
         check({ L"check", L"a.UltCol", L"b.UltCol" }, L"There is more than one file: \"b.UltCol\".");
         check({ L"check", L"a.UltCol", L"--out", L"a.pdf" }, L"\"--out\" isn't an option of check.");
         check({ L"check", L"a.txt" }, L"Use --tool.");
         check({ L"check", L"a.txt", L"--tool", L"hammer" }, L"\"hammer\" isn't a tool.");
         check({ L"report", L"a.UltCol" }, L"report needs --out.");
         check({ L"report", L"a.UltCol", L"-o", L"a.doc" }, L"The extension of --out is .pdf, .html or .htm, not \".doc\".");
         check({ L"report", L"a.UltCol", L"-o", L"a.pdf", L"-u", L"cubits" }, L"The units are US or SI, not \"cubits\".");
         check({ L"report", L"a.UltCol", L"-o", L"a.pdf", L"-r", L"news" }, L"\"news\" isn't a report of the tool. Its reports are: UltCol.");
         check({ L"report", L"a.PGStable", L"-o", L"a.pdf" }, L"Use --report with one of these: Hauling, Lifting, OneEndSeated.");
         check({ L"help", L"hammer" }, L"\"hammer\" isn't a tool.");
         check({ L"tools", L"all" }, L"tools can't have \"all\".");

         AreEqual(ToolExitCode::BadCommand, Run({}));
         Contains(m_Errors, L"Usage:");
      }

      TEST_METHOD(ToolThatNeedsWindows)
      {
         const auto load = [] { return LoadedTools{ { L"Old", nullptr, L"1.0.0.0" } }; };
         std::wostringstream output, errors;
         AreEqual(ToolExitCode::Done, RunBEToolboxCommand({ L"tools" }, output, errors, load));
         Contains(output.str(), L"Only in BridgeLink");
         AreEqual(ToolExitCode::BadCommand, RunBEToolboxCommand({ L"check", L"a.old", L"-t", L"old" }, output, errors, load));
         Contains(errors.str(), L"Old can only be used in BridgeLink.");
      }

      TEST_METHOD(Fault_IsNotShown)
      {
         std::wostringstream output, errors;
         AreEqual(ToolExitCode::ProgramError, RunBEToolboxCommand({ L"tools" }, output, errors, []() -> LoadedTools { throw std::runtime_error("secret"); }));
         Assert::AreEqual(std::wstring(L"An internal error occurred.\n"), errors.str());
      }

      TEST_METHOD(Check_EveryTool)
      {
         for (const auto& tool : AllTools)
         {
            const bool bGood = IsNewInputAllRight(tool.Name);
            const auto code = Run({ L"check", MakeFile(tool.Name) });
            AreEqual(bGood ? ToolExitCode::Done : ToolExitCode::InputErrors, code, std::wstring(tool.Name) + L": " + m_Output + m_Errors);
            Assert::AreEqual(bGood, m_Output == L"The input is all right.\n", m_Output.c_str());
            Assert::AreEqual(std::wstring(), m_Errors);
         }
      }

      TEST_METHOD(Files_ThatCantBeUsed)
      {
         const auto file = (m_Folder / L"b.UltCol").wstring();
         AreEqual(ToolExitCode::Failed, Run({ L"check", file }));
         Assert::AreEqual(L"An error occurred while opening " + file + L" (the file was not found)\n", m_Errors);

         std::ofstream(file) << "36 2 60\n";
         AreEqual(ToolExitCode::Failed, Run({ L"check", file }));
         Contains(m_Errors, L"isn't a file of this tool, or it is in an old format");

         // XML that isn't right, and a file of another tool
         std::ofstream(file) << "<?xml version=\"1.0\"?><BEToolbox version=\"1.0\"></BEToolbox>";
         AreEqual(ToolExitCode::Failed, Run({ L"check", file }));
         Contains(m_Errors, L"(the file is not in the expected format)");
         for (const auto& tool : AllTools)
         {
            const std::wstring other = std::wstring(tool.Name) == L"UltCol" ? L"BoxGdr" : L"UltCol";
            AreEqual(ToolExitCode::Failed, Run({ L"check", MakeFile(other), L"--tool", tool.Name }), tool.Name);
            Contains(m_Errors, L"(the file is not in the expected format)");
         }

         std::ofstream(file) << "<?xml version=\"1.0\"?><BEToolbox version=\"99.0\"></BEToolbox>";
         AreEqual(ToolExitCode::Failed, Run({ L"check", file }));
         Contains(m_Errors, L"(the file was saved by a newer version of the application)");
      }

      TEST_METHOD(Open_KeepsTheDataIfTheFileIsntRight)
      {
         const auto tools = Load();
         const auto good = MakeFile(L"UltCol", UnitMode::SI), bad = (m_Folder / L"bad.UltCol").wstring();
         std::ofstream(bad) << "<?xml version=\"1.0\"?><BEToolbox version=\"1.0\"></BEToolbox>";

         auto session = Find(tools, L"UltCol")->CreateSession();
         session->New();
         session->Open(good);
         Assert::IsTrue(session->GetUnitMode() == UnitMode::SI);
         ExpectThrow<WBFL::System::XStructuredLoad>([&] { session->Open(bad); });
         Assert::IsTrue(ExpectThrow<XToolFile>([&] { session->Open(m_Folder / L"none.UltCol"); }).GetReasonCode() == XToolFile::Reason::NotFound);
         Assert::IsTrue(ExpectThrow<XToolFile>([&] { session->Open(m_Folder); }).GetReasonCode() == XToolFile::Reason::CantOpen);
         Assert::IsTrue(session->GetUnitMode() == UnitMode::SI);
         session->Save(m_Folder / L"again.UltCol");
         Assert::AreEqual(ReadFile(good), ReadFile(m_Folder / L"again.UltCol"));
      }

      TEST_METHOD(ReportAsHtml_EveryTool)
      {
         for (const auto& tool : AllTools)
         {
            const auto file = MakeFile(tool.Name);
            const auto report = m_Folder / (std::wstring(tool.Name) + L".html");
            std::vector<std::wstring> arguments{ L"report", file, L"--out", report.wstring() };
            if (std::wstring(tool.Name) == L"PGStable") arguments.insert(arguments.end(), { L"--report", L"lifting" });

            const bool bGood = IsNewInputAllRight(tool.Name);
            const auto code = Run(arguments);
            AreEqual(bGood ? ToolExitCode::Done : ToolExitCode::InputErrors, code, std::wstring(tool.Name) + L": " + m_Errors);
            Assert::AreEqual(bGood, m_Errors.empty());
            Assert::IsTrue(ReadFile(report).find("WSDOT, All Rights Reserved") != std::string::npos, tool.Name);
         }

         // the images are in the file, those that are made for the report and those that are installed
         for (const auto& tool : AllTools)
         {
            const auto html = ReadFile(m_Folder / (std::wstring(tool.Name) + L".html"));
            for (auto pos = html.find("<img "); pos != std::string::npos; pos = html.find("<img ", pos + 1))
            {
               const auto source = html.find("src=\"", pos);
               Assert::IsTrue(html.compare(source + 5, 5, "data:") == 0, tool.Name);
            }
         }
         Assert::IsTrue(ReadFile(m_Folder / L"GirComp.html").find("data:image/png;base64,") != std::string::npos);
         for (const char* text : { "For steel", "For concrete", "t-slab", "t-steel", "Computing Stresses" }) // the report says which properties are for which material
            Assert::IsTrue(ReadFile(m_Folder / L"GirComp.html").find(text) != std::string::npos);
         Assert::IsTrue(ReadFile(m_Folder / L"UltCol.html").find("data:image/png;base64,") != std::string::npos);
         Assert::IsTrue(ReadFile(m_Folder / L"Spectra.html").find("data:image/png;base64,") != std::string::npos);
      }

      TEST_METHOD(Report_HasTheUnits)
      {
         const auto get = [&](const std::vector<std::wstring>& options)
         {
            std::vector<std::wstring> arguments{ L"report", m_Folder / L"a.UltCol", L"-o", m_Folder / L"a.htm" };
            arguments.insert(arguments.end(), options.begin(), options.end());
            AreEqual(ToolExitCode::Done, Run(arguments), m_Errors);
            return ReadFile(m_Folder / L"a.htm");
         };
         const auto isSI = [](const std::string& html) { return html.find("kN-m") != std::string::npos; };

         MakeFile(L"UltCol", UnitMode::SI);
         Assert::IsTrue(isSI(get({})));
         Assert::IsFalse(isSI(get({ L"--units", L"US" })));
         MakeFile(L"UltCol", UnitMode::US);
         Assert::IsFalse(isSI(get({})));
         Assert::IsTrue(isSI(get({ L"--units=si" })));
      }

      TEST_METHOD(ReportAsPdf)
      {
         const auto file = MakeFile(L"BrgCalc"), report = (m_Folder / L"a.pdf").wstring();
         const auto code = Run({ L"report", file, L"--out", report });
         if (code == ToolExitCode::Failed && m_Errors.find(L"MathJax") != std::wstring::npos)
         {
            Logger::WriteMessage(L"Not tested: there is no internet connection\n");
            return;
         }
         AreEqual(ToolExitCode::Done, code, m_Errors);
         Assert::IsTrue(ReadFile(report).starts_with("%PDF-"));
      }

      TEST_METHOD(Report_CantBeWritten)
      {
         const auto file = MakeFile(L"UltCol");
         AreEqual(ToolExitCode::Failed, Run({ L"report", file, L"-o", (m_Folder / L"none" / L"a.html").wstring() }));
         Contains(m_Errors, L"can't be written. It may be open in another program");
      }

      TEST_METHOD(ReportFileErrors_HaveAText)
      {
         using Reason = WBFL::ReportMgr::XReportFile::Reason;
         std::vector<std::wstring> texts;
         for (const auto reason : { Reason::CantWrite, Reason::NoBrowser, Reason::BrowserFailed, Reason::EquationsNotShown, Reason::TimedOut })
         {
            const auto error = RunToolRequest(L"test", L"a.pdf", [&] { throw WBFL::ReportMgr::XReportFile(reason, _T(__FILE__), __LINE__); });
            Assert::IsTrue(error.has_value());
            Assert::IsTrue(std::find(texts.begin(), texts.end(), error->UserMessage) == texts.end());
            texts.push_back(error->UserMessage);
         }
      }
   };
}
