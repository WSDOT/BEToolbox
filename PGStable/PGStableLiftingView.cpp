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
#include "PGStableDoc.h"
#include "PGStableLiftingView.h"
#include <MFCTools\MFCTools.h>

IMPLEMENT_DYNCREATE(CPGStableLiftingView, CPGStableReportView)

CPGStableLiftingView::CPGStableLiftingView() :
   CPGStableReportView(CPGStableLiftingView::IDD, ModelType::Lifting, _T("Lifting"), IDH_PGSTABLE_LIFTING_VIEW)
{
}

BEGIN_MESSAGE_MAP(CPGStableLiftingView, CPGStableReportView)
   ON_BN_CLICKED(IDC_CHECK_LIFTING_TENSION_MAX, &CPGStableLiftingView::OnClickedLiftingTensionMax)
END_MESSAGE_MAP()

void CPGStableLiftingView::LoadCriteria()
{
   m_LiftingCriteria = GetPGStableDoc()->GetLiftingCriteria();
}

void CPGStableLiftingView::DoDataExchange(CDataExchange* pDX)
{
   CPGStableReportView::DoDataExchange(pDX);

   const auto& units = *EAFGetApp()->GetDisplayUnits();
   auto* pDoc = GetPGStableDoc();

   WBFL::Stability::LiftingStabilityProblem problem = pDoc->GetLiftingStabilityProblem();
   ExchangeProblem(pDX, problem);

   Float64 L;
   problem.GetSupportLocations(&L, &L);
   m_Numbers.UnitValue(pDX, IDC_LIFT, IDC_LIFT_UNIT, L, units.SpanLength, CPGStableNumbers::Limit::ZeroOrMore);

   Float64 liftAngle = problem.GetLiftAngle();
   m_Numbers.UnitValue(pDX, IDC_LIFT_ANGLE, IDC_LIFT_ANGLE_UNIT, liftAngle, units.Angle, CPGStableNumbers::Limit::Positive);
   m_Numbers.CheckRange(pDX, IDC_LIFT_ANGLE, liftAngle, 0.0, PI_OVER_2 + 1.0e-9, _T("The lift angle can't be more than 90 degrees from the horizontal."));

   Float64 Yra = problem.GetYRollAxis();
   m_Numbers.UnitValue(pDX, IDC_YRA, IDC_YRA_UNIT, Yra, units.ComponentDim);

   auto strands = GetStrands();
   ExchangeFpe(pDX, strands);

   Float64 fci, frCoefficient;
   bool bComputeEci;
   pDoc->GetLiftingMaterials(&fci, &bComputeEci, &frCoefficient);
   Float64 Eci = problem.GetConcrete().GetE();
   ExchangeConcrete(pDX, fci, bComputeEci, Eci, frCoefficient);

   CString tag = GetSqrtStrengthUnit(_T("f'ci"));
   DDX_Text(pDX, IDC_FR_COEFFICIENT_UNIT, tag);

   auto& criteria = m_LiftingCriteria;
   m_Numbers.Number(pDX, IDC_LIFTING_FS_CRACKING, criteria.MinFScr);
   m_Numbers.Number(pDX, IDC_LIFTING_FS_FAILURE, criteria.MinFSf);
   m_Numbers.Number(pDX, IDC_LIFTING_GLOBAL_COMPRESSION, criteria.CompressionCoefficient_GlobalStress);
   m_Numbers.Number(pDX, IDC_LIFTING_PEAK_COMPRESSION, criteria.CompressionCoefficient_PeakStress);

   auto& limit = criteria.GetTensionLimit();
   m_Numbers.UnitValue(pDX, IDC_LIFTING_TENSION, limit.TensionCoefficient, units.SqrtPressure);
   DDX_Text(pDX, IDC_LIFTING_TENSION_UNIT, tag);
   DDX_Check_Bool(pDX, IDC_CHECK_LIFTING_TENSION_MAX, limit.bMaxTension);
   m_Numbers.UnitValue(pDX, IDC_LIFTING_TENSION_MAX, IDC_LIFTING_TENSION_MAX_UNIT, limit.MaxTension, units.Stress);
   m_Numbers.UnitValue(pDX, IDC_LIFTING_TENSION_WITH_REBAR, limit.TensionCoefficientWithRebar, units.SqrtPressure);
   DDX_Text(pDX, IDC_LIFTING_TENSION_WITH_REBAR_UNIT, tag);

   if (pDX->m_bSaveAndValidate)
   {
      problem.GetConcrete().SetE(Eci);
      problem.SetSupportLocations(L, L);
      problem.SetLiftAngle(liftAngle);
      problem.SetYRollAxis(Yra);

      pDoc->SetLiftingStabilityProblem(problem);
      pDoc->SetLiftingMaterials(fci, bComputeEci, frCoefficient);
      pDoc->SetLiftingCriteria(criteria);
      pDoc->SetStrands(pDoc->GetGirderType(), ModelType::Lifting, strands);
   }
}

void CPGStableLiftingView::UpdateControls()
{
   CPGStableReportView::UpdateControls();

   // The user can always enter the camber. The other values come from the project criteria, if there are any.
   EnableControls({ IDC_IMPACT_UP, IDC_IMPACT_DOWN, IDC_LIFT_ANGLE, IDC_WIND_TYPE, IDC_WIND_PRESSURE, IDC_CAMBER_MULTIPLIER, IDC_YRA, IDC_SWEEP_TOLERANCE,
      IDC_SUPPORT_PLACEMENT_TOLERANCE, IDC_LIFTING_FS_CRACKING, IDC_LIFTING_FS_FAILURE, IDC_LIFTING_GLOBAL_COMPRESSION, IDC_LIFTING_PEAK_COMPRESSION,
      IDC_LIFTING_TENSION, IDC_CHECK_LIFTING_TENSION_MAX, IDC_LIFTING_TENSION_WITH_REBAR }, GetPGStableDoc()->GetCriteria() == gs_strCriteria);
   EnableIfChecked(IDC_CHECK_LIFTING_TENSION_MAX, IDC_LIFTING_TENSION_MAX);
}

void CPGStableLiftingView::OnClickedLiftingTensionMax()
{
   EnableIfChecked(IDC_CHECK_LIFTING_TENSION_MAX, IDC_LIFTING_TENSION_MAX);
   OnChange();
}
