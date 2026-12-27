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
#include "PGStableOneEndSeatedView.h"
#include <MFCTools\MFCTools.h>

IMPLEMENT_DYNCREATE(CPGStableOneEndSeatedView, CPGStableTruckView)

CPGStableOneEndSeatedView::CPGStableOneEndSeatedView() :
   CPGStableTruckView(CPGStableOneEndSeatedView::IDD, ModelType::OneEndSeated, _T("OneEndSeated"), IDH_PGSTABLE_ONEENDSEATED_VIEW)
{
}

BEGIN_MESSAGE_MAP(CPGStableOneEndSeatedView, CPGStableTruckView)
   ON_BN_CLICKED(IDC_COPY, &CPGStableOneEndSeatedView::OnCopy)
END_MESSAGE_MAP()

void CPGStableOneEndSeatedView::OnInitialUpdate()
{
   // One end seated is the girder on the truck with one end lifted off, so it always starts with the values for hauling. This
   // replaces the values that are saved in a file. See devdocs/PGStable.md.
   CopyInput();

   CPGStableTruckView::OnInitialUpdate();
}

void CPGStableOneEndSeatedView::LoadCriteria()
{
   m_OneEndSeatedCriteria = GetPGStableDoc()->GetOneEndSeatedCriteria();
}

void CPGStableOneEndSeatedView::DoDataExchange(CDataExchange* pDX)
{
   CPGStableTruckView::DoDataExchange(pDX);

   const auto& units = *EAFGetApp()->GetDisplayUnits();
   auto* pDoc = GetPGStableDoc();

   CString strHaulTruck = pDoc->GetOneEndSeatedHaulTruck();
   DDX_CBString(pDX, IDC_HAUL_TRUCK, strHaulTruck);

   WBFL::Stability::OneEndSeatedStabilityProblem problem = pDoc->GetOneEndSeatedStabilityProblem();
   ExchangeProblem(pDX, problem);

   Float64 ylift = problem.GetYRollLiftEnd();
   m_Numbers.UnitValue(pDX, IDC_YLIFT, IDC_YLIFT_UNIT, ylift, units.ComponentDim);

   Float64 elift = problem.GetLiftPlacementTolerance();
   m_Numbers.UnitValue(pDX, IDC_LIFT_POINT_TOLERANCE, IDC_LIFT_POINT_TOLERANCE_UNIT, elift, units.ComponentDim);

   Float64 Kadjust = problem.GetRotationalStiffnessAdjustmentFactor();
   m_Numbers.Percentage(pDX, IDC_FRACTION_OF_ROLL_STIFFNESS, Kadjust);

   auto strands = GetStrands();
   ExchangeFpe(pDX, strands);

   Float64 fc, frCoefficient;
   bool bComputeEc;
   pDoc->GetOneEndSeatedMaterials(&fc, &bComputeEc, &frCoefficient);
   Float64 Ec = problem.GetConcrete().GetE();
   ExchangeConcrete(pDX, fc, bComputeEc, Ec, frCoefficient);

   CString tag = GetSqrtStrengthUnit(_T("f'c"));
   DDX_Text(pDX, IDC_FR_COEFFICIENT_UNIT, tag);

   auto& criteria = m_OneEndSeatedCriteria;
   m_Numbers.Number(pDX, IDC_HAULING_FS_CRACKING, criteria.MinFScr);
   m_Numbers.Number(pDX, IDC_HAULING_FS_FAILURE, criteria.MinFSf);
   m_Numbers.Number(pDX, IDC_HAULING_GLOBAL_COMPRESSION, criteria.CompressionCoefficient_GlobalStress);
   m_Numbers.Number(pDX, IDC_HAULING_PEAK_COMPRESSION, criteria.CompressionCoefficient_PeakStress);

   auto& limit = criteria.GetTensionLimit();
   m_Numbers.UnitValue(pDX, IDC_HAULING_TENSION_CROWN, limit.TensionCoefficient, units.SqrtPressure);
   DDX_Text(pDX, IDC_HAULING_TENSION_CROWN_UNIT, tag);
   DDX_Check_Bool(pDX, IDC_CHECK_HAULING_TENSION_MAX_CROWN, limit.bMaxTension);
   m_Numbers.UnitValue(pDX, IDC_HAULING_TENSION_MAX_CROWN, IDC_HAULING_TENSION_MAX_CROWN_UNIT, limit.MaxTension, units.Stress);
   m_Numbers.UnitValue(pDX, IDC_HAULING_TENSION_WITH_REBAR_CROWN, limit.TensionCoefficientWithRebar, units.SqrtPressure);
   DDX_Text(pDX, IDC_HAULING_TENSION_WITH_REBAR_CROWN_UNIT, tag);

   ExchangeTruck(pDX, ModelType::OneEndSeated, problem); // last, because it changes the document

   if (pDX->m_bSaveAndValidate)
   {
      problem.GetConcrete().SetE(Ec);
      problem.SetYRollLiftEnd(ylift);
      problem.SetLiftPlacementTolerance(elift);
      problem.SetRotationalStiffnessAdjustmentFactor(Kadjust);

      pDoc->SetOneEndSeatedStabilityProblem(problem);
      pDoc->SetOneEndSeatedMaterials(fc, bComputeEc, frCoefficient);
      pDoc->SetOneEndSeatedCriteria(criteria);
      pDoc->SetStrands(pDoc->GetGirderType(), ModelType::OneEndSeated, strands);
      pDoc->SetOneEndSeatedHaulTruck(strHaulTruck);
   }
}

