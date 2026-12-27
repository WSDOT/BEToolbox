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
#include <System\DateTime.h>
#include "..\resource.h"
#include "SpectraChildFrame.h"
#include "SpectraDoc.h"
#include <EAF\SafeSave.h>
#include <System\DateTime.h>
#include <System\Logger.h>
#include <fstream>


IMPLEMENT_DYNCREATE(CSpectraChildFrame, CEAFChildFrame)

CSpectraChildFrame::CSpectraChildFrame(void)
{
}

CSpectraChildFrame::~CSpectraChildFrame(void)
{
}

BEGIN_MESSAGE_MAP(CSpectraChildFrame, CEAFChildFrame)
   ON_WM_CREATE()
   ON_BN_CLICKED(IDC_UPDATE, OnUpdate)
   ON_BN_CLICKED(IDC_EXPORT, OnExport)
	ON_MESSAGE(WM_HELP, OnCommandHelp)
   ON_CBN_SELCHANGE(IDC_SITE_CLASS, OnSiteClassChanged)
   ON_CBN_SELCHANGE(IDC_SPECIFICATION, OnSpecificationChanged)
   ON_EN_CHANGE(IDC_LATITUDE, OnLatitudeChanged)
   ON_EN_CHANGE(IDC_LONGITUDE, OnLongitudeChanged)
END_MESSAGE_MAP()

LRESULT CSpectraChildFrame::OnCommandHelp(WPARAM, LPARAM lParam)
{
   EAFHelp( EAFGetDocument()->GetDocumentationSetName(), IDH_SPECTRA );
   return TRUE;
}

BOOL CSpectraChildFrame::PreCreateWindow(CREATESTRUCT& cs)
{
   // force this window to be maximized (not sure why WS_VISIBLE is required)
   cs.style |= WS_MAXIMIZE | WS_VISIBLE;
   
   // I have no idea why, but creating this window fail the second time a BEToolbox document
   // is created in a single BridgeLink run. For some reason, MFC determines the wrong
   // class name. lpszClass is nullptr the first time this window is created successfully, so
   // we'll force it to nullptr here so it works on subsequent creation attempts
   cs.lpszClass = nullptr;

   return CEAFChildFrame::PreCreateWindow(cs);
}

int CSpectraChildFrame::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
   if (CEAFChildFrame::OnCreate(lpCreateStruct) == -1)
      return -1;

   {
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   if (!m_DlgBar.Create(this,IDD_SPECTRA,CBRS_TOP | CBRS_TOOLTIPS | CBRS_FLYBY, AFX_IDW_CONTROLBAR_FIRST))
   {
      TRACE0("Failed to create dialog bar\n");
      return -1;
   }

   EnableToolTips();
   m_DlgBar.EnableToolTips();

   SetIcon(AfxGetApp()->LoadIcon(IDR_SPECTRA),TRUE);
   }

   return 0;
}

void CSpectraChildFrame::OnUpdate()
{
   m_DlgBar.UpdateData(TRUE); // changes the document and updates the report, if every value is right
}

void CSpectraChildFrame::OnExport()
{
   if ( !m_DlgBar.UpdateData(TRUE) )
      return; // the user has been told

   CSpectraDoc* pDoc = (CSpectraDoc*)GetActiveDocument();

   CResponseSpectra spectra;
   const auto result = pDoc->ComputeSpectra(&spectra);
   if ( result != CSpectraModel::Result::OK )
   {
      CString strMsg;
      strMsg.Format(_T("Response spectra could not be exported. %s"),CSpectraModel::GetDescription(result));
      EAFGetApp()->GetNotificationService().Notify(WBFL::EAF::NotificationSeverity::Warning, strMsg.GetString());
      return;
   }

	CFileDialog fileDlg(FALSE,_T("txt"),_T("Spectra.txt"),OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT,_T("Text Files (*.txt)|*.txt||"));
   if ( fileDlg.DoModal() != IDOK )
      return;

   // An existing file is replaced only when the new one is complete
   const CString strPathName = fileDlg.GetPathName();
   const auto date = WBFL::System::FormatDate(WBFL::System::GetLocalDate());
   const auto saved = WBFL::EAF::SafeSave(strPathName.GetString(), [&](const std::filesystem::path& file)
   {
      std::ofstream ofile(file);
      pDoc->GetModel().Export(ofile, spectra, date);
      ofile.close();
      return !ofile.fail();
   });

   if ( saved != WBFL::EAF::SafeSaveResult::Saved )
   {
      WBFL_LOG(_T("BEToolbox.Spectra"), Warning, _T("The spectrum can't be written: {}"), strPathName.GetString());
      CString strMsg;
      strMsg.Format(_T("The response spectrum wasn't exported. %s can't be written."), strPathName.GetString());
      EAFGetApp()->GetNotificationService().Notify(WBFL::EAF::NotificationSeverity::Error, strMsg.GetString());
   }
}

#if defined _DEBUG
void CSpectraChildFrame::AssertValid() const
{
   CEAFChildFrame::AssertValid();
}
#endif

BOOL CSpectraChildFrame::LoadFrame(UINT nIDResource, DWORD dwDefaultStyle , CWnd* pParentWnd , CCreateContext* pContext)
{
   // CEAFChildFrame::LoadFrame is going to load resources based on nIDResource
   // We have to set the module context to this module so the load happens
   // correctly
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   if ( !CEAFChildFrame::LoadFrame(nIDResource, dwDefaultStyle, pParentWnd, pContext) )
   {
      return FALSE;
   }

   return TRUE;
}

void CSpectraChildFrame::UpdateData(BOOL bUpdate)
{
   m_DlgBar.UpdateData(bUpdate);
}

void CSpectraChildFrame::OnSiteClassChanged()
{
   OnUpdate();
}

void CSpectraChildFrame::OnLatitudeChanged()
{
   m_DlgBar.OnCoordinatesChanged();
}

void CSpectraChildFrame::OnLongitudeChanged()
{
   m_DlgBar.OnCoordinatesChanged();
}

void CSpectraChildFrame::OnSpecificationChanged()
{
   OnUpdate();
}

