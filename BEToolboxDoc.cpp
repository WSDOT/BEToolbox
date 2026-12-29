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

// BEToolboxDoc.cpp : implementation file
//

#include "stdafx.h"
#include "resource.h"
#include "BETResources.h"
#include "BEToolboxDoc.h"
#include "BEToolboxStatusBar.h"
#include "BEToolboxPluginApp.h"
#include "AboutDlg.h"
#include "BEToolboxCommand.h"
#include "BEToolboxFile.h"
#include <System\Logger.h>
#include <System\XStructuredLoad.h>
#include <System\XStructuredSave.h>
#include <filesystem>
#include <fstream>

// CBEToolboxDoc

IMPLEMENT_DYNAMIC(CBEToolboxDoc, CEAFDocument)

#define ID_MYTOOLBAR ID_MAINFRAME_TOOLBAR+1
#define PLUGIN_COMMAND_COUNT 256

static const Float64 FILE_VERSION = 1.0;

CBEToolboxDoc::CBEToolboxDoc()
{
   // Reserve command IDs for document plug ins
   UINT nCommands = GetPluginCommandManager()->ReserveCommandIDRange(PLUGIN_COMMAND_COUNT);
   ATLASSERT(nCommands == PLUGIN_COMMAND_COUNT);
}

CBEToolboxDoc::~CBEToolboxDoc()
{
}


BEGIN_MESSAGE_MAP(CBEToolboxDoc, CEAFDocument)
   ON_COMMAND(ID_HELP_ABOUTBETOOLBOX,OnAbout)
END_MESSAGE_MAP()

void CBEToolboxDoc::OnAbout()
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   CAboutDlg dlg;
   dlg.DoModal();
}


// CBoxGdrDoc diagnostics

#ifdef _DEBUG
void CBEToolboxDoc::AssertValid() const
{
	CEAFDocument::AssertValid();
}

#ifndef _WIN32_WCE
void CBEToolboxDoc::Dump(CDumpContext& dc) const
{
	CEAFDocument::Dump(dc);
}
#endif
#endif //_DEBUG

BOOL CBEToolboxDoc::Init()
{
   if ( !CEAFDocument::Init() )
   {
      return FALSE;
   }

   CEAFApp* pApp = EAFGetApp();
   auto strBrowserType = pApp->GetProfileString(_T("Settings"), _T("ReportBrowser"), _T("Edge"));
   WBFL::ReportMgr::ReportBrowser::Type browserType = (strBrowserType.CompareNoCase(_T("IE")) == 0 ? WBFL::ReportMgr::ReportBrowser::Type::IE : WBFL::ReportMgr::ReportBrowser::Type::Edge);
   m_pRptMgr->SetReportBrowserType(browserType);

   // The data for a new document. If a file is being opened, it is read next.
   if (m_pSession)
   {
      if (const auto error = RunToolRequest(_T("New"), std::filesystem::path(), [this] { m_pSession->New(); }))
      {
         pApp->GetNotificationService().Notify(WBFL::EAF::NotificationSeverity::Error, error->UserMessage);
         return FALSE;
      }
   }

   return TRUE;
}

void CBEToolboxDoc::UseSession(CToolSession& session)
{
   m_pSession = &session;
   m_pSession->SetUnitModeSource([] { return EAFGetApp()->GetUnitsMode(); });
   m_pRptMgr = m_pSession->GetReportManager();
   m_pConstRptMgr = m_pRptMgr;
}

bool CBEToolboxDoc::WriteTheDocument(WBFL::System::IStructuredSave* pStrSave)
{
   if (!m_pSession)
      return CEAFDocument::WriteTheDocument(pStrSave);

   m_pSession->Save(pStrSave);
   return true;
}

WBFL::EAF::Broker::LoadResult CBEToolboxDoc::LoadTheDocument(WBFL::System::IStructuredLoad* pStrLoad)
{
   if (!m_pSession)
      return CEAFDocument::LoadTheDocument(pStrLoad);

   // The framework catches XStructuredLoad, logs it, and tells the user that the file can't be opened.
   // The units change only when the whole file was read.
   if (const auto unitMode = m_pSession->Load(pStrLoad))
      EAFGetApp()->SetUnitsMode(*unitMode);
   return WBFL::EAF::Broker::LoadResult::Success;
}

BOOL CBEToolboxDoc::OpenTheDocument(LPCTSTR lpszPathName)
{
   if (!m_pSession || !m_pSession->HasOwnFormat())
      return CEAFDocument::OpenTheDocument(lpszPathName);

   try
   {
      if (const auto unitMode = m_pSession->ReadFile(lpszPathName))
         EAFGetApp()->SetUnitsMode(*unitMode);
      return TRUE;
   }
   catch (const WBFL::System::XStructuredLoad& e)
   {
      // a file that isn't right is rejected input
      WBFL::System::Logger::Exception(_T("BEToolbox.File"), e, WBFL::System::LogSeverity::Warning);
      HandleOpenDocumentError(GetPersistenceError(e), lpszPathName);
      return FALSE;
   }
}

