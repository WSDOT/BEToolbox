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
#include "PGStableTruckView.h"
#include <MFCTools\MFCTools.h>

IMPLEMENT_DYNAMIC(CPGStableTruckView, CPGStableReportView)

BEGIN_MESSAGE_MAP(CPGStableTruckView, CPGStableReportView)
   ON_CBN_SELCHANGE(IDC_HAUL_TRUCK, &CPGStableTruckView::OnHaulTruckChanged)
   ON_BN_CLICKED(IDC_CHECK_HAULING_TENSION_MAX_CROWN, &CPGStableTruckView::OnClickedTensionMaxCrown)
END_MESSAGE_MAP()

void CPGStableTruckView::FillLists()
{
   CPGStableReportView::FillLists();

   WBFL::Library::KeyListType keyList;
   GetPGStableDoc()->GetHaulTruckLibrary()->KeyList(keyList);
   auto* pcbHaulTruck = (CComboBox*)GetDlgItem(IDC_HAUL_TRUCK);
   pcbHaulTruck->AddString(gs_strHaulTruck);
   for (const auto& key : keyList)
      pcbHaulTruck->AddString(key.c_str());
}

void CPGStableTruckView::UpdateControls()
{
   CPGStableReportView::UpdateControls();
   EnableControls(GetCriteriaControls(), GetPGStableDoc()->GetCriteria() == gs_strCriteria);
   EnableIfChecked(IDC_CHECK_HAULING_TENSION_MAX_CROWN, IDC_HAULING_TENSION_MAX_CROWN);
   UpdateTruck();
}

void CPGStableTruckView::UpdateTruck()
{
   auto* pcbHaulTruck = (CComboBox*)GetDlgItem(IDC_HAUL_TRUCK);
   const int curSel = pcbHaulTruck->GetCurSel();
   CString strHaulTruck(gs_strHaulTruck);
   if (curSel != CB_ERR)
      pcbHaulTruck->GetLBText(curSel, strHaulTruck);

   const HaulTruckLibraryEntry* pTruck = nullptr;
   if (strHaulTruck != gs_strHaulTruck)
      pTruck = (const HaulTruckLibraryEntry*)(GetPGStableDoc()->GetHaulTruckLibrary()->FindEntry(strHaulTruck));
   UpdateTruckControls(pTruck);
}

void CPGStableTruckView::UpdateTruckControls(const HaulTruckLibraryEntry* pTruck)
{
   EnableControls({ IDC_HGB, IDC_HRC, IDC_KTHETA, IDC_WCC }, pTruck == nullptr);
   if (pTruck)
   {
      const auto& units = *EAFGetApp()->GetDisplayUnits();
      Float64 Hgb = pTruck->GetBottomOfGirderHeight();
      Float64 Hrc = pTruck->GetRollCenterHeight();
      Float64 Wcc = pTruck->GetAxleWidth();
      Float64 Ktheta = pTruck->GetRollStiffness();

      CDataExchange dx(this, FALSE);
      m_Numbers.UnitValue(&dx, IDC_HGB, IDC_HGB_UNIT, Hgb, units.ComponentDim);
      m_Numbers.UnitValue(&dx, IDC_HRC, IDC_HRC_UNIT, Hrc, units.ComponentDim);
      m_Numbers.UnitValue(&dx, IDC_WCC, IDC_WCC_UNIT, Wcc, units.ComponentDim);
      m_Numbers.UnitValue(&dx, IDC_KTHETA, IDC_KTHETA_UNIT, Ktheta, units.MomentPerAngle);
   }
}

void CPGStableTruckView::OnHaulTruckChanged()
{
   {
      CUpdating updating(*this);
      UpdateTruck();
   }
   OnChange();
}

void CPGStableTruckView::OnClickedTensionMaxCrown()
{
   EnableIfChecked(IDC_CHECK_HAULING_TENSION_MAX_CROWN, IDC_HAULING_TENSION_MAX_CROWN);
   OnChange();
}
