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

#include "PGStableFormView.h"
#include "PGStableModel.h"
#include "PGStableNumbers.h"
#include <EAF\EAFApp.h>
#include <ReportManager\ReportManager.h>
#include <optional>

class CPGStableDoc;

/// The base of the Lifting, Hauling and Lifted from One End views. They have input on the left and a report on the right,
/// which follows the input while the user is typing.
class CPGStableReportView : public CPGStableFormView
{
	DECLARE_DYNAMIC(CPGStableReportView)

public:
#ifdef _DEBUG
	virtual void AssertValid() const override;
#ifndef _WIN32_WCE
	virtual void Dump(CDumpContext& dc) const override;
#endif
#endif

protected:
   /// lpszReportName is the name of the report in the document's report manager
	CPGStableReportView(UINT nIDTemplate, ModelType modelType, LPCTSTR lpszReportName, UINT nHelpID);
	virtual ~CPGStableReportView() = default;

   // CPGStableFormView
   virtual void OnActivateView() override;
   virtual void OnDeactivateView() override;
   virtual void RefreshReport() override;
   virtual BOOL IsDataValid() override;

   virtual void OnInitialUpdate() override;
   virtual void OnUpdate(CView* pSender, LPARAM lHint, CObject* pHint) override;

   /// Fills the lists. Called before the values are shown for the first time.
   virtual void FillLists();

   /// Gets the criteria from the document, before they are shown
   virtual void LoadCriteria() = 0;

   /// Enables the controls for the way that the values are defined, and shows the values that come from the library
   virtual void UpdateControls();

   CPGStableDoc* GetPGStableDoc() const;
   CPGStableStrands GetStrands() const;

   /// Shows or reads the values that all the problems have
   template <class Problem>
   void ExchangeProblem(CDataExchange* pDX, Problem& problem);

   /// Shows or reads the effective prestress. The largest values are shown if the strands are defined in detail.
   /// strands is changed only when the values are read and the strands are defined with the simplified dimensions.
   void ExchangeFpe(CDataExchange* pDX, CPGStableStrands& strands);

   /// Shows or reads the concrete.
   void ExchangeConcrete(CDataExchange* pDX, Float64& fc, bool& bComputeEc, Float64& Ec, Float64& frCoefficient);

   /// The unit of measure of a coefficient that is multiplied with the square root of the concrete strength
   CString GetSqrtStrengthUnit(LPCTSTR lpszStrength) const;

   void EnableControls(std::initializer_list<int> controls, bool bEnable);
   void EnableIfChecked(int nIDCCheck, int nIDC);

   CPGStableNumbers m_Numbers;

   /// The program changes the controls during the life of this object. OnChange does nothing then.
   class CUpdating
   {
   public:
      explicit CUpdating(CPGStableReportView& view) : m_View(view) { m_View.m_nUpdating++; }
      ~CUpdating() { m_View.m_nUpdating--; }
      CUpdating(const CUpdating&) = delete;
      CUpdating& operator=(const CUpdating&) = delete;

   private:
      CPGStableReportView& m_View;
   };

	DECLARE_MESSAGE_MAP()

   afx_msg void OnChange();
   afx_msg void OnChangeFc();
   afx_msg void OnUserEc();
   afx_msg void OnEditFpe();
   afx_msg void OnPrint();
   afx_msg void OnPrintDirect();
   afx_msg void OnSize(UINT nType, int cx, int cy);
   afx_msg void OnCmenuSelected(UINT id);
   afx_msg LRESULT OnCommandHelp(WPARAM, LPARAM lParam);

private:
   const ModelType m_ModelType;
   const LPCTSTR m_lpszReportName;
   const UINT m_nHelpID;
   int m_nUpdating = 0;
   std::optional<Float64> m_UserEc; ///< the user's Ec, for when the user changes from the computed Ec back to it

   std::shared_ptr<WBFL::ReportMgr::ReportSpecification> m_pRptSpec;
   std::shared_ptr<WBFL::ReportMgr::ReportBrowser> m_pBrowser; // this is the actual browser window that displays the report

   void ShowEc(Float64 Ec);
   void UpdateEc();
};

