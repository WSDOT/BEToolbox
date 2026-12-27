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

// NonprismaticGirder.cpp : implementation file
//

#include "stdafx.h"
#include "..\resource.h"
#include "PGStableDoc.h"
#include "PGStableNonprismaticGirder.h"
#include "PGStableDDX.h"
#include "PGStableGirderControl.h"
#include <MFCTools\MFCTools.h>

namespace
{
   void DDX_HarpPoint(CDataExchange* pDX, CPGStableNumbers& numbers, int nIDCX, int nIDCXUnit, Float64& X, int& XMeasure, int nIDCY, int nIDCYUnit, int nIDCYMeasure, Float64& Y, int& YMeasure)
   {
      const auto& units = *EAFGetApp()->GetDisplayUnits();
      DDX_CBItemData(pDX, nIDCXUnit, XMeasure);
      if (XMeasure == DISTANCE)
      {
         numbers.UnitValue(pDX, nIDCX, X, units.SpanLength);
      }
      else
      {
         numbers.Percentage(pDX, nIDCX, X);
         numbers.CheckRange(pDX, nIDCX, X, 0.0, 1.0, _T("Enter a percentage from 0 to 100."));
      }
      DDX_CBItemData(pDX, nIDCYMeasure, YMeasure);
      numbers.UnitValue(pDX, nIDCY, nIDCYUnit, Y, units.ComponentDim, CPGStableNumbers::Limit::ZeroOrMore);
   }

   void DDX_Strands(CDataExchange* pDX, CPGStableNumbers& numbers, CPGStableStrands& strands)
   {
      using Limit = CPGStableNumbers::Limit;
      const auto& units = *EAFGetApp()->GetDisplayUnits();

      DDX_CBEnum(pDX, IDC_PS_METHOD, strands.strandMethod);
      numbers.UnitValue(pDX, IDC_XFER_LENGTH, IDC_XFER_LENGTH_UNIT, strands.XferLength, units.ComponentDim, Limit::ZeroOrMore);
      numbers.UnitValue(pDX, IDC_EX, IDC_EX_UNIT, strands.ex, units.ComponentDim);

      DDX_CBItemData(pDX, IDC_YS_MEASURE, strands.YsMeasure);
      numbers.UnitValue(pDX, IDC_YS, IDC_YS_UNIT, strands.Ys, units.ComponentDim, Limit::ZeroOrMore);

      DDX_CBItemData(pDX, IDC_YT_MEASURE, strands.YtMeasure);
      numbers.UnitValue(pDX, IDC_YTEMP, IDC_YTEMP_UNIT, strands.Yt, units.ComponentDim, Limit::ZeroOrMore);

      DDX_HarpPoint(pDX, numbers, IDC_XH1, IDC_XH1_UNIT, strands.Xh1, strands.Xh1Measure, IDC_YH1, IDC_YH1_UNIT, IDC_YH1_MEASURE, strands.Yh1, strands.Yh1Measure);
      DDX_HarpPoint(pDX, numbers, IDC_XH2, IDC_XH2_UNIT, strands.Xh2, strands.Xh2Measure, IDC_YH2, IDC_YH2_UNIT, IDC_YH2_MEASURE, strands.Yh2, strands.Yh2Measure);
      DDX_HarpPoint(pDX, numbers, IDC_XH3, IDC_XH3_UNIT, strands.Xh3, strands.Xh3Measure, IDC_YH3, IDC_YH3_UNIT, IDC_YH3_MEASURE, strands.Yh3, strands.Yh3Measure);
      DDX_HarpPoint(pDX, numbers, IDC_XH4, IDC_XH4_UNIT, strands.Xh4, strands.Xh4Measure, IDC_YH4, IDC_YH4_UNIT, IDC_YH4_MEASURE, strands.Yh4, strands.Yh4Measure);
   }
}

// CPGStableNonprismaticGirder dialog

