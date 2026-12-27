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
#include "PGStableReportView.h"
#include "PGStableDoc.h"
#include "PGStableEffectivePrestressDlg.h"
#include <LRFD\BDSManager.h>
#include <MFCTools\MFCTools.h>

IMPLEMENT_DYNAMIC(CPGStableReportView, CPGStableFormView)

CPGStableReportView::CPGStableReportView(UINT nIDTemplate, ModelType modelType, LPCTSTR lpszReportName, UINT nHelpID) :
   CPGStableFormView(nIDTemplate), m_ModelType(modelType), m_lpszReportName(lpszReportName), m_nHelpID(nHelpID)
{
   m_bViewInitialized = FALSE;
}

// Controls that a view doesn't have never send a notification, so this has the controls of all the views
BEGIN_MESSAGE_MAP(CPGStableReportView, CPGStableFormView)
   // prestress and concrete
   ON_EN_CHANGE(IDC_FPE_STRAIGHT, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_FPE_HARPED, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_FPE_TEMP, &CPGStableReportView::OnChange)
   ON_BN_CLICKED(IDC_EDIT_FPE, &CPGStableReportView::OnEditFpe)
   ON_EN_CHANGE(IDC_FC, &CPGStableReportView::OnChangeFc)
   ON_BN_CLICKED(IDC_COMPUTE_EC, &CPGStableReportView::OnUserEc)
   ON_EN_CHANGE(IDC_EC, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_FR_COEFFICIENT, &CPGStableReportView::OnChange)
   // values of every view
   ON_CBN_SELCHANGE(IDC_WIND_TYPE, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_WIND_PRESSURE, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_BRACKET_WEIGHT, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_BRACKET_ECCENTRICITY, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_IMPACT_UP, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_IMPACT_DOWN, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_CAMBER, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_CAMBER_MULTIPLIER, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_LATERAL_CAMBER, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_SWEEP_TOLERANCE, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_SWEEP_GROWTH, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_SUPPORT_PLACEMENT_TOLERANCE, &CPGStableReportView::OnChange)
   // lifting
   ON_EN_CHANGE(IDC_LIFT, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_LIFT_ANGLE, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_YRA, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_LIFTING_FS_CRACKING, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_LIFTING_FS_FAILURE, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_LIFTING_PEAK_COMPRESSION, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_LIFTING_GLOBAL_COMPRESSION, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_LIFTING_TENSION, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_LIFTING_TENSION_MAX, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_LIFTING_TENSION_WITH_REBAR, &CPGStableReportView::OnChange)
   // hauling and lifted from one end
   ON_EN_CHANGE(IDC_LEFT_BUNK, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_RIGHT_BUNK, &CPGStableReportView::OnChange)
   ON_CBN_SELCHANGE(IDC_IMPACT_USAGE, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_CROWN_SLOPE, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_SUPERELEVATION, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_VELOCITY, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_RADIUS, &CPGStableReportView::OnChange)
   ON_CBN_SELCHANGE(IDC_CF_TYPE, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_HGB, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_HRC, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_KTHETA, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_WCC, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_MAX_BUNK, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_LEADING_OVERHANG, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_MAX_GIRDER_WEIGHT, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_YLIFT, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_LIFT_POINT_TOLERANCE, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_FRACTION_OF_ROLL_STIFFNESS, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_HAULING_FS_CRACKING, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_HAULING_FS_FAILURE, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_HAULING_GLOBAL_COMPRESSION, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_HAULING_PEAK_COMPRESSION, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_HAULING_TENSION_CROWN, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_HAULING_TENSION_MAX_CROWN, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_HAULING_TENSION_WITH_REBAR_CROWN, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_HAULING_TENSION_SUPER, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_HAULING_TENSION_MAX_SUPER, &CPGStableReportView::OnChange)
   ON_EN_CHANGE(IDC_HAULING_TENSION_WITH_REBAR_SUPER, &CPGStableReportView::OnChange)
   // report and window
   ON_COMMAND(ID_FILE_PRINT, &CPGStableReportView::OnPrint)
   ON_COMMAND(ID_FILE_PRINT_DIRECT, &CPGStableReportView::OnPrintDirect)
   ON_COMMAND_RANGE(CCS_CMENU_BASE, CCS_CMENU_MAX, &CPGStableReportView::OnCmenuSelected)
   ON_MESSAGE(WM_HELP, &CPGStableReportView::OnCommandHelp)
   ON_WM_SIZE()
