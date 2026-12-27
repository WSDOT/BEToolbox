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

#include "pch.h"
#include <CppUnitTest.h>
#include "..\PGStable\PGStableProjectCriteria.h"
#include <PsgLib\PsgLibLib.h>
#include <PGSuperTypes.h>
#include <Units\Convert.h>
#include <PsgLib\LiftingCriteria.h>
#include <PsgLib\HaulingCriteria.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using WBFL::Stability::HaulingSlope;

namespace BEToolboxUnitTests
{
   namespace
   {
      constexpr auto Crown = +HaulingSlope::CrownSlope;
      constexpr auto Super = +HaulingSlope::Superelevation;

      // Every value is different, so a value that goes to the wrong place is found
      LiftingCriteria CreateLiftingCriteria()
      {
         LiftingCriteria lifting;
         lifting.ImpactUp = 0.01;
         lifting.ImpactDown = 0.02;
         lifting.LiftingLoopTolerance = 0.03;
         lifting.MinCableInclination = 1.04;
         lifting.CamberMultiplier = 1.05;
         lifting.SweepTolerance = 0.0005;
         lifting.WindLoadType = WBFL::Stability::WindLoadType::Pressure;
         lifting.WindLoad = 60;
         lifting.PickPointHeight = 0.07;
         lifting.FsFailure = 1.8;
         lifting.FsCracking = 1.09;
         lifting.CompressionStressCoefficient_GlobalStress = 0.61;
         lifting.CompressionStressCoefficient_PeakStress = 0.62;
         lifting.TensionStressLimitWithoutReinforcement.Coefficient = 130;
         lifting.TensionStressLimitWithoutReinforcement.bHasMaxValue = true;
         lifting.TensionStressLimitWithoutReinforcement.MaxValue = 1.4e6;
         lifting.TensionStressLimitWithReinforcement.Coefficient = 150;
         lifting.ModulusOfRuptureCoefficient = { 160, 161, 162 };
         return lifting;
      }

      HaulingCriteria CreateHaulingCriteria()
      {
         HaulingCriteria hauling;
         auto& wsdot = hauling.WSDOT;
         wsdot.ImpactUsage = WBFL::Stability::HaulingImpact::Both;
         wsdot.ImpactUp = 0.21;
         wsdot.ImpactDown = 0.22;
         wsdot.RoadwayCrownSlope = 0.023;
         wsdot.RoadwaySuperelevation = 0.064;
         wsdot.SupportPlacementTolerance = 0.025;
         wsdot.SweepTolerance = 0.0026;
         wsdot.SweepGrowth = 0.027;
         wsdot.CamberMultiplier = 1.35;
         wsdot.WindLoadType = WBFL::Stability::WindLoadType::Pressure;
         wsdot.WindLoad = 280;
         wsdot.CentrifugalForceType = WBFL::Stability::CFType::Adverse;
         wsdot.HaulingSpeed = 2.9;
         wsdot.TurningRadius = 300;
         wsdot.FsFailure = 1.31;
         wsdot.FsCracking = 1.32;
         wsdot.CompressionStressCoefficient_GlobalStress = 0.63;
         wsdot.CompressionStressCoefficient_PeakStress = 0.64;
         wsdot.TensionStressLimitWithoutReinforcement[Crown].Coefficient = 350;
         wsdot.TensionStressLimitWithoutReinforcement[Crown].bHasMaxValue = true;
         wsdot.TensionStressLimitWithoutReinforcement[Crown].MaxValue = 3.6e6;
         wsdot.TensionStressLimitWithoutReinforcement[Super].Coefficient = 370;
         wsdot.TensionStressLimitWithoutReinforcement[Super].bHasMaxValue = false;
         wsdot.TensionStressLimitWithoutReinforcement[Super].MaxValue = 3.8e6;
         wsdot.TensionStressLimitWithReinforcement[Crown].Coefficient = 390;
         wsdot.TensionStressLimitWithReinforcement[Super].Coefficient = 400;
         wsdot.ModulusOfRuptureCoefficient = { 410, 411, 412 };
         return hauling;
      }

