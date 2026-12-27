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

#include "PGStableProjectCriteria.h"
#include <PsgLib\PsgLibLib.h>
#include <PGSuperTypes.h>
#include <Units\Convert.h>
#include <PsgLib\LiftingCriteria.h>
#include <PsgLib\HaulingCriteria.h>

namespace
{
   constexpr auto crown = +WBFL::Stability::HaulingSlope::CrownSlope;
   constexpr auto super = +WBFL::Stability::HaulingSlope::Superelevation;

   bool ApplyToLifting(CPGStableModel& model, const LiftingCriteria& library)
   {
      auto problem = model.GetLiftingStabilityProblem();
      problem.SetImpact(library.ImpactUp, library.ImpactDown);
      problem.SetSupportPlacementTolerance(library.LiftingLoopTolerance);
      problem.SetLiftAngle(library.MinCableInclination);
      problem.SetCamberMultiplier(library.CamberMultiplier);
      problem.SetSweepTolerance(library.SweepTolerance);
      problem.SetSweepGrowth(0); // no sweep growth for initial lifting
      problem.SetWindLoading(library.WindLoadType, library.WindLoad);
      problem.SetYRollAxis(library.PickPointHeight);
      bool bChanged = model.SetLiftingStabilityProblem(problem);

      auto criteria = model.GetLiftingCriteria();
      criteria.MinFSf = library.FsFailure;
      criteria.MinFScr = library.FsCracking;
      criteria.CompressionCoefficient_GlobalStress = library.CompressionStressCoefficient_GlobalStress;
      criteria.CompressionCoefficient_PeakStress = library.CompressionStressCoefficient_PeakStress;
      auto& limit = criteria.GetTensionLimit();
      limit.TensionCoefficient = library.TensionStressLimitWithoutReinforcement.Coefficient;
      limit.bMaxTension = library.TensionStressLimitWithoutReinforcement.bHasMaxValue;
      limit.MaxTension = library.TensionStressLimitWithoutReinforcement.MaxValue;
      limit.TensionCoefficientWithRebar = library.TensionStressLimitWithReinforcement.Coefficient;
      bChanged |= model.SetLiftingCriteria(criteria);

      Float64 fc, frCoefficient;
      bool bComputeEc;
      model.GetLiftingMaterials(&fc, &bComputeEc, &frCoefficient);
      bChanged |= model.SetLiftingMaterials(fc, bComputeEc, library.ModulusOfRuptureCoefficient[pgsTypes::Normal]);
      return bChanged;
   }

   bool ApplyToHauling(CPGStableModel& model, const WSDOTHaulingCriteria& library)
   {
      auto problem = model.GetHaulingStabilityProblem();
      problem.SetImpactUsage(library.ImpactUsage);
      problem.SetImpact(library.ImpactUp, library.ImpactDown);
      problem.SetSupportSlope(library.RoadwayCrownSlope);
      problem.SetSuperelevation(library.RoadwaySuperelevation);
      problem.SetSupportPlacementTolerance(library.SupportPlacementTolerance);
      problem.SetSweepTolerance(library.SweepTolerance);
      problem.SetSweepGrowth(library.SweepGrowth);
      problem.SetCamberMultiplier(library.CamberMultiplier);
      problem.SetWindLoading(library.WindLoadType, library.WindLoad);
      problem.SetCentrifugalForceType(library.CentrifugalForceType);
      problem.SetVelocity(library.HaulingSpeed);
      problem.SetTurningRadius(library.TurningRadius);
      bool bChanged = model.SetHaulingStabilityProblem(problem);

      auto criteria = model.GetHaulingCriteria();
      criteria.MinFSf = library.FsFailure;
      criteria.MinFScr = library.FsCracking;
      criteria.CompressionCoefficient_GlobalStress = library.CompressionStressCoefficient_GlobalStress;
      criteria.CompressionCoefficient_PeakStress = library.CompressionStressCoefficient_PeakStress;
      auto& limit = criteria.GetTensionLimit();
      for (auto slope : { crown, super })
      {
         limit.TensionCoefficient[slope] = library.TensionStressLimitWithoutReinforcement[slope].Coefficient;
         limit.bMaxTension[slope] = library.TensionStressLimitWithoutReinforcement[slope].bHasMaxValue;
         limit.MaxTension[slope] = library.TensionStressLimitWithoutReinforcement[slope].MaxValue;
         limit.TensionCoefficientWithRebar[slope] = library.TensionStressLimitWithReinforcement[slope].Coefficient;
      }
      bChanged |= model.SetHaulingCriteria(criteria);

      Float64 fc, frCoefficient;
      bool bComputeEc;
      model.GetHaulingMaterials(&fc, &bComputeEc, &frCoefficient);
      bChanged |= model.SetHaulingMaterials(fc, bComputeEc, library.ModulusOfRuptureCoefficient[pgsTypes::Normal]);
      return bChanged;
   }

