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

#include "stdafx.h"
#include "BEToolboxCommand.h"
#include <EAF\EAFDocument.h>
#include <System\Checks.h>
#include <System\CommandLine.h>
#include <System\Logger.h>
#include <System\XStructuredLoad.h>
#include <System\XStructuredSave.h>
#include <WBFLVersion.h>
#include <algorithm>
#include <format>
#include <ostream>

using WBFL::System::BadCommandLine;
using WBFL::System::Command;
using WBFL::System::CommandLine;
using WBFL::System::CommandOption;

namespace
{
   std::_tstring GetMessage(const XToolFile& e, const std::filesystem::path& file)
   {
      using Reason = XToolFile::Reason;
      using Error = CEAFDocument::PersistenceError;
      auto cantOpen = [&](Error error) { return std::format(_T("An error occurred while opening {} ({})"), file.wstring(), CEAFDocument::GetPersistenceErrorText(error)); };
      switch (e.GetReasonCode())
      {
      case Reason::NotFound:    return cantOpen(Error::FileNotFound);
      case Reason::CantOpen:    return cantOpen(Error::CantOpen);
      case Reason::WrongFormat: return std::format(_T("{} isn't a file of this tool, or it is in an old format that is not supported."), file.wstring());
      case Reason::MissingData: return _T("A file that is installed with BridgeLink is missing or can't be read, so this tool can't be used. The log has its name. Repair the installation of BridgeLink.");
      }
      CHECK(false); // a reason without a text
      return cantOpen(Error::Unknown);
   }

   template <class Exception>
   ToolRequestError LogRejection(const TCHAR* category, const Exception& e, const std::_tstring& message)
   {
      WBFL::System::Logger::Exception(category, e, WBFL::System::LogSeverity::Warning);
      return ToolRequestError{ message, e.GetErrorMessage() };
   }

   const CommandLine& GetCommands()
   {
      static const CommandOption tool{ L"--tool", L"-t" }, units{ L"--units", L"-u" }, out{ L"--out", L"-o" }, report{ L"--report", L"-r" };
      static const std::wstring toolHelp = L"  -t, --tool <tool>       The tool for the file. Without it, the extension of the file tells.\n";
      static const CommandLine line(L"BEToolboxCmd", L"Works with the files of BEToolbox's tools.",
      {
         { L"check", L"<file> [--tool <tool>]", L"Tell if the results can be computed with the input in a file", toolHelp, { tool } },
         { L"report", L"<file> --out <HTML or PDF file> [--report <name>] [--units US|SI] [--tool <tool>]", L"Write a report",
           L"  -o, --out <file>        The file to write: .pdf, .html or .htm.\n"
           L"  -r, --report <name>     The report, for a tool that has more than one.\n"
           L"                          \"BEToolboxCmd help <tool>\" lists them.\n"
           L"  -u, --units US|SI       The units of the report. Without it, those saved in the file,\n"
           L"                          or US if the file has none.\n" + toolHelp, { out, report, units, tool } },
         { L"tools", L"", L"List the tools, their files and their versions" },
         { L"help", L"[<command> | <tool>]", L"Show help for a command or a tool" }
      },
         L"\nOptions:\n"
         L"  -h, --help          Show this help. After a command: help for that command.\n"
         L"  --version           Show the version of the program and the tools.\n"
         L"\n"
         L"Exit codes:\n"
         L"  0  The command was done\n"
         L"  1  The results can't be computed with the input in the file\n"
         L"  2  A file can't be read or written\n"
         L"  3  The command isn't right\n"
         L"  4  A fault in the program\n");
      return line;
   }

   bool IsSame(const std::wstring& a, const std::wstring& b) { return CommandLine::IsSame(a, b); }