BOOL CBEToolboxDoc::SaveTheDocument(LPCTSTR lpszPathName)
{
   if (!m_pSession || !m_pSession->HasOwnFormat())
      return CEAFDocument::SaveTheDocument(lpszPathName);

   try
   {
      m_pSession->WriteFile(lpszPathName);
      return TRUE;
   }
   catch (const WBFL::System::XStructuredSave& e)
   {
      WBFL::System::Logger::Exception(_T("BEToolbox.File"), e, WBFL::System::LogSeverity::Warning);
      HandleSaveDocumentError(GetPersistenceError(e), GetSavePathName(lpszPathName));
      return FALSE;
   }
}

CString CBEToolboxDoc::GetRootNodeName()
{
   return _T("BEToolbox");
}

Float64 CBEToolboxDoc::GetRootNodeVersion()
{
   return FILE_VERSION;
}

BOOL CBEToolboxDoc::OnOpenDocument(LPCTSTR lpszPathName)
{
   // Open the file and see if it starts with XML... if it does
   // pass it on for normal processing, otherwise, assume it is an old Fortran fixed format file
   CString strError;
   bool bIsXml = false;
   if (GetFileAttributes(lpszPathName) == INVALID_FILE_ATTRIBUTES) // if we couldn't get the file attributes, it probably doesn't exist
   {
      strError.Format(_T("Error opening %s. File not found."), lpszPathName);
   }
   else
   {
      std::ifstream file(std::filesystem::path(lpszPathName), std::ios::binary);
      if (file.is_open())
         bIsXml = IsXmlFile(file);
      else
         strError.Format(_T("Error: %s could not be opened."), lpszPathName);
   } // the file is closed here

   if (!strError.IsEmpty())
   {
      EAFGetApp()->GetNotificationService().Notify(WBFL::EAF::NotificationSeverity::Error, strError.GetString());
      return FALSE;
   }

   if (!bIsXml)
   {
      OnOldFormat(lpszPathName);
      return FALSE;
   }
   else
   {
      return CEAFDocument::OnOpenDocument(lpszPathName);
   }
}

void CBEToolboxDoc::OnOldFormat(LPCTSTR lpszPathName)
{
   // This tool doesn't have an old format. Tools that do override this method.
   CString strError;
   strError.Format(_T("%s isn't a file that this tool can open."), lpszPathName);
   EAFGetApp()->GetNotificationService().Notify(WBFL::EAF::NotificationSeverity::Error, strError.GetString());
}

HINSTANCE CBEToolboxDoc::GetResourceInstance()
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   return AfxGetInstanceHandle();
}

void CBEToolboxDoc::OnCloseDocument()
{
   CEAFDocument::OnCloseDocument();
}

void CBEToolboxDoc::LoadToolbarState()
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   __super::LoadToolbarState();
}

void CBEToolboxDoc::SaveToolbarState()
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   __super::SaveToolbarState();
}

UINT CBEToolboxDoc::GetToolbarID()
{
   return IDR_TOOLBAR;
}

void CBEToolboxDoc::LoadToolbarResource()
{
   // override this method and call AFX_MANAGE_STATE(AfxGetStaticModuleState()) to set the
   // correct resource state if your BEToolbox tool is implemented in a DLL
   m_MyToolBar->LoadToolBar(GetToolbarID(), nullptr);
}

void CBEToolboxDoc::DoIntegrateWithUI(BOOL bIntegrate)
{
   __super::DoIntegrateWithUI(bIntegrate);

   CEAFMainFrame* pFrame = EAFGetMainFrame();

   if ( bIntegrate )
   {
      // set up the toolbar here
      {
      AFX_MANAGE_STATE(AfxGetStaticModuleState());
      UINT tbID = pFrame->CreateToolBar(GetToolbarSectionName(),GetPluginCommandManager());
      m_MyToolBar = pFrame->GetToolBar(tbID);
      LoadToolbarResource();
      m_MyToolBar->CreateDropDownButton(ID_FILE_OPEN,nullptr,BTNS_DROPDOWN);
      m_MyToolBar->HideButton(BET_ID_PLACEHOLDER,nullptr,TRUE); // hides the placeholder button that reserves a little extra space
      }

      // use our status bar
      CBEToolboxStatusBar* pSB = new CBEToolboxStatusBar;
      pSB->Create(pFrame);
      pFrame->SetStatusBar(pSB);
   }
   else
   {
      // remove toolbar here
      pFrame->DestroyToolBar(m_MyToolBar->GetToolBarID());
      m_MyToolBar = nullptr;

      // reset the status bar
      pFrame->SetStatusBar(nullptr);
   }
}

BOOL CBEToolboxDoc::GetStatusBarMessageString(UINT nID,CString& rMessage) const
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   return __super::GetStatusBarMessageString(nID,rMessage);
}

BOOL CBEToolboxDoc::GetToolTipMessageString(UINT nID, CString& rMessage) const
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   return __super::GetToolTipMessageString(nID,rMessage);
}

bool CBEToolboxDoc::DiscardResults()
{
   return true;
}

const std::shared_ptr<WBFL::ReportMgr::ReportBuilderManager>& CBEToolboxDoc::GetReportManager()
{
   return m_pRptMgr;
}

const std::shared_ptr<const WBFL::ReportMgr::ReportBuilderManager>& CBEToolboxDoc::GetReportManager() const
{
   return m_pConstRptMgr;
}