      template <class Problem>
      void CheckProblem(const Problem& problem, Float64 up, Float64 down, Float64 placement, Float64 sweep, Float64 growth, Float64 wind, Float64 camberMultiplier)
      {
         Assert::AreEqual(camberMultiplier, problem.GetCamberMultiplier());
         Float64 impactUp, impactDown;
         problem.GetImpact(&impactUp, &impactDown);
         Assert::AreEqual(up, impactUp);
         Assert::AreEqual(down, impactDown);
         Assert::AreEqual(placement, problem.GetSupportPlacementTolerance());
         Assert::AreEqual(sweep, problem.GetSweepTolerance());
         Assert::AreEqual(growth, problem.GetSweepGrowth());
         WBFL::Stability::WindLoadType type;
         Float64 load;
         problem.GetWindLoading(&type, &load);
         Assert::IsTrue(type == WBFL::Stability::WindLoadType::Pressure);
         Assert::AreEqual(wind, load);
      }

      template <class Criteria>
      void CheckFactors(const Criteria& criteria, Float64 failure, Float64 cracking, Float64 global, Float64 peak)
      {
         Assert::AreEqual(failure, criteria.MinFSf);
         Assert::AreEqual(cracking, criteria.MinFScr);
         Assert::AreEqual(global, criteria.CompressionCoefficient_GlobalStress);
         Assert::AreEqual(peak, criteria.CompressionCoefficient_PeakStress);
      }
   }