IMPLEMENT_DYNAMIC(CPGStableNonprismaticGirder, CDialog)

CPGStableNonprismaticGirder::CPGStableNonprismaticGirder(CWnd* pParent /*=nullptr*/)
	: CDialog(CPGStableNonprismaticGirder::IDD, pParent)
{
}

CPGStableNonprismaticGirder::~CPGStableNonprismaticGirder()
{
}

void CPGStableNonprismaticGirder::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);

   DDX_Control(pDX,IDC_GIRDER,m_ctrlGirder);

   CEAFApp* pApp = EAFGetApp();
   const WBFL::Units::IndirectMeasure* pDispUnits = pApp->GetDisplayUnits();

   CView* pParent = (CView*)GetParent();
   CPGStableDoc* pDoc = (CPGStableDoc*)pParent->GetDocument();

   WBFL::Stability::Girder girder = pDoc->GetGirder(GirderType::Nonprismatic);
   CPGStableStrands strands = pDoc->GetStrands(GirderType::Nonprismatic, ModelType::Lifting);

   int stressPointType = pDoc->GetStressPointType();
   DDX_Radio(pDX, IDC_COMPUTE_STRESS_POINTS, stressPointType);
   if (!pDX->m_bSaveAndValidate)
      m_pGirderSectionGrid->DefineStressPoints(stressPointType == DEFINE_STRESS_POINTS);

   DDX_PGStableGrid(pDX, IDC_GIRDER_SECTION_GRID, *m_pGirderSectionGrid, girder, m_Numbers);
   DDX_Strands(pDX, m_Numbers, strands);

   Float64 precamber = girder.GetPrecamber();
   m_Numbers.UnitValue(pDX, IDC_PRECAMBER, IDC_PRECAMBER_UNIT, precamber, pDispUnits->ComponentDim);

   Float64 Cd = girder.GetDragCoefficient();
   m_Numbers.Number(pDX, IDC_DRAG_COEFFICIENT, Cd, CPGStableNumbers::Limit::Positive);

   Float64 densityWithRebar = pDoc->GetDensityWithRebar();
   Float64 density = pDoc->GetDensity();
   m_Numbers.UnitValue(pDX, IDC_DENSITY, IDC_DENSITY_UNIT, density, pDispUnits->Density, CPGStableNumbers::Limit::Positive);
   m_Numbers.UnitValue(pDX, IDC_DENSITY_WITH_REBAR, IDC_DENSITY_WITH_REBAR_UNIT, densityWithRebar, pDispUnits->Density, CPGStableNumbers::Limit::Positive);

   auto concrete_type = pDoc->GetConcreteType();
   DDX_RadioEnum(pDX, IDC_NWC, concrete_type);

   Float64 K1 = pDoc->GetK1();
   Float64 K2 = pDoc->GetK2();
   m_Numbers.Number(pDX, IDC_K1, K1);
   m_Numbers.Number(pDX, IDC_K2, K2);

   std::vector<std::pair<Float64,Float64>> vLoads = girder.GetAdditionalLoads();
   DDX_PGStableGrid(pDX, IDC_POINT_LOAD_GRID, *m_pPointLoadGrid, vLoads, m_Numbers);

   if ( pDX->m_bSaveAndValidate )
   {
      girder.SetAdditionalLoads(vLoads);

      girder.SetDragCoefficient(Cd);

      girder.SetPrecamber(precamber);

      pDoc->SetStressPointType(stressPointType);
      pDoc->SetGirder(GirderType::Nonprismatic,girder);

      pDoc->SetDensity(density);
      pDoc->SetDensityWithRebar(densityWithRebar);

      pDoc->SetConcreteType(concrete_type);

      pDoc->SetK1(K1);
      pDoc->SetK2(K2);


      pDoc->SetStrands(GirderType::Nonprismatic, ModelType::Lifting,strands);

      CPGStableStrands haulingStrands = pDoc->GetStrands(GirderType::Nonprismatic, ModelType::Hauling);
      haulingStrands.strandMethod = strands.strandMethod;
      if ( strands.strandMethod == CPGStableStrands::Simplified )
      {
         // we were operating on the lifting prestress information
         // since we are using the simplified method the geometry
         // of the hauling prestress is the same as the lifting prestress
         // update the hauling prestress information here
         haulingStrands.XferLength = strands.XferLength;
         haulingStrands.Xh1 = strands.Xh1;
         haulingStrands.Xh1Measure = strands.Xh1Measure;
         haulingStrands.Xh2 = strands.Xh2;
         haulingStrands.Xh2Measure = strands.Xh2Measure;
         haulingStrands.Xh3 = strands.Xh3;
         haulingStrands.Xh3Measure = strands.Xh3Measure;
         haulingStrands.Xh4 = strands.Xh4;
         haulingStrands.Xh4Measure = strands.Xh4Measure;
         haulingStrands.Ys = strands.Ys;
         haulingStrands.YsMeasure = strands.YsMeasure;
         haulingStrands.Yt = strands.Yt;
         haulingStrands.YtMeasure = strands.YtMeasure;
      }
      pDoc->SetStrands(GirderType::Nonprismatic, ModelType::Hauling,haulingStrands);
      pDoc->SetStrands(GirderType::Nonprismatic, ModelType::OneEndSeated, haulingStrands); // assume strands are the same for this condition
   }

   if ( !pDX->m_bSaveAndValidate )
   {
      OnSectionsChanged();
   }
}


