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
#include "BEToolboxSession.h"
#include "BEToolboxFile.h"
#include <EAF\EAFApp.h>
#include <MFCTools\VersionInfo.h>
#include <Reporter\Reporter.h>
#include <System\Checks.h>
#include <System\DateTime.h>
#include <System\FileStream.h>
#include <System\StructuredLoadXml.h>
#include <System\StructuredSaveXml.h>
#include <System\XStructuredLoad.h>
#include <System\XStructuredSave.h>
#include <fstream>

using namespace WBFL::Reporter;

namespace
{
   // the unit around everything in a file, as CBEToolboxDoc writes it
   constexpr const TCHAR* RootName = _T("BEToolbox");
   constexpr Float64 RootVersion = 1.0;
}

std::_tstring XToolFile::GetReasonText() const
{
   switch (GetReasonCode())
   {
   case Reason::NotFound:    return _T("The file doesn't exist");
   case Reason::CantOpen:    return _T("The file can't be opened");
   case Reason::WrongFormat: return _T("The file isn't XML");
   case Reason::MissingData: return _T("A file that is installed with the tool can't be read");
   }
   return XBaseT::GetReasonText();
}

CToolSession::CToolSession() : m_pReportManager(WBFL::ReportMgr::ReportBuilderManager::Create())
{
}

CToolSession::~CToolSession() = default;

void CToolSession::Open(const std::filesystem::path& file)
{
   std::error_code error;
   if (!std::filesystem::exists(file, error))
      THROW_TOOLFILE(NotFound, { { _T("file"), file.wstring() } });

   {
      std::ifstream stream(file, std::ios::binary);
      if (std::filesystem::is_directory(file, error) || !stream)
         THROW_TOOLFILE(CantOpen, { { _T("file"), file.wstring() } });
      if (!IsXmlFile(stream))
         THROW_TOOLFILE(WrongFormat, { { _T("file"), file.wstring() } });
   }

   if (const auto unitMode = ReadFile(file))
      m_UnitMode = *unitMode;
}

void CToolSession::Save(const std::filesystem::path& file) const
{
   WriteFile(file);
}

std::optional<WBFL::EAF::UnitMode> CToolSession::Load(WBFL::System::IStructuredLoad*)
{
   PRECONDITION(false); // a tool overrides Load, or HasOwnFormat and ReadFile
   return std::nullopt;
}

void CToolSession::Save(WBFL::System::IStructuredSave*) const
{
   PRECONDITION(false); // a tool overrides Save, or HasOwnFormat and WriteFile
}

std::optional<WBFL::EAF::UnitMode> CToolSession::ReadFile(const std::filesystem::path& file)
{
   WBFL::System::FileStream stream;
   if (!stream.open(file.c_str()))
      THROW_TOOLFILE(CantOpen, { { _T("file"), file.wstring() } });

   WBFL::System::StructuredLoadXml load;
   load.BeginLoad(&stream);
   if (!load.BeginUnit(RootName))
      THROW_LOAD(InvalidFileFormat, (&load));
   if (RootVersion < load.GetVersion())
      THROW_LOAD(BadVersion, (&load));

   // What comes after the tool's data is for the document's plug-ins, so it isn't read here
   return Load(&load);
}

void CToolSession::WriteFile(const std::filesystem::path& file) const
{
   WBFL::System::FileStream stream;
   if (!stream.open(file.c_str(), false))
      throw WBFL::System::XStructuredSave(WBFL::System::XStructuredSave::Reason::BadWrite, _T(__FILE__), __LINE__);

   WBFL::System::StructuredSaveXml save;
   save.BeginSave(&stream);
   save.BeginUnit(RootName, RootVersion);
   Save(&save);
   save.EndUnit();
   save.EndSave();
}

WBFL::EAF::UnitMode CToolSession::GetUnitMode() const
{
   return m_UnitModeSource ? m_UnitModeSource() : m_UnitMode;
}

const WBFL::Units::IndirectMeasure& CToolSession::GetDisplayUnits() const
{
   return WBFL::EAF::GetDisplayUnits(GetUnitMode());
}

std::shared_ptr<WBFL::ReportMgr::ReportBuilder> CToolSession::AddReport(const std::_tstring& name, std::shared_ptr<WBFL::ReportMgr::TitlePageBuilder> pTitlePage, const std::vector<std::shared_ptr<WBFL::ReportMgr::ChapterBuilder>>& chapters)
{
   auto pBuilder = std::make_shared<WBFL::ReportMgr::ReportBuilder>(name.c_str());
   if (pTitlePage)
      pBuilder->SetTitlePageBuilder(pTitlePage);
   for (const auto& pChapter : chapters)
      pBuilder->AddChapterBuilder(pChapter);
   VERIFY(m_pReportManager->AddReportBuilder(pBuilder));
   return pBuilder;
}

std::shared_ptr<Report> CToolSession::CreateReport(const std::_tstring& name) const
{
   const auto pBuilder = m_pReportManager->FindReportBuilder(name);
   PRECONDITION_NOT_NULL(pBuilder);

   // a report can have its own kind of specification
   return pBuilder->CreateReport(pBuilder->GetReportSpecificationBuilder()->CreateDefaultReportSpec(pBuilder->GetReportDescription()));
}

CToolTitlePageBuilder::CToolTitlePageBuilder(std::_tstring title, std::_tstring subtitle, std::_tstring image) :
   m_Title(std::move(title)), m_Subtitle(std::move(subtitle)), m_Image(std::move(image))
{
}

Chapter* CToolTitlePageBuilder::Build(const std::shared_ptr<const WBFL::ReportMgr::ReportSpecification>&) const
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());

   auto pTitlePage = std::make_unique<Chapter>();

   auto* pPara = new Paragraph(_T("BEToolboxReportTitle"));
   *pTitlePage << pPara;
   *pPara << m_Title.c_str() << Super(symbol(TRADEMARK)) << rptNewLine;

   pPara = new Paragraph(_T("BEToolboxReportSubtitle"));
   *pTitlePage << pPara;
   *pPara << m_Subtitle.c_str() << rptNewLine;

   pPara = new Paragraph(_T("BEToolboxCopyright"));
   *pTitlePage << pPara;
   *pPara << _T("Copyright ") << symbol(COPYRIGHT) << _T(" ") << WBFL::System::GetCurrentYear() << _T(", WSDOT, All Rights Reserved") << rptNewLine;

   pPara = new Paragraph(_T("BEToolboxReportSubtitle"));
   *pTitlePage << pPara;

   bool bIncludeBuildNumber = false;
#if defined _DEBUG || defined _BETA_VERSION
   bIncludeBuildNumber = true;
#endif
   CVersionInfo version;
   version.Load(CString(AfxGetAppName()) + _T(".dll"));
   CString text = _T("Version ") + version.GetProductVersionAsString(bIncludeBuildNumber);
#if defined _BETA_VERSION
   text += _T(" BETA");
#endif
   text += _T(" - Built on ");
   text += CString(__DATE__);
   *pPara << text << rptNewLine;

   if (!m_Image.empty())
      *pPara << rptNewLine << Image(std::_tstring(StyleManager::GetImagePath()) + m_Image);

   *pPara << rptNewPage;
   return pTitlePage.release();
}

std::unique_ptr<WBFL::ReportMgr::TitlePageBuilder> CToolTitlePageBuilder::Clone() const
{
   return std::make_unique<CToolTitlePageBuilder>(*this);
}
