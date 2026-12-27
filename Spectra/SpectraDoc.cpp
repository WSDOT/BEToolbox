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

// SpectraDoc.cpp : implementation file
//

#include "stdafx.h"
#include "..\resource.h"
#include "SpectraDoc.h"
#include "SpectraTitlePageBuilder.h"
#include "SpectraChapterBuilder.h"
#include "SpectraChildFrame.h"
#include "..\BEToolboxStatusBar.h"

#include <EAF\EAFUtilities.h>
#include <EAF\EAFApp.h>
#include <System\Logger.h>

static const TCHAR* const LogCategory = _T("BEToolbox.Spectra");

// CSpectraDoc

IMPLEMENT_DYNCREATE(CSpectraDoc, CBEToolboxDoc)

CSpectraDoc::CSpectraDoc() : CBEToolboxDoc()
{
   std::shared_ptr<WBFL::ReportMgr::ReportBuilder> pRptBuilder(std::make_shared<WBFL::ReportMgr::ReportBuilder>(_T("Spectra")));
   GetReportManager()->AddReportBuilder(pRptBuilder);

   std::shared_ptr<WBFL::ReportMgr::TitlePageBuilder> pTitlePageBuilder(std::make_shared<CSpectraTitlePageBuilder>());
   pRptBuilder->SetTitlePageBuilder( pTitlePageBuilder );

   std::shared_ptr<WBFL::ReportMgr::ChapterBuilder> pChBuilder(std::make_shared<CSpectraChapterBuilder>(this) );
   pRptBuilder->AddChapterBuilder(pChBuilder);

   EnableUIHints(FALSE); // not using UIHints feature

}

CSpectraDoc::~CSpectraDoc()
{
}

CString CSpectraDoc::GetToolbarSectionName()
{
   return _T("Spectra");
}

BEGIN_MESSAGE_MAP(CSpectraDoc, CBEToolboxDoc)
   ON_COMMAND(ID_HELP_FINDER, OnHelpFinder)
END_MESSAGE_MAP()

void CSpectraDoc::OnHelpFinder()
{
   EAFHelp(EAFGetDocument()->GetDocumentationSetName(),IDH_SPECTRA);
}


// CSpectraDoc diagnostics

#ifdef _DEBUG
void CSpectraDoc::AssertValid() const
{
	CBEToolboxDoc::AssertValid();
}

#ifndef _WIN32_WCE
void CSpectraDoc::Dump(CDumpContext& dc) const
{
	CBEToolboxDoc::Dump(dc);
}
#endif
#endif //_DEBUG

BOOL CSpectraDoc::Init()
{
   if ( !CBEToolboxDoc::Init() )
      return FALSE;

   // The map is next to the program
   TCHAR szProgram[_MAX_PATH];
   ::GetModuleFileName(nullptr, szProgram, _MAX_PATH);
   const auto file = std::filesystem::path(szProgram).replace_filename(_T("us_hazard_7pc75.2014.bin"));
   m_Map = CSeismicHazardMap::Load(file);
   if (!m_Map)
   {
      WBFL_LOG(LogCategory, Warning, _T("The seismic hazard map can't be read: {}"), file.wstring());
      EAFGetApp()->GetNotificationService().Notify(WBFL::EAF::NotificationSeverity::Error, _T("Failed to load seismic hazard map data."));
      return FALSE;
   }

   // The data for a new document. If a file is being opened, LoadTheDocument is called next.
   m_Model = CSpectraModel();

   return TRUE;
}

void CSpectraDoc::OnCloseDocument()
{
   EAFGetApp()->SetUnitsMode(WBFL::EAF::UnitMode::US);

   CBEToolboxDoc::OnCloseDocument();
}

bool CSpectraDoc::WriteTheDocument(WBFL::System::IStructuredSave* pStrSave)
{
   m_Model.Save(pStrSave);
   return true;
}

WBFL::EAF::Broker::LoadResult CSpectraDoc::LoadTheDocument(WBFL::System::IStructuredLoad* pStrLoad)
{
   // The framework catches XStructuredLoad, logs it, and tells the user that the file can't be opened
   m_Model.Load(pStrLoad);
   return WBFL::EAF::Broker::LoadResult::Success;
}

void CSpectraDoc::LoadDocumentSettings()
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   __super::LoadDocumentSettings();
}

void CSpectraDoc::SaveDocumentSettings()
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   __super::SaveDocumentSettings();
}

CString CSpectraDoc::GetDocumentationRootLocation()
{
   CEAFApp* pApp = EAFGetApp();
   return pApp->GetDocumentationRootLocation();
}

void CSpectraDoc::SetModel(const CSpectraModel& model)
{
   if (m_Model == model)
      return;

   m_Model = model;
   WBFL_LOG(LogCategory, Debug, _T("Input changed: latitude = {}, longitude = {}, site class {}"), model.Latitude, model.Longitude, CSpectraModel::GetName(model.Class));

   SetModifiedFlag();
   UpdateAllViews(nullptr);
}

CSpectraModel::Result CSpectraDoc::ComputeSpectra(CResponseSpectra* pSpectra) const
{
   PRECONDITION(m_Map.has_value());
   return m_Model.ComputeSpectra(*m_Map, pSpectra);
}
