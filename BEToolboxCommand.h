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

#pragma once

/// \file BEToolboxCommand.h
/// Using the tools without their windows: the interface for a tool, the errors of what is asked of it, and the command line of
/// BEToolboxCmd.exe. The command line is here, and not in the program, so the unit tests can run it.

#include "BEToolboxLib.h"
#include "BEToolboxSession.h"
#include <ReportManager\ReportFile.h>
#include <functional>
#include <iosfwd>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/// What a tool tells about itself, for the command line and its help
struct ToolDescription
{
   std::wstring Name;      ///< The name users type. Without spaces.
   std::wstring Summary;   ///< What the tool does: one line, without a period
   std::wstring Details;   ///< What else users need to know. Can be empty. The lines end with a line feed.
   std::wstring Extension; ///< The extension of the tool's files, with the dot
};

inline namespace HeadlessToolV1
{
   /// A tool that can be used without its windows. The object with IBEToolboxTool also has this interface. It is optional: a tool without it
   /// can only be used in BridgeLink, and the command line says so.
   ///
   /// The version is in the interface's full name, so a tool that was built for another version isn't used by mistake.
   class IHeadlessTool
   {
   public:
      virtual ~IHeadlessTool() = default;
      virtual ToolDescription GetDescription() const = 0;
      virtual std::unique_ptr<CToolSession> CreateSession() const = 0;
   };
}

/// Why something that was asked of a tool wasn't done
struct ToolRequestError
{
   std::_tstring UserMessage; ///< for the user
   std::_tstring Details;     ///< for the developer. They are in the log too.
};

/// Runs a request, such as opening a file, and turns the errors that users can do something about into text. They are logged as
/// warnings. This is the one place where that is done for tools without windows. Anything else that is thrown is a fault in the program and isn't caught.
/// \param operation What is done, for the log
/// \param file The file that is worked on, for the messages
/// \param request Does the work
/// \return nothing if the request was done
std::optional<ToolRequestError> BETFUNC RunToolRequest(const std::_tstring& operation, const std::filesystem::path& file, const std::function<void()>& request);

/// Returns the text users see if a report can't be written
std::_tstring BETFUNC GetReportFileErrorMessage(const WBFL::ReportMgr::XReportFile& e);

/// A tool for the command line
struct LoadedTool
{
   std::wstring Name;                    ///< its name in BridgeLink
   std::shared_ptr<IHeadlessTool> Tool;  ///< nullptr if it can only be used in BridgeLink
   std::wstring Version;                 ///< of its DLL
};

using LoadedTools = std::vector<LoadedTool>;

/// What BEToolboxCmd.exe returns
enum class ToolExitCode
{
   Done = 0,         ///< The command was done, and nothing is wrong with the input
   InputErrors = 1,  ///< The results can't be computed with the input in the file. A report was written, and tells why.
   Failed = 2,       ///< A file can't be read or written
   BadCommand = 3,   ///< The command line isn't right. Nothing was done.
   ProgramError = 4  ///< A fault in the program
};

/// Runs a command. Never throws.
/// \param arguments The command line without the program's name
/// \param output Gets the results
/// \param errors Gets the text of what went wrong
/// \param loadTools Returns the tools. It is called only if the command uses them.
ToolExitCode BETFUNC RunBEToolboxCommand(const std::vector<std::wstring>& arguments, std::wostream& output, std::wostream& errors, const std::function<LoadedTools()>& loadTools) noexcept;