   TEST_CLASS(TestPGStableProjectCriteria)
   {
   public:
      TEST_METHOD(Lifting_UsesLiftingCriteria)
      {
         CPGStableModel model;
         Assert::IsTrue(ApplyProjectCriteria(model, CreateLiftingCriteria(), CreateHaulingCriteria()));

         const auto& problem = model.GetLiftingStabilityProblem();
         CheckProblem(problem, 0.01, 0.02, 0.03, 0.0005, 0, 60, 1.05);
         Assert::AreEqual(1.04, problem.GetLiftAngle());
         Assert::AreEqual(0.07, problem.GetYRollAxis());

         auto criteria = model.GetLiftingCriteria();
         CheckFactors(criteria, 1.8, 1.09, 0.61, 0.62);
         const auto& limit = criteria.GetTensionLimit();
         Assert::AreEqual(130.0, limit.TensionCoefficient);
         Assert::IsTrue(limit.bMaxTension);
         Assert::AreEqual(1.4e6, limit.MaxTension);
         Assert::AreEqual(150.0, limit.TensionCoefficientWithRebar);
      }

      TEST_METHOD(Hauling_UsesHaulingCriteria)
      {
         CPGStableModel model;
         ApplyProjectCriteria(model, CreateLiftingCriteria(), CreateHaulingCriteria());

         const auto& problem = model.GetHaulingStabilityProblem();
         CheckProblem(problem, 0.21, 0.22, 0.025, 0.0026, 0.027, 280, 1.35);
         Assert::IsTrue(problem.GetImpactUsage() == WBFL::Stability::HaulingImpact::Both);
         Assert::IsTrue(problem.GetCentrifugalForceType() == WBFL::Stability::CFType::Adverse);
         Assert::AreEqual(0.023, problem.GetSupportSlope());
         Assert::AreEqual(0.064, problem.GetSuperelevation());
         Assert::AreEqual(2.9, problem.GetVelocity());
         Assert::AreEqual(300.0, problem.GetTurningRadius());

         auto criteria = model.GetHaulingCriteria();
         CheckFactors(criteria, 1.31, 1.32, 0.63, 0.64);
         const auto& limit = criteria.GetTensionLimit();
         Assert::AreEqual(350.0, limit.TensionCoefficient[Crown]);
         Assert::AreEqual(370.0, limit.TensionCoefficient[Super]);
         Assert::IsTrue(limit.bMaxTension[Crown]);
         Assert::IsFalse(limit.bMaxTension[Super]);
         Assert::AreEqual(3.6e6, limit.MaxTension[Crown]);
         Assert::AreEqual(3.8e6, limit.MaxTension[Super]);
         Assert::AreEqual(390.0, limit.TensionCoefficientWithRebar[Crown]);
         Assert::AreEqual(400.0, limit.TensionCoefficientWithRebar[Super]);
      }

      TEST_METHOD(OneEndSeated_UsesHaulingCriteriaAtCrownWithoutImpact)
      {
         CPGStableModel model;
         ApplyProjectCriteria(model, CreateLiftingCriteria(), CreateHaulingCriteria());

         const auto& problem = model.GetOneEndSeatedStabilityProblem();
         CheckProblem(problem, 0, 0, 0.025, 0.0026, 0.027, 280, 1.35);
         Assert::AreEqual(0.023, problem.GetSupportSlope());

         auto criteria = model.GetOneEndSeatedCriteria();
         CheckFactors(criteria, 1.31, 1.32, 0.63, 0.64);
         const auto& limit = criteria.GetTensionLimit();
         Assert::AreEqual(350.0, limit.TensionCoefficient);
         Assert::IsTrue(limit.bMaxTension);
         Assert::AreEqual(3.6e6, limit.MaxTension);
         Assert::AreEqual(390.0, limit.TensionCoefficientWithRebar);
      }

      // The library keeps the value when the user turns the maximum off. It was still used for one end seated.
      TEST_METHOD(OneEndSeated_MaximumTensionIsOff)
      {
         auto hauling = CreateHaulingCriteria();
         hauling.WSDOT.TensionStressLimitWithoutReinforcement[Crown].bHasMaxValue = false;
         CPGStableModel model;
         ApplyProjectCriteria(model, CreateLiftingCriteria(), hauling);
         auto criteria = model.GetOneEndSeatedCriteria();
         Assert::IsFalse(criteria.GetTensionLimit().bMaxTension);
      }

      TEST_METHOD(ModulusOfRupture_OnlyTheCoefficientChanges)
      {
         CPGStableModel model;
         model.SetLiftingMaterials(41e6, false, 1);
         model.SetHaulingMaterials(52e6, true, 2);
         model.SetOneEndSeatedMaterials(63e6, false, 3);
         ApplyProjectCriteria(model, CreateLiftingCriteria(), CreateHaulingCriteria());

         Float64 fc, fr;
         bool bComputeEc;
         model.GetLiftingMaterials(&fc, &bComputeEc, &fr);
         Assert::IsTrue(fc == 41e6 && !bComputeEc && fr == 160);
         model.GetHaulingMaterials(&fc, &bComputeEc, &fr);
         Assert::IsTrue(fc == 52e6 && bComputeEc && fr == 410);
         model.GetOneEndSeatedMaterials(&fc, &bComputeEc, &fr);
         Assert::IsTrue(fc == 63e6 && !bComputeEc && fr == 410);
      }

      TEST_METHOD(SameCriteriaAgain_ModelDoesNotChange)
      {
         CPGStableModel model;
         Assert::IsTrue(ApplyProjectCriteria(model, CreateLiftingCriteria(), CreateHaulingCriteria()));
         Assert::IsFalse(ApplyProjectCriteria(model, CreateLiftingCriteria(), CreateHaulingCriteria()));
      }

      TEST_METHOD(HaulTruck)
      {
         const PGStableHaulTruck truck{ 1.1, 0.6, 1.8, 4.5e6, 40, 5, 9e5 };
         CPGStableModel model;
         const auto oneEndSeated = model.GetOneEndSeatedStabilityProblem();
         Assert::IsTrue(ApplyHaulingTruck(model, truck));
         Assert::IsFalse(ApplyHaulingTruck(model, truck));

         const auto& hauling = model.GetHaulingStabilityProblem();
         Assert::AreEqual(1.1, model.GetHeightOfGirderBottomAboveRoadway(Hauling));
         Assert::AreNotEqual(1.1, model.GetHeightOfGirderBottomAboveRoadway(OneEndSeated));
         Assert::AreEqual(0.6, hauling.GetHeightOfRollAxis());
         Assert::AreEqual(1.8, hauling.GetSupportWidth());
         Assert::AreEqual(4.5e6, hauling.GetRotationalStiffness());
         Assert::AreEqual(40.0, model.GetHaulingCriteria().MaxClearSpan);
         Assert::AreEqual(5.0, model.GetHaulingCriteria().MaxLeadingOverhang);
         Assert::AreEqual(9e5, model.GetHaulingCriteria().MaxGirderWeight);
         Assert::IsTrue(oneEndSeated == model.GetOneEndSeatedStabilityProblem());

         Assert::IsTrue(ApplyOneEndSeatedTruck(model, truck));
         const auto& problem = model.GetOneEndSeatedStabilityProblem();
         Assert::AreEqual(0.6, problem.GetHeightOfRollAxis());
         Assert::AreEqual(1.8, problem.GetSupportWidth());
         Assert::AreEqual(4.5e6, problem.GetRotationalStiffness());
         Assert::AreEqual(1.1, model.GetHeightOfGirderBottomAboveRoadway(OneEndSeated));
      }
   };
}
