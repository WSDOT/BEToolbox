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
#include "PGStableHaulingView.h"
#include <MFCTools\MFCTools.h>

IMPLEMENT_DYNCREATE(CPGStableHaulingView, CPGStableTruckView)

CPGStableHaulingView::CPGStableHaulingView() :
   CPGStableTruckView(CPGStableHaulingView::IDD, ModelType::Hauling, _T("Hauling"), IDH_PGSTABLE_HAULING_VIEW)
{
}

BEGIN_MESSAGE_MAP(CPGStableHaulingView, CPGStableTruckView)
   ON_BN_CLICKED(IDC_CHECK_HAULING_TENSION_MAX_SUPER, &CPGStableHaulingView::OnClickedTensionMaxSuper)
END_MESSAGE_MAP()

void CPGStableHaulingView::FillLists()
{
   CPGStableTruckView::FillLists();

   auto* pcbImpactUsage = (CComboBox*)GetDlgItem(IDC_IMPACT_USAGE);
   pcbImpactUsage->SetItemData(pcbImpactUsage->AddString(_T("Normal Crown Slope and Max. Superelevation Cases")), (DWORD_PTR)+WBFL::Stability::HaulingImpact::Both);
   pcbImpactUsage->SetItemData(pcbImpactUsage->AddString(_T("Normal Crown Slope Case Only")), (DWORD_PTR)+WBFL::Stability::HaulingImpact::NormalCrown);
   pcbImpactUsage->SetItemData(pcbImpactUsage->AddString(_T("Max. Superelevation Case Only")), (DWORD_PTR)+WBFL::Stability::HaulingImpact::MaxSuper);

   auto* pcbCFType = (CComboBox*)GetDlgItem(IDC_CF_TYPE);
   pcbCFType->SetItemData(pcbCFType->AddString(_T("Adverse")), (DWORD_PTR)+WBFL::Stability::CFType::Adverse);
   pcbCFType->SetItemData(pcbCFType->AddString(_T("Favorable")), (DWORD_PTR)+WBFL::Stability::CFType::Favorable);
}

void CPGStableHaulingView::LoadCriteria()
{
   m_HaulingCriteria = GetPGStableDoc()->GetHaulingCriteria();
}