BEGIN_MESSAGE_MAP(CPGStableNonprismaticGirder, CDialog)
   ON_BN_CLICKED(IDC_ADD_SECTION, &CPGStableNonprismaticGirder::OnAddGirderSection)
   ON_BN_CLICKED(IDC_REMOVE_SECTION, &CPGStableNonprismaticGirder::OnRemoveGirderSection)
   ON_UPDATE_COMMAND_UI(IDC_REMOVE_SECTION,&CPGStableNonprismaticGirder::OnUpdateRemoveGirderSection)

   ON_BN_CLICKED(IDC_ADD_LOAD, &CPGStableNonprismaticGirder::OnAddPointLoad)
   ON_BN_CLICKED(IDC_REMOVE_LOAD, &CPGStableNonprismaticGirder::OnRemovePointLoad)
   ON_UPDATE_COMMAND_UI(IDC_REMOVE_LOAD,&CPGStableNonprismaticGirder::OnUpdateRemovePointLoad)
   ON_EN_CHANGE(IDC_YS, &CPGStableNonprismaticGirder::OnChange)
   ON_EN_CHANGE(IDC_XH1, &CPGStableNonprismaticGirder::OnChange)
   ON_EN_CHANGE(IDC_XH2, &CPGStableNonprismaticGirder::OnChange)
   ON_EN_CHANGE(IDC_XH3, &CPGStableNonprismaticGirder::OnChange)
   ON_EN_CHANGE(IDC_XH4, &CPGStableNonprismaticGirder::OnChange)
   ON_EN_CHANGE(IDC_YH1, &CPGStableNonprismaticGirder::OnChange)
   ON_EN_CHANGE(IDC_YH2, &CPGStableNonprismaticGirder::OnChange)
   ON_EN_CHANGE(IDC_YH3, &CPGStableNonprismaticGirder::OnChange)
   ON_EN_CHANGE(IDC_YH4, &CPGStableNonprismaticGirder::OnChange)
   ON_EN_CHANGE(IDC_YTEMP, &CPGStableNonprismaticGirder::OnChange)
   ON_CBN_SELCHANGE(IDC_YS_MEASURE, &CPGStableNonprismaticGirder::OnChange)
   ON_CBN_SELCHANGE(IDC_XH1_UNIT, &CPGStableNonprismaticGirder::OnChange)
   ON_CBN_SELCHANGE(IDC_XH2_UNIT, &CPGStableNonprismaticGirder::OnChange)
   ON_CBN_SELCHANGE(IDC_XH3_UNIT, &CPGStableNonprismaticGirder::OnChange)
   ON_CBN_SELCHANGE(IDC_XH4_UNIT, &CPGStableNonprismaticGirder::OnChange)
   ON_CBN_SELCHANGE(IDC_YH1_MEASURE, &CPGStableNonprismaticGirder::OnChange)
   ON_CBN_SELCHANGE(IDC_YH2_MEASURE, &CPGStableNonprismaticGirder::OnChange)
   ON_CBN_SELCHANGE(IDC_YH3_MEASURE, &CPGStableNonprismaticGirder::OnChange)
   ON_CBN_SELCHANGE(IDC_YH4_MEASURE, &CPGStableNonprismaticGirder::OnChange)
   ON_CBN_SELCHANGE(IDC_YT_MEASURE, CPGStableNonprismaticGirder::OnChange)
   ON_CBN_SELCHANGE(IDC_PS_METHOD, &CPGStableNonprismaticGirder::OnPSMethodChanged)
	ON_MESSAGE(WM_HELP, OnCommandHelp)
   ON_BN_CLICKED(IDC_COMPUTE_STRESS_POINTS, &CPGStableNonprismaticGirder::OnBnClickedComputeStressPoints)
   ON_BN_CLICKED(IDC_DEFINE_STRESS_POINTS, &CPGStableNonprismaticGirder::OnBnClickedDefineStressPoints)
