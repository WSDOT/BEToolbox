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

#pragma once

#include "PGStableReportView.h"
#include "PGStableDoc.h"

/// The base of the views where a haul truck supports the girder
class CPGStableTruckView : public CPGStableReportView
{
	DECLARE_DYNAMIC(CPGStableTruckView)

protected:
   using CPGStableReportView::CPGStableReportView;

   // CPGStableReportView
   virtual void FillLists() override;
   virtual void UpdateControls() override;

   /// The controls with values that come from the project criteria, if there are any
   virtual std::initializer_list<int> GetCriteriaControls() const = 0;

   /// Enables the controls with values that come from the haul truck, and shows the values of pTruck. pTruck is nullptr if
   /// the user enters the values.
   virtual void UpdateTruckControls(const PGStableHaulTruck* pTruck);

   /// Shows or reads the values of the truck that both views have
   template <class Problem>
   void ExchangeTruck(CDataExchange* pDX, ModelType modelType, Problem& problem);

	DECLARE_MESSAGE_MAP()
   afx_msg void OnHaulTruckChanged();
   afx_msg void OnClickedTensionMaxCrown();

private:
   void UpdateTruck();
};

template <class Problem>
void CPGStableTruckView::ExchangeTruck(CDataExchange* pDX, ModelType modelType, Problem& problem)
{
   const auto& units = *EAFGetApp()->GetDisplayUnits();

   Float64 Ll, Lr;
   problem.GetSupportLocations(&Ll, &Lr);
   m_Numbers.UnitValue(pDX, IDC_LEFT_BUNK, IDC_LEFT_BUNK_UNIT, Ll, units.SpanLength);
   m_Numbers.UnitValue(pDX, IDC_RIGHT_BUNK, IDC_RIGHT_BUNK_UNIT, Lr, units.SpanLength);

   Float64 Hgb = GetPGStableDoc()->GetHeightOfGirderBottomAboveRoadway(modelType);
   Float64 Hrc = problem.GetHeightOfRollAxis();
   Float64 Wcc = problem.GetSupportWidth();
   Float64 Ktheta = problem.GetRotationalStiffness();
   m_Numbers.UnitValue(pDX, IDC_HGB, IDC_HGB_UNIT, Hgb, units.ComponentDim);
   m_Numbers.UnitValue(pDX, IDC_HRC, IDC_HRC_UNIT, Hrc, units.ComponentDim);
   m_Numbers.UnitValue(pDX, IDC_WCC, IDC_WCC_UNIT, Wcc, units.ComponentDim);
   m_Numbers.UnitValue(pDX, IDC_KTHETA, IDC_KTHETA_UNIT, Ktheta, units.MomentPerAngle);

   Float64 crownSlope = problem.GetSupportSlope();
   m_Numbers.Number(pDX, IDC_CROWN_SLOPE, crownSlope);
   if (!pDX->m_bSaveAndValidate)
      SetDlgItemText(IDC_CROWN_SLOPE_UNIT, EAFGetApp()->GetUnitsMode() == WBFL::EAF::UnitMode::SI ? _T("m/m") : _T("ft/ft"));

   if (pDX->m_bSaveAndValidate)
   {
      problem.SetSupportLocations(Ll, Lr);
      problem.SetHeightOfRollAxis(Hrc);
      problem.SetSupportWidth(Wcc);
      problem.SetRotationalStiffness(Ktheta);
      problem.SetSupportSlope(crownSlope);
      GetPGStableDoc()->SetHeightOfGirderBottomAboveRoadway(modelType, Hgb);
   }
}