   const LoadedTool* FindTool(const LoadedTools& tools, const std::wstring& name)
   {
      const auto found = std::find_if(tools.begin(), tools.end(), [&](const auto& tool) { return IsSame(name, tool.Name) || (tool.Tool && IsSame(name, tool.Tool->GetDescription().Name)); });
      return found == tools.end() ? nullptr : &*found;
   }

   std::wstring DescribeTools(const LoadedTools& tools)
   {
      if (tools.empty()) return L"There are no tools.\n";

      std::wstring text;
      for (const auto& tool : tools)
      {
         if (!tool.Tool)
         {
            text += std::format(L"  {:<12}{:<14}{:<12}Only in BridgeLink\n", tool.Name, L"", tool.Version);
            continue;
         }
         const auto description = tool.Tool->GetDescription();
         text += std::format(L"  {:<12}{:<14}{:<12}{}\n", description.Name, description.Extension, tool.Version, description.Summary);
      }
      return text;
   }

   std::wstring Join(const std::vector<std::_tstring>& names)
   {
      std::wstring text;
      for (const auto& name : names) text += (text.empty() ? L"" : L", ") + name;
      return text;
   }

   BadCommandLine NotATool(const LoadedTools& tools, const std::wstring& name, const std::wstring& command)
   {
      return BadCommandLine{ std::format(L"\"{}\" isn't a tool. The tools are:\n{}", name, DescribeTools(tools)), command };
   }

   std::wstring GetHelp(const LoadedTool& tool)
   {
      if (!tool.Tool) return std::format(L"{} can only be used in BridgeLink.\n", tool.Name);

      const auto description = tool.Tool->GetDescription();
      const auto names = tool.Tool->CreateSession()->GetReportManager()->GetReportNames();
      auto text = std::format(L"{}: {}.\n\nFiles:    {}\nVersion:  {}\nReports:  {}\n", description.Name, description.Summary, description.Extension, tool.Version, names.empty() ? L"none" : Join(names));
      if (!description.Details.empty()) text += L"\n" + description.Details;
      return text;
   }

   /// Returns the tool for a file. Without a name, the file's extension tells.
   std::shared_ptr<IHeadlessTool> ChooseTool(const LoadedTools& tools, const std::wstring& name, const std::filesystem::path& file, const std::wstring& command)
   {
      if (!name.empty())
      {
         const auto* tool = FindTool(tools, name);
         if (!tool) throw NotATool(tools, name, command);
         if (!tool->Tool) throw BadCommandLine{ std::format(L"{} can only be used in BridgeLink.", tool->Name), command };
         return tool->Tool;
      }

      const auto extension = file.extension().wstring();
      for (const auto& tool : tools)
      {
         if (tool.Tool && IsSame(extension, tool.Tool->GetDescription().Extension)) return tool.Tool;
      }
      throw BadCommandLine{ std::format(L"The extension of \"{}\" isn't one of a tool's files. Use --tool. The tools are:\n{}", file.wstring(), DescribeTools(tools)), command };
   }

   std::_tstring ChooseReport(const CToolSession& session, const std::wstring& name, const std::wstring& command)
   {
      const auto names = session.GetReportManager()->GetReportNames();
      if (names.empty()) throw BadCommandLine{ L"The tool doesn't have reports.", command };
      if (name.empty())
      {
         if (names.size() == 1) return names.front();
         throw BadCommandLine{ std::format(L"The tool has more than one report. Use --report with one of these: {}.", Join(names)), command };
      }
      const auto found = std::find_if(names.begin(), names.end(), [&](const auto& n) { return IsSame(name, n); });
      if (found == names.end()) throw BadCommandLine{ std::format(L"\"{}\" isn't a report of the tool. Its reports are: {}.", name, Join(names)), command };
      return *found;
   }