END_MESSAGE_MAP()

LRESULT CPGStableNonprismaticGirder::OnCommandHelp(WPARAM, LPARAM lParam)
{
   EAFHelp( EAFGetDocument()->GetDocumentationSetName(), IDH_PGSTABLE_NONPRISMATIC_GIRDER_VIEW );
   return TRUE;
}


BOOL CPGStableNonprismaticGirder::OnInitDialog()
{
   {
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   m_pPointLoadGrid = std::make_unique<CPGStablePointLoadGrid>();
	m_pPointLoadGrid->SubclassDlgItem(IDC_POINT_LOAD_GRID, this);
   m_pPointLoadGrid->CustomInit();

   m_pGirderSectionGrid = std::make_unique<CPGStableGirderSectionGrid>();
	m_pGirderSectionGrid->SubclassDlgItem(IDC_GIRDER_SECTION_GRID, this);
   m_pGirderSectionGrid->CustomInit();

   m_ctrlGirder.SubclassDlgItem(IDC_GIRDER,this);
   m_ctrlGirder.CustomInit();
   }

   FillComboBoxes(0,IDC_YS_MEASURE);
   FillComboBoxes(0,IDC_YT_MEASURE);
   FillComboBoxes(IDC_XH1_UNIT,IDC_YH1_MEASURE);
   FillComboBoxes(IDC_XH2_UNIT,IDC_YH2_MEASURE);
   FillComboBoxes(IDC_XH3_UNIT,IDC_YH3_MEASURE);
   FillComboBoxes(IDC_XH4_UNIT,IDC_YH4_MEASURE);

   CComboBox* pcbMethod = (CComboBox*)GetDlgItem(IDC_PS_METHOD);
   pcbMethod->SetItemData(pcbMethod->AddString(_T("Simplified")),(DWORD_PTR)CPGStableStrands::Simplified);
   pcbMethod->SetItemData(pcbMethod->AddString(_T("Detailed")),(DWORD_PTR)CPGStableStrands::Detailed);

   CDialog::OnInitDialog();

   OnPSMethodChanged();

   return TRUE;  // return TRUE unless you set the focus to a control
   // EXCEPTION: OCX Property Pages should return FALSE
}