template <class Problem>
void CPGStableReportView::ExchangeProblem(CDataExchange* pDX, Problem& problem)
{
   using Limit = CPGStableNumbers::Limit;
   const auto& units = *EAFGetApp()->GetDisplayUnits();
   const bool bSI = EAFGetApp()->GetUnitsMode() == WBFL::EAF::UnitMode::SI;

   WBFL::Stability::WindLoadType windLoadType;
   Float64 windLoad;
   problem.GetWindLoading(&windLoadType, &windLoad);
   DDX_CBEnum(pDX, IDC_WIND_TYPE, windLoadType);
   if (windLoadType == WBFL::Stability::WindLoadType::Speed)
      m_Numbers.UnitValue(pDX, IDC_WIND_PRESSURE, IDC_WIND_PRESSURE_UNIT, windLoad, units.Velocity);
   else
      m_Numbers.UnitValue(pDX, IDC_WIND_PRESSURE, IDC_WIND_PRESSURE_UNIT, windLoad, units.WindPressure);

   Float64 eb, Wb;
   problem.GetAppurtenanceLoading(&eb, &Wb);
   m_Numbers.UnitValue(pDX, IDC_BRACKET_WEIGHT, IDC_BRACKET_WEIGHT_UNIT, Wb, units.ForcePerLength);
   m_Numbers.UnitValue(pDX, IDC_BRACKET_ECCENTRICITY, IDC_BRACKET_ECCENTRICITY_UNIT, eb, units.ComponentDim);

   Float64 sweepTolerance = problem.GetSweepTolerance();
   Float64 sweepGrowth = problem.GetSweepGrowth();
   Float64 supportPlacementTolerance = problem.GetSupportPlacementTolerance();
   m_Numbers.SweepTolerance(pDX, IDC_SWEEP_TOLERANCE, sweepTolerance, bSI);
   if (!pDX->m_bSaveAndValidate)
   {
      SetDlgItemText(IDC_SWEEP_TOLERANCE_LABEL, bSI ? _T("") : _T("1/"));
      SetDlgItemText(IDC_SWEEP_TOLERANCE_UNIT, bSI ? _T("mm/m") : _T("in/10 ft"));
   }
   m_Numbers.UnitValue(pDX, IDC_SWEEP_GROWTH, IDC_SWEEP_GROWTH_UNIT, sweepGrowth, units.ComponentDim);
   m_Numbers.UnitValue(pDX, IDC_SUPPORT_PLACEMENT_TOLERANCE, IDC_SUPPORT_PLACEMENT_TOLERANCE_UNIT, supportPlacementTolerance, units.ComponentDim);

   Float64 impactUp, impactDown;
   problem.GetImpact(&impactUp, &impactDown);
   m_Numbers.Percentage(pDX, IDC_IMPACT_UP, impactUp);
   m_Numbers.Percentage(pDX, IDC_IMPACT_DOWN, impactDown);

   Float64 camber = problem.GetCamber();
   Float64 camberMultiplier = problem.GetCamberMultiplier();
   Float64 lateralCamber = problem.GetLateralCamber();
   m_Numbers.UnitValue(pDX, IDC_CAMBER, IDC_CAMBER_UNIT, camber, units.ComponentDim);
   m_Numbers.Number(pDX, IDC_CAMBER_MULTIPLIER, camberMultiplier);
   m_Numbers.UnitValue(pDX, IDC_LATERAL_CAMBER, IDC_LATERAL_CAMBER_UNIT, lateralCamber, units.ComponentDim);

   if (pDX->m_bSaveAndValidate)
   {
      problem.SetWindLoading(windLoadType, windLoad);
      problem.SetAppurtenanceLoading(eb, Wb);
      problem.SetSweepTolerance(sweepTolerance);
      problem.SetSweepGrowth(sweepGrowth);
      problem.SetSupportPlacementTolerance(supportPlacementTolerance);
      problem.SetImpact(impactUp, impactDown);
      problem.SetCamber(camber);
      problem.SetCamberMultiplier(camberMultiplier);
      problem.SetLateralCamber(lateralCamber);
      problem.IncludeLateralRollAxisOffset(IsZero(lateralCamber) ? false : true);
   }
}