   ToolExitCode Run(const Command& command, const std::vector<std::wstring>& arguments, const std::function<LoadedTools()>& loadTools, std::wostream& output, std::wostream& errors)
   {
      const auto options = GetCommands().Parse(command, arguments);
      if (options.bHelp)
      {
         output << GetCommands().GetUsage(command);
         return ToolExitCode::Done;
      }

      auto bad = [&](const std::wstring& message) { return BadCommandLine{ message, command.Name }; };
      if (options.Values.empty()) throw bad(L"The file is missing.");
      if (1 < options.Values.size()) throw bad(std::format(L"There is more than one file: \"{}\".", options.Values[1]));
      const std::filesystem::path file = options.Values.front();

      const bool bReport = IsSame(command.Name, L"report");
      const std::filesystem::path reportFile = options.Get(L"--out");
      const auto extension = reportFile.extension().wstring();
      const bool bPdf = IsSame(extension, L".pdf");
      std::optional<WBFL::EAF::UnitMode> units;
      if (bReport)
      {
         if (reportFile.empty()) throw bad(L"report needs --out.");
         if (!bPdf && !IsSame(extension, L".html") && !IsSame(extension, L".htm")) throw bad(std::format(L"The extension of --out is .pdf, .html or .htm, not \"{}\".", extension));
         if (options.Has(L"--units"))
         {
            const auto value = options.Get(L"--units");
            if (IsSame(value, L"US")) units = WBFL::EAF::UnitMode::US;
            else if (IsSame(value, L"SI")) units = WBFL::EAF::UnitMode::SI;
            else throw bad(std::format(L"The units are US or SI, not \"{}\".", value));
         }
         std::error_code error;
         if (std::filesystem::equivalent(file, reportFile, error)) throw bad(L"--out is the file that is read.");
      }

      const auto tools = loadTools(); // before the session, so it is there until the session is gone
      const auto session = ChooseTool(tools, options.Get(L"--tool"), file, command.Name)->CreateSession();
      const auto reportName = bReport ? ChooseReport(*session, options.Get(L"--report"), command.Name) : std::_tstring();

      std::vector<std::_tstring> problems;
      auto error = RunToolRequest(std::format(_T("{} {}"), command.Name, file.wstring()), file, [&]
      {
         session->New();
         session->Open(file);
         if (units) session->SetUnitMode(*units);
         problems = session->Check();
      });
      if (!error && bReport)
      {
         error = RunToolRequest(std::format(_T("write {}"), reportFile.wstring()), reportFile, [&]
         {
            const auto report = session->CreateReport(reportName);
            if (bPdf) WBFL::ReportMgr::SaveReportAsPdf(*report, reportFile);
            else WBFL::ReportMgr::SaveReportAsHtml(*report, reportFile);
         });
      }
      if (error)
      {
         errors << error->UserMessage << L"\n";
         return ToolExitCode::Failed;
      }

      // the problems are what check is asked for. For a report they are a warning.
      for (const auto& problem : problems) (bReport ? errors : output) << problem << L"\n";
      if (!bReport && problems.empty()) output << L"The input is all right.\n";
      return problems.empty() ? ToolExitCode::Done : ToolExitCode::InputErrors;
   }
}

std::optional<ToolRequestError> RunToolRequest(const std::_tstring& operation, const std::filesystem::path& file, const std::function<void()>& request)
{
   WBFL::System::LogScope scope(operation);
   try
   {
      request();
      return std::nullopt;
   }
   catch (const XToolFile& e)
   {
      return LogRejection(_T("BEToolbox.File"), e, GetMessage(e, file));
   }
   catch (const WBFL::System::XStructuredLoad& e)
   {
      return LogRejection(_T("BEToolbox.File"), e, std::format(_T("An error occurred while opening {} ({})"), file.wstring(), CEAFDocument::GetPersistenceErrorText(CEAFDocument::GetPersistenceError(e))));
   }
   catch (const WBFL::System::XStructuredSave& e)
   {
      return LogRejection(_T("BEToolbox.File"), e, std::format(_T("An error occurred while saving {} ({})"), file.wstring(), CEAFDocument::GetPersistenceErrorText(CEAFDocument::GetPersistenceError(e))));
   }
   catch (const WBFL::ReportMgr::XReportFile& e)
   {
      return LogRejection(_T("BEToolbox.Report"), e, std::format(_T("{} can't be written. {}"), file.wstring(), GetReportFileErrorMessage(e)));
   }
}