void CPGStableNonprismaticGirder::FillComboBoxes(INT xIDC,INT yIDC)
{
   if ( xIDC != 0 )
   {
      CEAFApp* pApp = EAFGetApp();
      const WBFL::Units::IndirectMeasure* pDispUnits = pApp->GetDisplayUnits();

      CComboBox* pX = (CComboBox*)GetDlgItem(xIDC);
      int idx = pX->AddString(pDispUnits->SpanLength.UnitOfMeasure.UnitTag().c_str());
      pX->SetItemData(idx,DISTANCE);
      idx = pX->AddString(_T("% L"));
      pX->SetItemData(idx,FRACTION);
   }

   CComboBox* pY = (CComboBox*)GetDlgItem(yIDC);
   int idx = pY->AddString(_T("Top"));
   pY->SetItemData(idx,TOP_STRANDS);
   idx = pY->AddString(_T("Bottom"));
   pY->SetItemData(idx,BOTTOM_STRANDS);
}

// CPGStableNonprismaticGirder message handlers

void CPGStableNonprismaticGirder::OnAddGirderSection()
{
   m_pGirderSectionGrid->AddItem();
}

void CPGStableNonprismaticGirder::OnRemoveGirderSection()
{
   m_pGirderSectionGrid->RemoveSelectedItems();
}

void CPGStableNonprismaticGirder::OnUpdateRemoveGirderSection(CCmdUI* pCmdUI)
{
   pCmdUI->Enable(AreGirderSectionsSelected() ? TRUE : FALSE);
}

BOOL CPGStableNonprismaticGirder::AreGirderSectionsSelected()
{
   if ( m_pGirderSectionGrid )
   {
      return m_pGirderSectionGrid->AreItemsSelected();
   }
   else
   {
      return FALSE;
   }
}


void CPGStableNonprismaticGirder::OnAddPointLoad()
{
   m_pPointLoadGrid->AddItem();
}

void CPGStableNonprismaticGirder::OnRemovePointLoad()
{
   m_pPointLoadGrid->RemoveSelectedItems();
}

void CPGStableNonprismaticGirder::OnUpdateRemovePointLoad(CCmdUI* pCmdUI)
{
   pCmdUI->Enable(AreLoadsSelected() ? TRUE : FALSE);
}

BOOL CPGStableNonprismaticGirder::AreLoadsSelected()
{
   if ( m_pPointLoadGrid )
   {
      return m_pPointLoadGrid->AreItemsSelected();
   }
   else
   {
      return FALSE;
   }
}

void CPGStableNonprismaticGirder::OnSectionsChanged()
{
   // The girder can't be read while the user is still typing
   WBFL::Stability::Girder girder;
   if (m_pGirderSectionGrid->GetValues(girder, true))
   {
      CString str;
      str.Format(_T("Girder Length: %s"), ::FormatDimension(girder.GetGirderLength(), EAFGetApp()->GetDisplayUnits()->SpanLength));
      GetDlgItem(IDC_L)->SetWindowText(str);
   }
   OnChange();
}

void CPGStableNonprismaticGirder::OnChange()
{
   m_ctrlGirder.Invalidate();
   m_ctrlGirder.UpdateWindow();
}

std::vector<std::pair<Float64,Float64>> CPGStableNonprismaticGirder::GetGirderProfile()
{
   std::vector<std::pair<Float64,Float64>> vProfile;
   WBFL::Stability::Girder girder;
   if (!m_pGirderSectionGrid->GetValues(girder, true))
      return vProfile;

   Float64 X = 0;
   for (IndexType sectIdx = 0; sectIdx < girder.GetSectionCount(); sectIdx++)
   {
      for (auto section : { WBFL::Stability::Section::Start, WBFL::Stability::Section::End })
      {
         Float64 Ag, Ixx, Iyy, Ixy, Xleft, Ytop, Hg, Wtf, Wbf;
         girder.GetSectionProperties(sectIdx, section, &Ag, &Ixx, &Iyy, &Ixy, &Xleft, &Ytop, &Hg, &Wtf, &Wbf);
         vProfile.emplace_back(X, -Hg);
         if (section == WBFL::Stability::Section::Start)
            X += girder.GetSectionLength(sectIdx);
      }
   }
   return vProfile;
}

