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

#include "StdAfx.h"
#include "..\resource.h"
#include "ExampleToolChildFrame.h"
#include "ExampleToolDoc.h"
#include <EAF\EAFApp.h>



IMPLEMENT_DYNCREATE(CExampleToolChildFrame, CEAFChildFrame)

CExampleToolChildFrame::CExampleToolChildFrame(void)
{
}

CExampleToolChildFrame::~CExampleToolChildFrame(void)
{
}

BEGIN_MESSAGE_MAP(CExampleToolChildFrame, CEAFChildFrame)
   ON_WM_CREATE()
   ON_BN_CLICKED(IDC_UPDATE, OnUpdateBeam)
   ON_BN_CLICKED(IDC_US, OnUSUnits)
   ON_BN_CLICKED(IDC_SI, OnSIUnits)
END_MESSAGE_MAP()


BOOL CExampleToolChildFrame::PreCreateWindow(CREATESTRUCT& cs)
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

int CExampleToolChildFrame::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
   if (CEAFChildFrame::OnCreate(lpCreateStruct) == -1)
      return -1;

   {
   AFX_MANAGE_STATE(AfxGetStaticModuleState());

   // The input panel's resources are in this DLL, hence AFX_MANAGE_STATE
   if (!m_DlgBar.Create(this, IDD_EXAMPLE, CBRS_TOP | CBRS_TOOLTIPS | CBRS_FLYBY, AFX_IDW_CONTROLBAR_FIRST))
      return -1;

   EnableToolTips();
   SetIcon(AfxGetApp()->LoadIcon(IDR_EXAMPLE),TRUE);
   }

   return 0;
}

#if defined _DEBUG
void CExampleToolChildFrame::AssertValid() const
{
   CEAFChildFrame::AssertValid();
}
#endif

BOOL CExampleToolChildFrame::LoadFrame(UINT nIDResource, DWORD dwDefaultStyle , CWnd* pParentWnd , CCreateContext* pContext)
{
   // CEAFChildFrame::LoadFrame is going to load resources based on nIDResource
   // We have to set the module context to this module so the load happens
   // correctly
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   if (!CEAFChildFrame::LoadFrame(nIDResource, dwDefaultStyle, pParentWnd, pContext))
   {
      return FALSE;
   }

   return TRUE;
}

void CExampleToolChildFrame::ShowBeam(const CSimpleBeam& beam)
{
   m_DlgBar.m_SpanLength = beam.GetSpanLength();
   m_DlgBar.m_UniformLoad = beam.GetUniformLoad();
   m_DlgBar.UpdateData(FALSE);
}

bool CExampleToolChildFrame::UpdateBeam()
{
   // Always check UpdateData's result. When it is FALSE some of the values weren't read.
   if (!m_DlgBar.UpdateData(TRUE))
      return false;

   CSimpleBeam beam;
   beam.SetSpanLength(m_DlgBar.m_SpanLength);
   beam.SetUniformLoad(m_DlgBar.m_UniformLoad);

   CExampleToolDoc* pDoc = (CExampleToolDoc*)GetActiveDocument();
   pDoc->SetBeam(beam);
   return true;
}

void CExampleToolChildFrame::OnUpdateBeam()
{
   UpdateBeam();
}

void CExampleToolChildFrame::OnUSUnits()
{
   ChangeUnits(WBFL::EAF::UnitMode::US);
}

void CExampleToolChildFrame::OnSIUnits()
{
   ChangeUnits(WBFL::EAF::UnitMode::SI);
}

void CExampleToolChildFrame::ChangeUnits(WBFL::EAF::UnitMode unitMode)
{
   CExampleToolDoc* pDoc = (CExampleToolDoc*)GetActiveDocument();

   // Read what the user typed in the old units before changing them
   if (UpdateBeam())
   {
      EAFGetApp()->SetUnitsMode(unitMode);
      pDoc->UpdateAllViews(nullptr); // the report is in the new units
   }

   ShowBeam(pDoc->GetBeam()); // if the values weren't valid, this restores the last good ones and the units button
}