END_MESSAGE_MAP()

#ifdef _DEBUG
void CPGStableReportView::AssertValid() const
{
   AFX_MANAGE_STATE(AfxGetAppModuleState());
	CPGStableFormView::AssertValid();
}

#ifndef _WIN32_WCE
void CPGStableReportView::Dump(CDumpContext& dc) const
{
	CPGStableFormView::Dump(dc);
}
#endif
#endif //_DEBUG

CPGStableDoc* CPGStableReportView::GetPGStableDoc() const
{
   return (CPGStableDoc*)GetDocument();
}

CPGStableStrands CPGStableReportView::GetStrands() const
{
   const auto* pDoc = GetPGStableDoc();
   return pDoc->GetStrands(pDoc->GetGirderType(), m_ModelType);
}

void CPGStableReportView::FillLists()
{
   auto* pcbWindType = (CComboBox*)GetDlgItem(IDC_WIND_TYPE);
   pcbWindType->SetItemData(pcbWindType->AddString(_T("Wind Speed")), (DWORD_PTR)WBFL::Stability::WindLoadType::Speed);
   pcbWindType->SetItemData(pcbWindType->AddString(_T("Wind Pressure")), (DWORD_PTR)WBFL::Stability::WindLoadType::Pressure);
}

void CPGStableReportView::OnInitialUpdate()
{
   // no report is made before the end of this function
   OnInitBoolHolder holder(m_bViewInitialized);

   FillLists();
   LoadCriteria();

   CPGStableFormView::OnInitialUpdate();

   auto pReportManager = GetPGStableDoc()->GetReportManager();
   auto pRptBuilder = pReportManager->FindReportBuilder(m_lpszReportName);
   auto rptDesc = pRptBuilder->GetReportDescription();
   m_pRptSpec = pRptBuilder->GetReportSpecificationBuilder()->CreateDefaultReportSpec(rptDesc);
   m_pBrowser = pReportManager->CreateReportBrowser(GetDlgItem(IDC_BROWSER)->GetSafeHwnd(), WS_BORDER, m_pRptSpec, std::shared_ptr<const WBFL::ReportMgr::ReportSpecificationBuilder>());
   m_pBrowser->FitToParent();

   {
      CUpdating updating(*this);
      UpdateControls();
   }
   OnChange();
}

void CPGStableReportView::OnActivateView()
{
   {
      CUpdating updating(*this);
      LoadCriteria();
      UpdateData(FALSE);
      UpdateControls();
   }

   // reads the values that came from the library, and makes the report
   OnChange();
}

void CPGStableReportView::OnDeactivateView()
{
   UpdateData();
}

BOOL CPGStableReportView::IsDataValid()
{
   return UpdateData();
}

void CPGStableReportView::OnUpdate(CView* /*pSender*/, LPARAM lHint, CObject* /*pHint*/)
{
   if (EAFGetActiveView() == this)
   {
      if (lHint == EAF_HINT_UNITS_CHANGING)
      {
         UpdateData(TRUE);
      }
      else if (lHint == EAF_HINT_UNITS_CHANGED)
      {
         OnActivateView();
      }
   }
   if (m_pBrowser) m_pBrowser->Refresh();
}

void CPGStableReportView::OnChange()
{
   if (0 < m_nUpdating)
      return;

   // The user can still be typing, so the user isn't told if a value isn't right. The report doesn't change until all values
   // are right. The user is told when changing to another tab.
   BOOL bRead;
   {
      CPGStableNumbers::CQuiet quiet(m_Numbers);
      bRead = UpdateData();
   }
   if (bRead)
      RefreshReport();
}

void CPGStableReportView::RefreshReport()
{
   if (!m_bViewInitialized || m_pRptSpec == nullptr || m_pBrowser == nullptr)
      return;

   m_pRptSpec = m_pBrowser->GetReportSpecification();
   auto pBuilder = GetPGStableDoc()->GetReportManager()->FindReportBuilder(m_pRptSpec->GetReportName());
   auto pReport = pBuilder->CreateReport(m_pRptSpec);
   m_pBrowser->UpdateReport(pReport, true);
}

void CPGStableReportView::UpdateControls()
{
   const bool bSimplified = GetStrands().strandMethod == CPGStableStrands::Simplified;
   EnableControls({ IDC_FPE_STRAIGHT, IDC_FPE_HARPED, IDC_FPE_TEMP }, bSimplified);
   GetDlgItem(IDC_EDIT_FPE)->ShowWindow(bSimplified ? SW_HIDE : SW_SHOW);

   EnableControls({ IDC_EC, IDC_EC_UNIT }, IsDlgButtonChecked(IDC_COMPUTE_EC) == BST_CHECKED);
   UpdateEc();
}

