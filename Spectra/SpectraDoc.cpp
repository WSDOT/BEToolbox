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
   UseSession(m_Session);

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

void CSpectraDoc::OnCloseDocument()
{
   EAFGetApp()->SetUnitsMode(WBFL::EAF::UnitMode::US);

   CBEToolboxDoc::OnCloseDocument();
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
   if (GetModel() == model)
      return;

   m_Session.SetModel(model);
   WBFL_LOG(LogCategory, Debug, _T("Input changed: latitude = {}, longitude = {}, site class {}"), model.Latitude, model.Longitude, CSpectraModel::GetName(model.Class));

   SetModifiedFlag();
   UpdateAllViews(nullptr);
}

