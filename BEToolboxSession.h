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

/// \file BEToolboxSession.h
/// The part of a tool that doesn't need a window: its data, its files, the check of its input and its reports. A tool's document uses
/// one, and so does the command line (BEToolboxCommand.h), so both do the same.

#include "BEToolboxLib.h"
#include <EAF\EAFTypes.h>
#include <Reporter\Report.h>
#include <ReportManager\ReportBuilderManager.h>
#include <ReportManager\TitlePageBuilder.h>
#include <System\Exception.h>
#include <System\IStructuredLoad.h>
#include <System\IStructuredSave.h>
#include <Units\IndirectMeasure.h>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#pragma warning(push)
#pragma warning(disable:4251 4275) // std members and the template base class of exported classes

/// Reasons for XToolFile
enum class XToolFileReason
{
   NotFound,    ///< The file doesn't exist; context: file
   CantOpen,    ///< The file can't be opened; context: file
   WrongFormat, ///< The file isn't XML. It may be from an old version of the tool; context: file
   MissingData  ///< A file that is installed with the tool is missing or can't be read; context: file
};

/// A file of a tool can't be used. Errors inside a file are WBFL::System::XStructuredLoad.
class BETCLASS XToolFile : public WBFL::System::XBaseT<XToolFile, XToolFileReason>
{
public:
   using Reason = XToolFileReason;
   using XBaseT::XBaseT;

   std::_tstring GetReasonText() const override;
};

#define THROW_TOOLFILE(reason, ...) WBFL_THROW(XToolFile, reason, __VA_ARGS__)

/// The data and reports of a tool. Most tools derive from CModelSession, which is below.
///
/// The constructor of a tool's session adds its reports, with AddReport. The chapter builders get a reference to the session and take
/// the data and the display units from it. They must not use the document or the application: there may not be one.
class BETCLASS CToolSession
{
public:
   CToolSession();
   virtual ~CToolSession();
   CToolSession(const CToolSession&) = delete;
   CToolSession& operator=(const CToolSession&) = delete;

   /// Starts with the data of a new document. Throws XToolFile if the tool isn't installed right.
   virtual void New() = 0;

   /// Opens a file, and uses the display units in it. Throws XToolFile or WBFL::System::XStructuredLoad if it can't be used; the data is
   /// then what it was.
   void Open(const std::filesystem::path& file);

   /// Writes a file. Throws WBFL::System::XStructuredSave.
   void Save(const std::filesystem::path& file) const;

   /// Returns, for the user, what is wrong with the input. Empty if the results can be computed.
   virtual std::vector<std::_tstring> Check() const = 0;

   /// \name Files
   /// Most tools save their data as units and properties, in the format of WBFL::System::IStructuredSave. They override Load and Save. A tool with
   /// another format overrides HasOwnFormat, ReadFile and WriteFile. The data must not change if a file isn't right.
   /// @{

   /// Reads the data. Returns the display units if they are in the file.
   virtual std::optional<WBFL::EAF::UnitMode> Load(WBFL::System::IStructuredLoad* pLoad);
   virtual void Save(WBFL::System::IStructuredSave* pSave) const;

   virtual bool HasOwnFormat() const { return false; }
   virtual std::optional<WBFL::EAF::UnitMode> ReadFile(const std::filesystem::path& file);
   virtual void WriteFile(const std::filesystem::path& file) const;
   /// @}

   /// \name Display units
   /// They are the session's own, unless a source is set. A document uses those of the application.
   /// @{
   WBFL::EAF::UnitMode GetUnitMode() const;
   const WBFL::Units::IndirectMeasure& GetDisplayUnits() const;
   void SetUnitMode(WBFL::EAF::UnitMode unitMode) { m_UnitMode = unitMode; }
   void SetUnitModeSource(std::function<WBFL::EAF::UnitMode()> source) { m_UnitModeSource = std::move(source); }
   /// @}

   const std::shared_ptr<WBFL::ReportMgr::ReportBuilderManager>& GetReportManager() const { return m_pReportManager; }

   /// Creates a report with all of its chapters. The name must be one that GetReportManager()->GetReportNames() has.
   std::shared_ptr<WBFL::Reporter::Report> CreateReport(const std::_tstring& name) const;

protected:
   /// Adds a report. Its title page can be nullptr.
   std::shared_ptr<WBFL::ReportMgr::ReportBuilder> AddReport(const std::_tstring& name, std::shared_ptr<WBFL::ReportMgr::TitlePageBuilder> pTitlePage, const std::vector<std::shared_ptr<WBFL::ReportMgr::ChapterBuilder>>& chapters);

private:
   std::shared_ptr<WBFL::ReportMgr::ReportBuilderManager> m_pReportManager;
   WBFL::EAF::UnitMode m_UnitMode = WBFL::EAF::UnitMode::US;
   std::function<WBFL::EAF::UnitMode()> m_UnitModeSource;
};

/// A session with its data in one object, whose default constructor makes the data of a new document
template <class Model>
class CModelSession : public CToolSession
{
public:
   void New() override { m_Model = Model(); }

   const Model& GetModel() const { return m_Model; }
   void SetModel(const Model& model) { m_Model = model; }

protected:
   Model m_Model;
};

/// The title page of BEToolbox's reports. It is only printed.
class BETCLASS CToolTitlePageBuilder : public WBFL::ReportMgr::TitlePageBuilder
{
public:
   /// \param title The name in large type. It gets a trademark sign.
   /// \param subtitle What the report is
   /// \param image The name of a picture in the folder Images, or empty
   CToolTitlePageBuilder(std::_tstring title, std::_tstring subtitle, std::_tstring image = std::_tstring());

   WBFL::Reporter::Chapter* Build(const std::shared_ptr<const WBFL::ReportMgr::ReportSpecification>& pRptSpec) const override;
   std::unique_ptr<WBFL::ReportMgr::TitlePageBuilder> Clone() const override;

private:
   std::_tstring m_Title;
   std::_tstring m_Subtitle;
   std::_tstring m_Image;
};

#pragma warning(pop)