std::_tstring GetReportFileErrorMessage(const WBFL::ReportMgr::XReportFile& e)
{
   using Reason = WBFL::ReportMgr::XReportFile::Reason;
   switch (e.GetReasonCode())
   {
   case Reason::CantWrite:
      return _T("It may be open in another program, the disk may be full, or you may not have permission to write to this location.");
   case Reason::NoBrowser:
      return _T("A PDF file needs the Microsoft Edge WebView2 Runtime, which isn't installed on this computer. Install it from Microsoft's web site, or write an HTML file.");
   case Reason::BrowserFailed:
      return _T("The Microsoft Edge WebView2 Runtime, which makes PDF files, doesn't work on this computer. Repair or update it, or write an HTML file.");
   case Reason::EquationsNotShown:
      return _T("The report has equations. They are drawn with MathJax, which is read from the internet (cdn.jsdelivr.net), and it couldn't be read. Check the internet connection and that a firewall doesn't block that address, or write an HTML file.");
   case Reason::TimedOut:
      return _T("The PDF file wasn't ready in time. The computer or the internet connection may be busy. Try it again, or write an HTML file.");
   }
   CHECK(false); // a reason without a text
   return _T("The log has more information.");
}

ToolExitCode RunBEToolboxCommand(const std::vector<std::wstring>& arguments, std::wostream& output, std::wostream& errors, const std::function<LoadedTools()>& loadTools) noexcept
{
   try
   {
      if (arguments.empty())
      {
         errors << GetCommands().GetUsage();
         return ToolExitCode::BadCommand;
      }

      const auto& name = arguments[0];
      if (CommandLine::IsHelpOption(name))
      {
         output << GetCommands().GetUsage();
         return ToolExitCode::Done;
      }
      if (IsSame(name, L"--version"))
      {
         output << L"BEToolboxCmd " WBFL_VERSION_STRING L"\n\nTools:\n" << DescribeTools(loadTools());
         return ToolExitCode::Done;
      }

      const auto* command = GetCommands().Find(name);
      if (!command) throw BadCommandLine{ std::format(L"\"{}\" isn't a command.", name) };

      const bool bHelp = IsSame(name, L"help");
      if (!bHelp && !IsSame(name, L"tools")) return Run(*command, { arguments.begin() + 1, arguments.end() }, loadTools, output, errors);

      if (2 <= arguments.size() && CommandLine::IsHelpOption(arguments[1])) output << GetCommands().GetUsage(*command);
      else if ((bHelp ? 2u : 1u) < arguments.size()) throw BadCommandLine{ std::format(L"{} can't have \"{}\".", command->Name, arguments.back()), command->Name };
      else if (!bHelp) output << DescribeTools(loadTools());
      else if (arguments.size() == 1) output << GetCommands().GetUsage();
      else if (const auto* topic = GetCommands().Find(arguments[1])) output << GetCommands().GetUsage(*topic);
      else
      {
         const auto tools = loadTools();
         const auto* tool = FindTool(tools, arguments[1]);
         if (!tool) throw NotATool(tools, arguments[1], command->Name);
         output << GetHelp(*tool);
      }
      return ToolExitCode::Done;
   }
   catch (const BadCommandLine& bad)
   {
      errors << GetCommands().GetMessage(bad);
      return ToolExitCode::BadCommand;
   }
   catch (...)
   {
      // a fault in the program: the details are for the log
      WBFL::System::Logger::Exception(_T("BEToolbox.Command"), std::current_exception());
      errors << L"An internal error occurred.\n";
      return ToolExitCode::ProgramError;
   }
}