std::initializer_list<int> CPGStableOneEndSeatedView::GetCriteriaControls() const
{
   static constexpr std::initializer_list<int> controls = { IDC_IMPACT_UP, IDC_IMPACT_DOWN, IDC_CROWN_SLOPE, IDC_WIND_TYPE, IDC_WIND_PRESSURE, IDC_CAMBER_MULTIPLIER,
      IDC_SWEEP_TOLERANCE, IDC_SWEEP_GROWTH, IDC_SUPPORT_PLACEMENT_TOLERANCE, IDC_HAULING_FS_CRACKING, IDC_HAULING_FS_FAILURE,
      IDC_HAULING_GLOBAL_COMPRESSION, IDC_HAULING_PEAK_COMPRESSION, IDC_HAULING_TENSION_CROWN, IDC_CHECK_HAULING_TENSION_MAX_CROWN,
      IDC_HAULING_TENSION_WITH_REBAR_CROWN };
   return controls;
}

void CPGStableOneEndSeatedView::CopyInput()
{
   CPGStableDoc* pDoc = (CPGStableDoc*)GetDocument();
   const WBFL::Stability::LiftingStabilityProblem& lifting_problem = pDoc->GetLiftingStabilityProblem();
   const WBFL::Stability::HaulingStabilityProblem& hauling_problem = pDoc->GetHaulingStabilityProblem();

   auto problem = pDoc->GetOneEndSeatedStabilityProblem();

   // copy prestressing
   GirderType girderType = pDoc->GetGirderType();
   const CPGStableStrands& hauling_strands = pDoc->GetStrands(girderType, ModelType::Hauling);
   pDoc->SetStrands(girderType, ModelType::OneEndSeated, hauling_strands);

   // copy materials
   problem.SetConcrete(hauling_problem.GetConcrete());

   // copy wind loading
   WBFL::Stability::WindLoadType windType;
   Float64 windLoad;
   hauling_problem.GetWindLoading(&windType, &windLoad);
   problem.SetWindLoading(windType, windLoad);

   // copy overhang bracket
   Float64 eb, Wb;
   hauling_problem.GetAppurtenanceLoading(&eb, &Wb);
   problem.SetAppurtenanceLoading(eb, Wb);

   // copy camber
   problem.SetCamber(hauling_problem.GetCamber());
   problem.SetCamberMultiplier(hauling_problem.GetCamberMultiplier());
   problem.SetLateralCamber(hauling_problem.GetLateralCamber());
   problem.IncludeLateralRollAxisOffset(hauling_problem.IncludeLateralRollAxisOffset());

   // copy lift point
   problem.SetYRollLiftEnd(lifting_problem.GetYRollAxis());
   problem.SetLiftPlacementTolerance(lifting_problem.GetSupportPlacementTolerance());

   // copy haul truck
   pDoc->SetOneEndSeatedHaulTruck(pDoc->GetHaulTruck());
   pDoc->SetHeightOfGirderBottomAboveRoadway(ModelType::OneEndSeated, pDoc->GetHeightOfGirderBottomAboveRoadway(ModelType::Hauling));
   problem.SetYRollAxis(hauling_problem.GetYRollAxis());
   problem.SetSupportPlacementTolerance(hauling_problem.GetSupportPlacementTolerance());
   problem.SetRotationalStiffness(hauling_problem.GetRotationalStiffness());
   problem.SetSupportWidth(hauling_problem.GetSupportWidth());
   problem.SetHeightOfRollAxis(hauling_problem.GetHeightOfRollAxis());
   
   // copy sweep
   problem.SetSweepTolerance(hauling_problem.GetSweepTolerance());
   problem.SetSweepGrowth(hauling_problem.GetSweepGrowth());

   // copy support locations - use the leading truck support assuming the trailing end is hanging from a crain
   Float64 Llift1, Llift2;
   lifting_problem.GetSupportLocations(&Llift1, &Llift2);
   Float64 Lt, Ll;
   hauling_problem.GetSupportLocations(&Lt, &Ll);
   problem.SetSupportLocations(Ll, Llift1);

   // copy criteria
   const CPGStableHaulingCriteria& hauling_criteria = pDoc->GetHaulingCriteria();
   CPGStableOneEndSeatedCriteria criteria = pDoc->GetOneEndSeatedCriteria();
   criteria.MinFScr = hauling_criteria.MinFScr;
   criteria.MinFSf = hauling_criteria.MinFSf;
   criteria.AllowableCompression_GlobalStress = hauling_criteria.AllowableCompression_GlobalStress;
   criteria.AllowableCompression_PeakStress = hauling_criteria.AllowableCompression_PeakStress;
   criteria.CompressionCoefficient_GlobalStress = hauling_criteria.CompressionCoefficient_GlobalStress;
   criteria.CompressionCoefficient_PeakStress = hauling_criteria.CompressionCoefficient_PeakStress;

   const auto* pHaulingTensionStressLimit = dynamic_cast<const WBFL::Stability::CCHaulingTensionStressLimit*>(hauling_criteria.TensionStressLimit.get());
   auto* pOneEndSeatedTensionStressLimit = dynamic_cast<WBFL::Stability::CCOneEndSeatedTensionStressLimit*>(criteria.TensionStressLimit.get());
   pOneEndSeatedTensionStressLimit->Lambda = pHaulingTensionStressLimit->Lambda;
   pOneEndSeatedTensionStressLimit->TensionCoefficient = pHaulingTensionStressLimit->TensionCoefficient[+WBFL::Stability::HaulingSlope::CrownSlope];
   pOneEndSeatedTensionStressLimit->bMaxTension = pHaulingTensionStressLimit->bMaxTension[+WBFL::Stability::HaulingSlope::CrownSlope];
   pOneEndSeatedTensionStressLimit->MaxTension = pHaulingTensionStressLimit->MaxTension[+WBFL::Stability::HaulingSlope::CrownSlope];
   pOneEndSeatedTensionStressLimit->AllowableTension = pHaulingTensionStressLimit->AllowableTension[+WBFL::Stability::HaulingSlope::CrownSlope];
   pOneEndSeatedTensionStressLimit->bWithRebarLimit = pHaulingTensionStressLimit->bWithRebarLimit[+WBFL::Stability::HaulingSlope::CrownSlope];
   pOneEndSeatedTensionStressLimit->TensionCoefficientWithRebar = pHaulingTensionStressLimit->TensionCoefficientWithRebar[+WBFL::Stability::HaulingSlope::CrownSlope];
   pOneEndSeatedTensionStressLimit->AllowableTensionWithRebar = pHaulingTensionStressLimit->AllowableTensionWithRebar[+WBFL::Stability::HaulingSlope::CrownSlope];

   pDoc->SetOneEndSeatedCriteria(criteria);

   pDoc->SetOneEndSeatedStabilityProblem(problem);
}

void CPGStableOneEndSeatedView::OnCopy()
{
   CopyInput();
   OnActivateView(); // shows the copied values
}