void CPGStableNonprismaticGirder::GetStrandProfiles(std::vector<std::pair<Float64,Float64>>* pvStraight,std::vector<std::pair<Float64,Float64>>* pvHarped,std::vector<std::pair<Float64,Float64>>* pvTemp)
{
   CView* pParent = (CView*)GetParent();
   CPGStableDoc* pDoc = (CPGStableDoc*)pParent->GetDocument();
   CPGStableStrands strands = pDoc->GetStrands(GirderType::Nonprismatic, ModelType::Lifting);

   // The user can still be typing, so nobody is told if a value isn't right
   WBFL::Stability::Girder girder;
   if (!m_pGirderSectionGrid->GetValues(girder, true))
      return;

   try
   {
      CPGStableNumbers::CQuiet quiet(m_Numbers);
      CDataExchange dx(this,TRUE);
      DDX_Strands(&dx,m_Numbers,strands);
   }
   catch (CUserException* pException)
   {
      pException->Delete();
      return;
   }

   pDoc->GetStrandProfiles(strands,girder,pvStraight,pvHarped,pvTemp);
}

void CPGStableNonprismaticGirder::OnPSMethodChanged()
{
   // TODO: Add your control notification handler code here
   CComboBox* pcbMethod = (CComboBox*)GetDlgItem(IDC_PS_METHOD);
   int curSel = pcbMethod->GetCurSel();
   CPGStableStrands::StrandMethod method = (CPGStableStrands::StrandMethod)(pcbMethod->GetItemData(curSel));
   int show = (method == CPGStableStrands::Simplified ? SW_SHOW : SW_HIDE);

   CString strFpeNote;
   if ( method == CPGStableStrands::Simplified )
   {
      strFpeNote = _T("NOTE: Effective prestress force (Fpe) is defined on the Lifting and Hauling tabs");
   }
   else
   {
      strFpeNote = _T("NOTE: Magnitude and location of the effective prestress force (Fpe) is defined on the Lifting and Hauling tabs");
   }
   GetDlgItem(IDC_FPE_NOTE)->SetWindowText(strFpeNote);

   GetDlgItem(IDC_XFER_LENGTH_LABEL)->ShowWindow(show);
   GetDlgItem(IDC_XFER_LENGTH)->ShowWindow(show);
   GetDlgItem(IDC_XFER_LENGTH_UNIT)->ShowWindow(show);

   //GetDlgItem(IDC_GIRDER)->ShowWindow(show);

   GetDlgItem(IDC_YS_LABEL)->ShowWindow(show);
   GetDlgItem(IDC_YS)->ShowWindow(show);
   GetDlgItem(IDC_YS_UNIT)->ShowWindow(show);
   GetDlgItem(IDC_YS_MEASURE_LABEL)->ShowWindow(show);
   GetDlgItem(IDC_YS_MEASURE)->ShowWindow(show);

   GetDlgItem(IDC_XH1_LABEL)->ShowWindow(show);
   GetDlgItem(IDC_XH1)->ShowWindow(show);
   GetDlgItem(IDC_XH1_UNIT)->ShowWindow(show);

   GetDlgItem(IDC_YH1_LABEL)->ShowWindow(show);
   GetDlgItem(IDC_YH1)->ShowWindow(show);
   GetDlgItem(IDC_YH1_UNIT)->ShowWindow(show);
   GetDlgItem(IDC_YH1_MEASURE)->ShowWindow(show);

   GetDlgItem(IDC_XH2_LABEL)->ShowWindow(show);
   GetDlgItem(IDC_XH2)->ShowWindow(show);
   GetDlgItem(IDC_XH2_UNIT)->ShowWindow(show);

   GetDlgItem(IDC_YH2_LABEL)->ShowWindow(show);
   GetDlgItem(IDC_YH2)->ShowWindow(show);
   GetDlgItem(IDC_YH2_UNIT)->ShowWindow(show);
   GetDlgItem(IDC_YH2_MEASURE)->ShowWindow(show);

   GetDlgItem(IDC_XH3_LABEL)->ShowWindow(show);
   GetDlgItem(IDC_XH3)->ShowWindow(show);
   GetDlgItem(IDC_XH3_UNIT)->ShowWindow(show);

   GetDlgItem(IDC_YH3_LABEL)->ShowWindow(show);
   GetDlgItem(IDC_YH3)->ShowWindow(show);
   GetDlgItem(IDC_YH3_UNIT)->ShowWindow(show);
   GetDlgItem(IDC_YH3_MEASURE)->ShowWindow(show);

   GetDlgItem(IDC_XH4_LABEL)->ShowWindow(show);
   GetDlgItem(IDC_XH4)->ShowWindow(show);
   GetDlgItem(IDC_XH4_UNIT)->ShowWindow(show);

   GetDlgItem(IDC_YH4_LABEL)->ShowWindow(show);
   GetDlgItem(IDC_YH4)->ShowWindow(show);
   GetDlgItem(IDC_YH4_UNIT)->ShowWindow(show);
   GetDlgItem(IDC_YH4_MEASURE)->ShowWindow(show);

   GetDlgItem(IDC_FACE_LABEL)->ShowWindow(show);

   GetDlgItem(IDC_YTEMP_LABEL)->ShowWindow(show);
   GetDlgItem(IDC_YTEMP)->ShowWindow(show);
   GetDlgItem(IDC_YTEMP_UNIT)->ShowWindow(show);
   GetDlgItem(IDC_YT_MEASURE_LABEL)->ShowWindow(show);
   GetDlgItem(IDC_YT_MEASURE)->ShowWindow(show);

   GetDlgItem(IDC_SS_LABEL)->ShowWindow(show);
   GetDlgItem(IDC_HS_LABEL)->ShowWindow(show);
   GetDlgItem(IDC_TS_LABEL)->ShowWindow(show);

   GetDlgItem(IDC_EX_LABEL)->ShowWindow(show);
   GetDlgItem(IDC_EX)->ShowWindow(show);
   GetDlgItem(IDC_EX_UNIT)->ShowWindow(show);
}

