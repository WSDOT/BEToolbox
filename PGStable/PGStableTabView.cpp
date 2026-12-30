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
#include <System\Logger.h>
#include "..\resource.h"
#include "PGStableDoc.h"
#include "PGStableTabView.h"
#include "PGStableChildFrame.h"

#include "PGStableGirderView.h"
#include "PGStableLiftingView.h"
#include "PGStableHaulingView.h"
#include "PGStableOneEndSeatedView.h"

// CPGStableView

IMPLEMENT_DYNCREATE(CPGStableTabView, CTabView)

CPGStableTabView::CPGStableTabView()
{
   m_pLastView = nullptr;
}

CPGStableTabView::~CPGStableTabView()
{
}

BEGIN_MESSAGE_MAP(CPGStableTabView, CTabView)
	ON_WM_CREATE()
END_MESSAGE_MAP()

#ifdef _DEBUG
void CPGStableTabView::AssertValid() const
{
   // MFC records this view's window in the application's handle map, like the views on the tabs (see their AssertValid)
   AFX_MANAGE_STATE(AfxGetAppModuleState());
	CTabView::AssertValid();
}

#ifndef _WIN32_WCE
void CPGStableTabView::Dump(CDumpContext& dc) const
{
	CTabView::Dump(dc);
}
#endif
#endif //_DEBUG


// CPGStableTabView message handlers

int CPGStableTabView::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
   int result = CTabView::OnCreate(lpCreateStruct);

   CMFCTabCtrl& tabCtrl = GetTabControl();
   tabCtrl.SetActiveTabBoldFont();
   tabCtrl.EnableTabSwap(FALSE); // don't allow reordering of tabs


   // CTabView::AddView checks this view and the tab control (ASSERT_VALID), which MFC can only do in the module state
   // whose handle map holds their windows: the application's. This message runs in this DLL's module state, which has no
   // handle map, so without the switch every tab fired two asserts (wincore.cpp). The views still load their dialog
   // templates from this DLL: CPGStableFormView::Create points MFC's resource handle here.
   AFX_MANAGE_STATE(AfxGetAppModuleState());
   AddView(RUNTIME_CLASS(CPGStableGirderView),  _T("Girder")   );
   AddView(RUNTIME_CLASS(CPGStableLiftingView), _T("Lifting")  );
   AddView(RUNTIME_CLASS(CPGStableHaulingView), _T("Hauling"));
   AddView(RUNTIME_CLASS(CPGStableOneEndSeatedView), _T("Lifted from One End"));

   return result;
}

void CPGStableTabView::OnInitialUpdate()
{
   CTabView::OnInitialUpdate();
}

void CPGStableTabView::OnActivateView(CView* pView)
{
   if ( pView == m_pLastView )
   {
      return; // this happens when the next lines go back to the last view
   }

   if ( m_pLastView )
   {
      // this reads the values into the document
      if (!m_pLastView->IsDataValid())
      {
         int tabno = this->FindTab(m_pLastView->GetSafeHwnd());
         if (tabno != -1)
         {
            this->SetActiveView(tabno);
            return;
         }
         else
         {
            // the view with the wrong value can't be shown again, so the new one would show values that weren't read
            WBFL_LOG(_T("BET.PGStable"), Error, _T("The view with invalid input isn't one of the tabs"));
         }
      }
   }

   if ( pView && pView->IsKindOf(RUNTIME_CLASS(CPGStableFormView)) )
   {
      CPGStableFormView* pPGSView = (CPGStableFormView*)pView;
      pPGSView->OnActivateView();
      m_pLastView = pPGSView;
   }
}

void CPGStableTabView::OnUpdate(CView* pSender, LPARAM lHint, CObject* pHint)
{
   if ( lHint == HINT_UPDATE_DATA )
   {
      // Only the view that the user sees has newer values than the document. The other views can have old ones.
      if ( m_pLastView )
      {
         m_pLastView->OnDeactivateView();
      }
      return;
   }

   CView* pView = GetActiveView();
   if ( pView && pView->IsKindOf(RUNTIME_CLASS(CPGStableFormView)))
   {
      CPGStableFormView* pFormView = (CPGStableFormView*)pView;
      pFormView->RefreshReport();
   }
}
