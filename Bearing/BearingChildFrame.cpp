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
#include "..\resource.h"
#include "BearingChildFrame.h"
#include "BearingDoc.h"
#include <BEToolbox.hh>
#include <EAF/Help.h>

IMPLEMENT_DYNCREATE(CBearingChildFrame, CEAFChildFrame)

CBearingChildFrame::CBearingChildFrame(void)
{
}

CBearingChildFrame::~CBearingChildFrame(void)
{
}

BEGIN_MESSAGE_MAP(CBearingChildFrame, CEAFChildFrame)
    ON_WM_CREATE()
    ON_BN_CLICKED(IDC_UPDATE, OnUpdate)
    ON_MESSAGE(WM_HELP, OnCommandHelp)
    ON_CBN_SELCHANGE(IDC_SPECIFICATION2, OnSpecificationChanged)
    ON_BN_CLICKED(IDC_METHOD_A, OnMethodA)
    ON_BN_CLICKED(IDC_METHOD_B, OnMethodB)
    ON_BN_CLICKED(IDC_US, OnUSUnits)
    ON_BN_CLICKED(IDC_SI, OnSIUnits)
END_MESSAGE_MAP()

LRESULT CBearingChildFrame::OnCommandHelp(WPARAM, LPARAM lParam)
{
   EAFHelp( EAFGetDocument()->GetDocumentationSetName(), IDH_BEARING );
   return TRUE;
}


void CBearingChildFrame::ShowModel(const CBearingModel& model)
{
   m_DlgBar.SetModel(model);
   m_DlgBar.UpdateData(FALSE);
   ShowMethodControls(model.GetCriteria().AnalysisMethod);
}

BOOL CBearingChildFrame::PreCreateWindow(CREATESTRUCT& cs)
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

int CBearingChildFrame::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
   if (CEAFChildFrame::OnCreate(lpCreateStruct) == -1)
      return -1;

   {
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   if (!m_DlgBar.Create(this,IDD_BEARING,CBRS_TOP | CBRS_TOOLTIPS | CBRS_FLYBY, AFX_IDW_CONTROLBAR_FIRST))
   {
      TRACE0("Failed to create dialog bar\n");
      return -1;
   }

   EnableToolTips();
   m_DlgBar.EnableToolTips();

   SetIcon(AfxGetApp()->LoadIcon(IDR_BEARING),TRUE);
   }

   return 0;
}

bool CBearingChildFrame::ReadPanel(CBearingModel& model)
{
   // When UpdateData is FALSE some of the values weren't read
   if (!m_DlgBar.UpdateData(TRUE))
      return false;

   model = m_DlgBar.GetModel();
   return true;
}

void CBearingChildFrame::OnUpdate()
{
   CBearingDoc* pDoc = (CBearingDoc*)GetActiveDocument();
   CBearingModel model;
   if (pDoc && ReadPanel(model))
      pDoc->SetModel(model);
}

void CBearingChildFrame::OnUSUnits()
{
   ChangeUnits(WBFL::EAF::UnitMode::US);
}

void CBearingChildFrame::OnSIUnits()
{
   ChangeUnits(WBFL::EAF::UnitMode::SI);
}

void CBearingChildFrame::ChangeUnits(WBFL::EAF::UnitMode unitMode)
{
   CBearingDoc* pDoc = (CBearingDoc*)GetActiveDocument();
   if (pDoc == nullptr)
      return;

   // Read what the user typed in the old units before changing them
   CBearingModel model;
   if (ReadPanel(model))
   {
      EAFGetApp()->SetUnitsMode(unitMode);
      pDoc->SetModel(model); // updates the report, now in the new units
   }

   ShowModel(pDoc->GetModel()); // if the values weren't valid, this restores the last good ones and the units button
}

void CBearingChildFrame::ShowMethodControls(WBFL::EngTools::BearingAnalysisMethod method)
{
   const bool bMethodA = (method == WBFL::EngTools::BearingAnalysisMethod::MethodA);

   for (UINT nID : { IDC_GMAX_TEXT2, IDC_GMAX_WINDOW, IDC_SHEAR_MOD_MAX_UNIT, IDC_X_ROT_TEXT, IDC_ROT_X, IDC_Y_ROT_TEXT, IDC_ROT_Y, IDC_DESIGN_PROP_A2 })
      m_DlgBar.GetDlgItem(nID)->ShowWindow(bMethodA ? SW_SHOW : SW_HIDE);

   for (UINT nID : { IDC_STATIC_ROT_TEXT, IDC_ROT_STATIC, IDC_CYCLIC_ROT_TEXT, IDC_ROT_CYCLIC, IDC_SUPPORT_COND, IDC_FIXED_X, IDC_FIXED_Y, IDC_DESIGN_PROP_B, IDC_EXTERNAL_PLATES })
      m_DlgBar.GetDlgItem(nID)->ShowWindow(bMethodA ? SW_HIDE : SW_SHOW);
}

void CBearingChildFrame::OnSpecificationChanged()
{
   OnUpdate();
}

void CBearingChildFrame::OnMethodA()
{
   ShowMethodControls(WBFL::EngTools::BearingAnalysisMethod::MethodA);
   OnUpdate();
}

void CBearingChildFrame::OnMethodB()
{
   ShowMethodControls(WBFL::EngTools::BearingAnalysisMethod::MethodB);
   OnUpdate();
}

#if defined _DEBUG
void CBearingChildFrame::AssertValid() const
{
   CEAFChildFrame::AssertValid();
}
#endif

BOOL CBearingChildFrame::LoadFrame(UINT nIDResource, DWORD dwDefaultStyle , CWnd* pParentWnd , CCreateContext* pContext)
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