void CPGStableNonprismaticGirder::OnBnClickedComputeStressPoints()
{
   m_pGirderSectionGrid->DefineStressPoints(false);
}

void CPGStableNonprismaticGirder::OnBnClickedDefineStressPoints()
{
   m_pGirderSectionGrid->DefineStressPoints(true);
}

void CPGStableNonprismaticGirder::OnCancel()
{
   // prevent [ESC] from closing window
   //__super::OnCancel();
}


void CPGStableNonprismaticGirder::OnOK()
{
   // prevent [Enter] from closing window
   //__super::OnOK();
}

void CPGStableNonprismaticGirder::OnUnitsChanged()
{
   // the lists for the harp point locations have the unit of length
   const auto unit = EAFGetApp()->GetDisplayUnits()->SpanLength.UnitOfMeasure.UnitTag();
   for (int nIDC : { IDC_XH1_UNIT, IDC_XH2_UNIT, IDC_XH3_UNIT, IDC_XH4_UNIT })
   {
      auto* pList = (CComboBox*)GetDlgItem(nIDC);
      for (int i = 0; i < pList->GetCount(); i++)
      {
         if (pList->GetItemData(i) == DISTANCE)
         {
            pList->DeleteString(i);
            pList->SetItemData(pList->InsertString(i, unit.c_str()), DISTANCE);
            break;
         }
      }
   }

   UpdateData(FALSE); // also selects the items
}
