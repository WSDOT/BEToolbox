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

// UltColDoc.cpp : implementation file
//

#include "stdafx.h"
#include "..\resource.h"
#include "UltColDoc.h"
#include "UltColTitlePageBuilder.h"
#include "UltColChapterBuilder.h"
#include "..\BEToolboxStatusBar.h"

#include <EAF\EAFUtilities.h>
#include <EAF\EAFApp.h>
#include <System\Logger.h>

// CUltColDoc

IMPLEMENT_DYNCREATE(CUltColDoc, CBEToolboxDoc)

CUltColDoc::CUltColDoc() : CBEToolboxDoc()
{
   std::shared_ptr<WBFL::ReportMgr::ReportBuilder> pRptBuilder(std::make_shared<WBFL::ReportMgr::ReportBuilder>(_T("UltCol")));
   GetReportManager()->AddReportBuilder(pRptBuilder);

   std::shared_ptr<WBFL::ReportMgr::TitlePageBuilder> pTitlePageBuilder(std::make_shared<CUltColTitlePageBuilder>());
   pRptBuilder->SetTitlePageBuilder( pTitlePageBuilder );

   std::shared_ptr<WBFL::ReportMgr::ChapterBuilder> pChBuilder(std::make_shared<CUltColChapterBuilder>(this) );
   pRptBuilder->AddChapterBuilder(pChBuilder);

   EnableUIHints(FALSE); // not using UIHints feature
}

CUltColDoc::~CUltColDoc()
{
}


BEGIN_MESSAGE_MAP(CUltColDoc, CBEToolboxDoc)
   ON_COMMAND(ID_REFRESH_REPORT, &CUltColDoc::OnRefreshReport)
   ON_COMMAND(ID_HELP_FINDER, OnHelpFinder)
END_MESSAGE_MAP()

void CUltColDoc::OnHelpFinder()
{
   EAFHelp(EAFGetDocument()->GetDocumentationSetName(),IDH_ULTCOL);
}


// CUltColDoc diagnostics

#ifdef _DEBUG
void CUltColDoc::AssertValid() const
{
	CBEToolboxDoc::AssertValid();
}

#ifndef _WIN32_WCE
void CUltColDoc::Dump(CDumpContext& dc) const
{
	CBEToolboxDoc::Dump(dc);
}
#endif
#endif //_DEBUG

BOOL CUltColDoc::Init()
{
   if ( !CBEToolboxDoc::Init() )
      return FALSE;

   // The data for a new document. If a file is being opened, LoadTheDocument is called next.
   m_Model = CUltColModel();

   return TRUE;
}

void CUltColDoc::SetModel(const CUltColModel& model)
{
   m_Model = model;

   const auto& column = m_Model.Column;
   WBFL_LOG(_T("BEToolbox.UltCol"), Debug, _T("Column changed: diameter = {} m, As = {} m2, cover = {} m"), column.GetDiameter(), column.GetAs(), column.GetCover());

   SetModifiedFlag();
   UpdateAllViews(nullptr);
}

void CUltColDoc::OnRefreshReport()
{
   UpdateAllViews(nullptr);
}

bool CUltColDoc::WriteTheDocument(WBFL::System::IStructuredSave* pStrSave)
{
   m_Model.Save(pStrSave, EAFGetApp()->GetUnitsMode());
   return true;
}

WBFL::EAF::Broker::LoadResult CUltColDoc::LoadTheDocument(WBFL::System::IStructuredLoad* pStrLoad)
{
   // The framework catches XStructuredLoad, logs it, and tells the user that the file can't be opened.
   // The units change only when the whole column was read.
   const auto unitMode = m_Model.Load(pStrLoad);
   EAFGetApp()->SetUnitsMode(unitMode);
   return WBFL::EAF::Broker::LoadResult::Success;
}

CString CUltColDoc::GetToolbarSectionName()
{
   return _T("UltCol");
}

void CUltColDoc::LoadDocumentSettings()
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   __super::LoadDocumentSettings();
}

void CUltColDoc::SaveDocumentSettings()
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   __super::SaveDocumentSettings();
}

CString CUltColDoc::GetDocumentationRootLocation()
{
   CEAFApp* pApp = EAFGetApp();
   return pApp->GetDocumentationRootLocation();
}
