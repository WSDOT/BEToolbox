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

// PGStableFormView.cpp : implementation file
//

#include "stdafx.h"
#include "PGStableFormView.h"

// CPGStableFormView

IMPLEMENT_DYNAMIC(CPGStableFormView, CFormView)

CPGStableFormView::CPGStableFormView(UINT nIDTemplate)
	: CFormView(nIDTemplate)
{
}

CPGStableFormView::~CPGStableFormView()
{
}

BOOL CPGStableFormView::Create(LPCTSTR lpszClassName, LPCTSTR lpszWindowName, DWORD dwRequestedStyle, const RECT& rect, CWnd* pParentWnd, UINT nID, CCreateContext* pContext)
{
   // The view's dialog template is in this DLL, so MFC must look for resources here while it creates the view. Only the
   // resource handle changes, not the module state: MFC records the view's window, and checks its parent (the tab
   // control, ASSERT_VALID in CWnd::CreateDlgIndirect), in the caller's module state, which is the application's
   // (CPGStableTabView::OnCreate). Switching to this DLL's module state here (AFX_MANAGE_STATE) made that check assert.
   class ResourceHandle
   {
   public:
      ResourceHandle() : m_hOld(AfxGetResourceHandle()) { AfxSetResourceHandle(AfxGetStaticModuleState()->m_hCurrentResourceHandle); }
      ~ResourceHandle() { AfxSetResourceHandle(m_hOld); }
   private:
      HINSTANCE m_hOld;
   } resourceHandle;

   return CFormView::Create(lpszClassName, lpszWindowName, dwRequestedStyle, rect, pParentWnd, nID, pContext);
}