void CPGStableHaulingView::DoDataExchange(CDataExchange* pDX)
{
   CPGStableTruckView::DoDataExchange(pDX);

   const auto& units = *EAFGetApp()->GetDisplayUnits();
   auto* pDoc = GetPGStableDoc();

   CString strHaulTruck = pDoc->GetHaulTruck();
   DDX_CBString(pDX, IDC_HAUL_TRUCK, strHaulTruck);

   WBFL::Stability::HaulingStabilityProblem problem = pDoc->GetHaulingStabilityProblem();
   ExchangeProblem(pDX, problem);

   WBFL::Stability::HaulingImpact impactUsage = problem.GetImpactUsage();
   DDX_CBItemData(pDX, IDC_IMPACT_USAGE, impactUsage);

   Float64 velocity = problem.GetVelocity();
   Float64 radius = problem.GetTurningRadius();
   WBFL::Stability::CFType cfType = problem.GetCentrifugalForceType();
   m_Numbers.UnitValue(pDX, IDC_VELOCITY, IDC_VELOCITY_UNIT, velocity, units.Velocity);
   m_Numbers.UnitValue(pDX, IDC_RADIUS, IDC_RADIUS_UNIT, radius, units.AlignmentLength, CPGStableNumbers::Limit::Positive);
   DDX_CBEnum(pDX, IDC_CF_TYPE, cfType);

   Float64 superelevation = problem.GetSuperelevation();
   m_Numbers.Number(pDX, IDC_SUPERELEVATION, superelevation);
   if (!pDX->m_bSaveAndValidate)
      SetDlgItemText(IDC_SUPERELEVATION_UNIT, EAFGetApp()->GetUnitsMode() == WBFL::EAF::UnitMode::SI ? _T("m/m") : _T("ft/ft"));

   auto strands = GetStrands();
   ExchangeFpe(pDX, strands);

   Float64 fc, frCoefficient;
   bool bComputeEc;
   pDoc->GetHaulingMaterials(&fc, &bComputeEc, &frCoefficient);
   Float64 Ec = problem.GetConcrete().GetE();
   ExchangeConcrete(pDX, fc, bComputeEc, Ec, frCoefficient);

   CString tag = GetSqrtStrengthUnit(_T("f'c"));
   DDX_Text(pDX, IDC_FR_COEFFICIENT_UNIT, tag);

   auto& criteria = m_HaulingCriteria;
   m_Numbers.Number(pDX, IDC_HAULING_FS_CRACKING, criteria.MinFScr);
   m_Numbers.Number(pDX, IDC_HAULING_FS_FAILURE, criteria.MinFSf);
   m_Numbers.UnitValue(pDX, IDC_MAX_BUNK, IDC_MAX_BUNK_UNIT, criteria.MaxClearSpan, units.SpanLength);
   m_Numbers.UnitValue(pDX, IDC_LEADING_OVERHANG, IDC_LEADING_OVERHANG_UNIT, criteria.MaxLeadingOverhang, units.SpanLength);
   m_Numbers.UnitValue(pDX, IDC_MAX_GIRDER_WEIGHT, IDC_MAX_GIRDER_WEIGHT_UNIT, criteria.MaxGirderWeight, units.GeneralForce);
   m_Numbers.Number(pDX, IDC_HAULING_GLOBAL_COMPRESSION, criteria.CompressionCoefficient_GlobalStress);
   m_Numbers.Number(pDX, IDC_HAULING_PEAK_COMPRESSION, criteria.CompressionCoefficient_PeakStress);

   auto& limit = criteria.GetTensionLimit();
   constexpr auto crown = +WBFL::Stability::HaulingSlope::CrownSlope;
   m_Numbers.UnitValue(pDX, IDC_HAULING_TENSION_CROWN, limit.TensionCoefficient[crown], units.SqrtPressure);
   DDX_Text(pDX, IDC_HAULING_TENSION_CROWN_UNIT, tag);
   DDX_Check_Bool(pDX, IDC_CHECK_HAULING_TENSION_MAX_CROWN, limit.bMaxTension[crown]);
   m_Numbers.UnitValue(pDX, IDC_HAULING_TENSION_MAX_CROWN, IDC_HAULING_TENSION_MAX_CROWN_UNIT, limit.MaxTension[crown], units.Stress);
   m_Numbers.UnitValue(pDX, IDC_HAULING_TENSION_WITH_REBAR_CROWN, limit.TensionCoefficientWithRebar[crown], units.SqrtPressure);
   DDX_Text(pDX, IDC_HAULING_TENSION_WITH_REBAR_CROWN_UNIT, tag);

   constexpr auto super = +WBFL::Stability::HaulingSlope::Superelevation;
   m_Numbers.UnitValue(pDX, IDC_HAULING_TENSION_SUPER, limit.TensionCoefficient[super], units.SqrtPressure);
   DDX_Text(pDX, IDC_HAULING_TENSION_SUPER_UNIT, tag);
   DDX_Check_Bool(pDX, IDC_CHECK_HAULING_TENSION_MAX_SUPER, limit.bMaxTension[super]);
   m_Numbers.UnitValue(pDX, IDC_HAULING_TENSION_MAX_SUPER, IDC_HAULING_TENSION_MAX_SUPER_UNIT, limit.MaxTension[super], units.Stress);
   m_Numbers.UnitValue(pDX, IDC_HAULING_TENSION_WITH_REBAR_SUPER, limit.TensionCoefficientWithRebar[super], units.SqrtPressure);
   DDX_Text(pDX, IDC_HAULING_TENSION_WITH_REBAR_SUPER_UNIT, tag);

   ExchangeTruck(pDX, ModelType::Hauling, problem); // last, because it changes the document

   if (pDX->m_bSaveAndValidate)
   {
      problem.GetConcrete().SetE(Ec);
      problem.SetImpactUsage(impactUsage);
      problem.SetVelocity(velocity);
      problem.SetTurningRadius(radius);
      problem.SetCentrifugalForceType(cfType);
      problem.SetSuperelevation(superelevation);

      pDoc->SetHaulingStabilityProblem(problem);
      pDoc->SetHaulingMaterials(fc, bComputeEc, frCoefficient);
      pDoc->SetHaulingCriteria(criteria);
      pDoc->SetStrands(pDoc->GetGirderType(), ModelType::Hauling, strands);
      pDoc->SetHaulTruck(strHaulTruck);
   }
}