   bool ApplyToOneEndSeated(CPGStableModel& model, const WSDOTHaulingCriteria& library)
   {
      auto problem = model.GetOneEndSeatedStabilityProblem();
      problem.SetImpact(0.0, 0.0);
      problem.SetSupportSlope(library.RoadwayCrownSlope);
      problem.SetSupportPlacementTolerance(library.SupportPlacementTolerance);
      problem.SetSweepTolerance(library.SweepTolerance);
      problem.SetSweepGrowth(library.SweepGrowth);
      problem.SetCamberMultiplier(library.CamberMultiplier);
      problem.SetWindLoading(library.WindLoadType, library.WindLoad);
      bool bChanged = model.SetOneEndSeatedStabilityProblem(problem);

      auto criteria = model.GetOneEndSeatedCriteria();
      criteria.MinFSf = library.FsFailure;
      criteria.MinFScr = library.FsCracking;
      criteria.CompressionCoefficient_GlobalStress = library.CompressionStressCoefficient_GlobalStress;
      criteria.CompressionCoefficient_PeakStress = library.CompressionStressCoefficient_PeakStress;
      auto& limit = criteria.GetTensionLimit();
      limit.TensionCoefficient = library.TensionStressLimitWithoutReinforcement[crown].Coefficient;
      limit.bMaxTension = library.TensionStressLimitWithoutReinforcement[crown].bHasMaxValue;
      limit.MaxTension = library.TensionStressLimitWithoutReinforcement[crown].MaxValue;
      limit.TensionCoefficientWithRebar = library.TensionStressLimitWithReinforcement[crown].Coefficient;
      bChanged |= model.SetOneEndSeatedCriteria(criteria);

      Float64 fc, frCoefficient;
      bool bComputeEc;
      model.GetOneEndSeatedMaterials(&fc, &bComputeEc, &frCoefficient);
      bChanged |= model.SetOneEndSeatedMaterials(fc, bComputeEc, library.ModulusOfRuptureCoefficient[pgsTypes::Normal]);
      return bChanged;
   }

   template <class Problem>
   void SetTruck(Problem& problem, const PGStableHaulTruck& truck)
   {
      problem.SetHeightOfRollAxis(truck.RollCenterHeight);
      problem.SetSupportWidth(truck.AxleWidth);
      problem.SetRotationalStiffness(truck.RollStiffness);
   }
}

bool ApplyProjectCriteria(CPGStableModel& model, const LiftingCriteria& lifting, const HaulingCriteria& hauling)
{
   bool bChanged = ApplyToLifting(model, lifting);
   bChanged |= ApplyToHauling(model, hauling.WSDOT);
   bChanged |= ApplyToOneEndSeated(model, hauling.WSDOT);
   return bChanged;
}

bool ApplyHaulingTruck(CPGStableModel& model, const PGStableHaulTruck& truck)
{
   auto problem = model.GetHaulingStabilityProblem();
   SetTruck(problem, truck);
   bool bChanged = model.SetHaulingStabilityProblem(problem);

   auto criteria = model.GetHaulingCriteria();
   criteria.MaxClearSpan = truck.MaxDistanceBetweenBunkPoints;
   criteria.MaxLeadingOverhang = truck.MaxLeadingOverhang;
   criteria.MaxGirderWeight = truck.MaxGirderWeight;
   bChanged |= model.SetHaulingCriteria(criteria);

   bChanged |= model.SetHeightOfGirderBottomAboveRoadway(Hauling, truck.GirderBottomHeight);
   return bChanged;
}

bool ApplyOneEndSeatedTruck(CPGStableModel& model, const PGStableHaulTruck& truck)
{
   auto problem = model.GetOneEndSeatedStabilityProblem();
   SetTruck(problem, truck);
   bool bChanged = model.SetOneEndSeatedStabilityProblem(problem);
   bChanged |= model.SetHeightOfGirderBottomAboveRoadway(OneEndSeated, truck.GirderBottomHeight);
   return bChanged;
}