void CPGStableReportView::ExchangeFpe(CDataExchange* pDX, CPGStableStrands& strands)
{
   Float64 Fs = strands.FpeStraight;
   Float64 Fh = strands.FpeHarped;
   Float64 Ft = strands.FpeTemp;
   const bool bSimplified = strands.strandMethod == CPGStableStrands::Simplified;
   if (!bSimplified)
   {
      Fs = Fh = Ft = 0;
      for (const auto& fpe : strands.m_vFpe)
      {
         Fs = Max(Fs, fpe.FpeStraight);
         Fh = Max(Fh, fpe.FpeHarped);
         Ft = Max(Ft, fpe.FpeTemp);
      }
   }

   if (pDX->m_bSaveAndValidate && !bSimplified)
      return; // the user can't change the largest values

   const auto& unit = EAFGetApp()->GetDisplayUnits()->GeneralForce;
   m_Numbers.UnitValue(pDX, IDC_FPE_STRAIGHT, IDC_FPE_STRAIGHT_UNIT, Fs, unit);
   m_Numbers.UnitValue(pDX, IDC_FPE_HARPED, IDC_FPE_HARPED_UNIT, Fh, unit);
   m_Numbers.UnitValue(pDX, IDC_FPE_TEMP, IDC_FPE_TEMP_UNIT, Ft, unit);

   if (pDX->m_bSaveAndValidate)
   {
      strands.FpeStraight = Fs;
      strands.FpeHarped = Fh;
      strands.FpeTemp = Ft;
   }
}

void CPGStableReportView::ExchangeConcrete(CDataExchange* pDX, Float64& fc, bool& bComputeEc, Float64& Ec, Float64& frCoefficient)
{
   const auto& units = *EAFGetApp()->GetDisplayUnits();
   m_Numbers.UnitValue(pDX, IDC_FC, IDC_FC_UNIT, fc, units.Stress);

   // the box is checked if the user enters Ec
   bool bUserEc = !bComputeEc;
   DDX_Check_Bool(pDX, IDC_COMPUTE_EC, bUserEc);
   bComputeEc = !bUserEc;

   // The computed Ec is blank if the concrete strength isn't right
   if (!pDX->m_bSaveAndValidate || bUserEc || 0 < GetDlgItem(IDC_EC)->GetWindowTextLength())
      m_Numbers.UnitValue(pDX, IDC_EC, IDC_EC_UNIT, Ec, units.ModE);

   m_Numbers.UnitValue(pDX, IDC_FR_COEFFICIENT, frCoefficient, units.SqrtPressure);
}

CString CPGStableReportView::GetSqrtStrengthUnit(LPCTSTR lpszStrength) const
{
   const bool bLambda = WBFL::LRFD::BDSManager::Edition::SeventhEditionWith2016Interims <= WBFL::LRFD::BDSManager::GetEdition();
   CString strUnit;
   strUnit.Format(_T("%ssqrt(%s (%s))"), bLambda ? _T("(lambda)") : _T(""), lpszStrength, EAFGetApp()->GetUnitsMode() == WBFL::EAF::UnitMode::SI ? _T("MPa") : _T("KSI"));
   return strUnit;
}

void CPGStableReportView::EnableControls(std::initializer_list<int> controls, bool bEnable)
{
   for (int nIDC : controls)
      GetDlgItem(nIDC)->EnableWindow(bEnable ? TRUE : FALSE);
}

void CPGStableReportView::EnableIfChecked(int nIDCCheck, int nIDC)
{
   // the value can only be changed if the check box can
   EnableControls({ nIDC }, IsDlgButtonChecked(nIDCCheck) == BST_CHECKED && GetDlgItem(nIDCCheck)->IsWindowEnabled());
}

void CPGStableReportView::ShowEc(Float64 Ec)
{
   CDataExchange dx(this, FALSE);
   m_Numbers.UnitValue(&dx, IDC_EC, IDC_EC_UNIT, Ec, EAFGetApp()->GetDisplayUnits()->ModE);
}

void CPGStableReportView::UpdateEc()
{
   if (IsDlgButtonChecked(IDC_COMPUTE_EC) == BST_CHECKED)
      return; // the user enters Ec

   CString strFc;
   GetDlgItemText(IDC_FC, strFc);
   SetDlgItemText(IDC_EC, GetPGStableDoc()->UpdateEc(strFc));
}