std::initializer_list<int> CPGStableHaulingView::GetCriteriaControls() const
{
   static constexpr std::initializer_list<int> controls = { IDC_IMPACT_UP, IDC_IMPACT_DOWN, IDC_IMPACT_USAGE, IDC_CROWN_SLOPE, IDC_SUPERELEVATION, IDC_WIND_TYPE, IDC_WIND_PRESSURE,
      IDC_CF_TYPE, IDC_VELOCITY, IDC_RADIUS, IDC_CAMBER_MULTIPLIER, IDC_SWEEP_TOLERANCE, IDC_SWEEP_GROWTH, IDC_SUPPORT_PLACEMENT_TOLERANCE,
      IDC_HAULING_FS_CRACKING, IDC_HAULING_FS_FAILURE, IDC_HAULING_GLOBAL_COMPRESSION, IDC_HAULING_PEAK_COMPRESSION,
      IDC_HAULING_TENSION_CROWN, IDC_CHECK_HAULING_TENSION_MAX_CROWN, IDC_HAULING_TENSION_WITH_REBAR_CROWN,
      IDC_HAULING_TENSION_SUPER, IDC_CHECK_HAULING_TENSION_MAX_SUPER, IDC_HAULING_TENSION_WITH_REBAR_SUPER };
   return controls;
}

void CPGStableHaulingView::UpdateControls()
{
   CPGStableTruckView::UpdateControls();
   EnableIfChecked(IDC_CHECK_HAULING_TENSION_MAX_SUPER, IDC_HAULING_TENSION_MAX_SUPER);
}

void CPGStableHaulingView::UpdateTruckControls(const PGStableHaulTruck* pTruck)
{
   CPGStableTruckView::UpdateTruckControls(pTruck);

   EnableControls({ IDC_MAX_BUNK, IDC_LEADING_OVERHANG, IDC_MAX_GIRDER_WEIGHT }, pTruck == nullptr);
   if (pTruck)
   {
      const auto& units = *EAFGetApp()->GetDisplayUnits();
      Float64 Lmax = pTruck->MaxDistanceBetweenBunkPoints;
      Float64 MaxOH = pTruck->MaxLeadingOverhang;
      Float64 Wmax = pTruck->MaxGirderWeight;

      CDataExchange dx(this, FALSE);
      m_Numbers.UnitValue(&dx, IDC_MAX_BUNK, IDC_MAX_BUNK_UNIT, Lmax, units.SpanLength);
      m_Numbers.UnitValue(&dx, IDC_LEADING_OVERHANG, IDC_LEADING_OVERHANG_UNIT, MaxOH, units.SpanLength);
      m_Numbers.UnitValue(&dx, IDC_MAX_GIRDER_WEIGHT, IDC_MAX_GIRDER_WEIGHT_UNIT, Wmax, units.GeneralForce);
   }
}

void CPGStableHaulingView::OnClickedTensionMaxSuper()
{
   EnableIfChecked(IDC_CHECK_HAULING_TENSION_MAX_SUPER, IDC_HAULING_TENSION_MAX_SUPER);
   OnChange();
}