void CPGStableReportView::OnChangeFc()
{
   {
      CUpdating updating(*this);
      UpdateEc();
   }
   OnChange();
}

void CPGStableReportView::OnUserEc()
{
   {
      CUpdating updating(*this);
      const bool bUserEc = IsDlgButtonChecked(IDC_COMPUTE_EC) == BST_CHECKED;
      EnableControls({ IDC_EC, IDC_EC_UNIT }, bUserEc);
      if (bUserEc)
      {
         // The first time, the user starts with the computed value
         if (m_UserEc)
            ShowEc(*m_UserEc);
      }
      else
      {
         // keep the user's value
         CPGStableNumbers::CQuiet quiet(m_Numbers);
         try
         {
            CDataExchange dx(this, TRUE);
            Float64 Ec = 0;
            m_Numbers.UnitValue(&dx, IDC_EC, Ec, EAFGetApp()->GetDisplayUnits()->ModE, CPGStableNumbers::Limit::Positive);
            m_UserEc = Ec;
         }
         catch (CUserException* pException)
         {
            pException->Delete(); // there isn't a value to keep
         }
         UpdateEc();
      }
   }
   OnChange();
}

void CPGStableReportView::OnEditFpe()
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());

   CPGStableEffectivePrestressDlg dlg;
   dlg.m_Strands = GetStrands();
   if (dlg.DoModal() == IDOK)
   {
      auto* pDoc = GetPGStableDoc();
      pDoc->SetStrands(pDoc->GetGirderType(), m_ModelType, dlg.m_Strands);
      {
         CUpdating updating(*this);
         CDataExchange dx(this, FALSE);
         ExchangeFpe(&dx, dlg.m_Strands);
      }
      OnChange();
   }
}

LRESULT CPGStableReportView::OnCommandHelp(WPARAM, LPARAM lParam)
{
   EAFHelp(EAFGetDocument()->GetDocumentationSetName(), m_nHelpID);
   return TRUE;
}

void CPGStableReportView::OnPrint()
{
   m_pBrowser->Print(true);
}

void CPGStableReportView::OnPrintDirect()
{
   m_pBrowser->Print(false);
}

void CPGStableReportView::OnCmenuSelected(UINT id)
{
   const UINT cmd = id - CCS_CMENU_BASE;
   switch (cmd)
   {
   case CCS_RB_FIND: m_pBrowser->Find(); break;
   case CCS_RB_SELECT_ALL: m_pBrowser->SelectAll(); break;
   case CCS_RB_COPY: m_pBrowser->Copy(); break;
   case CCS_RB_PRINT: m_pBrowser->Print(true); break;
   case CCS_RB_REFRESH: m_pBrowser->Refresh(); break;
   case CCS_RB_VIEW_SOURCE: m_pBrowser->ViewSource(); break;
   case CCS_RB_VIEW_BACK: m_pBrowser->Back(); break;
   case CCS_RB_VIEW_FORWARD: m_pBrowser->Forward(); break;

   default:
      // must be a toc anchor
      if (CCS_RB_TOC <= cmd)
         m_pBrowser->NavigateAnchor(cmd - CCS_RB_TOC);
   }
}

void CPGStableReportView::OnSize(UINT nType, int cx, int cy)
{
   CPGStableFormView::OnSize(nType, cx, cy);

   if (m_pBrowser)
   {
      // Convert a 7du x 7du rect into pixels
      CRect sizeRect(0, 0, 7, 7);
      MapDialogRect(GetSafeHwnd(), &sizeRect);

      CRect clientRect;
      GetClientRect(&clientRect);

      CWnd* pWnd = GetDlgItem(IDC_BROWSER);
      CRect placeholderRect;
      pWnd->GetWindowRect(&placeholderRect);
      ScreenToClient(&placeholderRect);

      CRect browserRect;
      browserRect.left = placeholderRect.left;
      browserRect.top = placeholderRect.top;
      browserRect.right = clientRect.right - sizeRect.Width();
      browserRect.bottom = clientRect.bottom - sizeRect.Height();
      pWnd->SetWindowPos(nullptr, browserRect.left, browserRect.top, browserRect.Width(), browserRect.Height(), SWP_NOZORDER | SWP_NOMOVE);

      m_pBrowser->FitToParent();
   }
}
