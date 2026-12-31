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

#include "PGStableModel.h"
#include "PGStableLrfdEdition.h"
#include "PGStablePersistence.h"
#include <LRFD\ConcreteUtil.h>
#include <System\Checks.h>
#include <Units\Convert.h>
#include <MathEx.h>
#include <cmath>
#include <memory>

using namespace WBFL::Stability;
using WBFL::System::Read;
using WBFL::System::ReadEnum;
using WBFL::Units::ConvertToSysUnits;
using WBFL::Units::Measure;

namespace
{
   /// The properties at one end of a girder section
   struct Face
   {
      Float64 Ag, Ixx, Iyy, Ixy = 0, Xleft, Ytop, Hg, Wtf, Wbf;
      Point TL, TR, BL, BR; ///< stress points, if the user defines them
   };

   Face GetFace(const Girder& girder, IndexType sectIdx, Section section)
   {
      Face f;
      girder.GetSectionProperties(sectIdx, section, &f.Ag, &f.Ixx, &f.Iyy, &f.Ixy, &f.Xleft, &f.Ytop, &f.Hg, &f.Wtf, &f.Wbf);
      girder.GetStressPoints(sectIdx, section, &f.TL, &f.TR, &f.BL, &f.BR);
      return f;
   }

   Float64 GetHeight(const Girder& girder, Float64 X)
   {
      Float64 Ag, Ixx, Iyy, Ixy, Xleft, Ytop, Hg, Wtf, Wbf;
      girder.GetSectionProperties(X, &Ag, &Ixx, &Iyy, &Ixy, &Xleft, &Ytop, &Hg, &Wtf, &Wbf);
      return Hg;
   }

   /// Converts a distance from the top or the bottom of the girder to girder section coordinates
   Float64 GetElevation(Float64 Y, int measure, Float64 Hg)
   {
      return measure == TOP_STRANDS ? -Y : Y - Hg;
   }

   /// The stability library compares numbers with a tolerance of 0.00001. That is too much for the sweep tolerance.
   template <class Problem>
   bool SetProblem(Problem& problem, const Problem& newProblem)
   {
      const bool bChanged = problem != newProblem || problem.GetSweepTolerance() != newProblem.GetSweepTolerance();
      problem = newProblem;
      return bChanged;
   }

   template <class T>
   bool Set(T& value, const T& newValue)
   {
      const bool bChanged = !(value == newValue);
      value = newValue;
      return bChanged;
   }

   bool IsPositive(Float64 value) { return 0 < value && std::isfinite(value); }
   bool IsZeroOrMore(Float64 value) { return 0 <= value && std::isfinite(value); }
}

CPGStableModel::CPGStableModel()
{
   const PGStableLrfd::LatestEdition edition; // to compute Ec

   auto inches = [](Float64 value) { return ConvertToSysUnits(value, Measure::Inch); };
   auto feet = [](Float64 value) { return ConvertToSysUnits(value, Measure::Feet); };

   const Float64 Wtf = inches(42);
   const Float64 Ytop = inches(36.6 - 72); // want neg because we are in section coordinates
   m_Girder[Prismatic].AddSection(feet(100), ConvertToSysUnits(767, Measure::Inch2), ConvertToSysUnits(545894, Measure::Inch4), ConvertToSysUnits(37634, Measure::Inch4), 0.0,
      Wtf / 2, Ytop, inches(72), Wtf, inches(26));
   m_Girder[Nonprismatic] = m_Girder[Prismatic];

   const Float64 density = ConvertToSysUnits(0.155, Measure::KipPerFeet3); // without rebar (used to compute Ec)
   const Float64 densityWithRebar = ConvertToSysUnits(0.165, Measure::KipPerFeet3); // including allowance for rebar (used for computing dead load)
   m_LiftingFrCoefficient = ConvertToSysUnits(0.24, Measure::SqrtKSI);
   m_HaulingFrCoefficient = m_LiftingFrCoefficient;
   m_OneEndSeatedFrCoefficient = m_LiftingFrCoefficient;

   auto initConcrete = [&](auto& problem, Float64 fc)
   {
      WBFL::Materials::SimpleConcrete concrete;
      concrete.SetDensity(density);
      concrete.SetDensityForWeight(densityWithRebar);
      concrete.SetFc(fc);
      concrete.SetE(WBFL::LRFD::ConcreteUtil::ModE(concrete.GetType(), fc, density, false/*ignore LRFD range checks*/));
      concrete.SetFlexureFr(ConvertToSysUnits(0.24 * sqrt(fc), Measure::KSI)); // the analysis computes it again
      problem.SetConcrete(concrete);
      problem.SetRebarYieldStrength(ConvertToSysUnits(60.0, Measure::KSI));

      problem.SetCamber(0.0);
      problem.SetLateralCamber(0.0);
      problem.IncludeLateralRollAxisOffset(false);
      problem.SetSweepTolerance(inches(0.125) / feet(10.0));
      problem.SetImpact(0, 0);
   };

   initConcrete(m_LiftingStabilityProblem, ConvertToSysUnits(5.5, Measure::KSI));
   m_LiftingStabilityProblem.SetSupportPlacementTolerance(inches(0.25));
   m_LiftingStabilityProblem.SetSupportLocations(feet(3), feet(3));
   m_LiftingStabilityProblem.SetLiftAngle(PI_OVER_2);
   m_LiftingStabilityProblem.SetYRollAxis(0.0);

   auto initTruck = [&](auto& problem)
   {
      initConcrete(problem, ConvertToSysUnits(7.0, Measure::KSI));
      problem.SetSupportLocations(feet(5), feet(5));
      problem.SetSupportPlacementTolerance(inches(1.0));
      problem.SetRotationalStiffness(ConvertToSysUnits(40500., Measure::KipInchPerRadian));
      problem.SetSupportSlope(0.02);
      problem.SetSupportWidth(inches(72.));
      problem.SetHeightOfRollAxis(inches(24.));
   };

   initTruck(m_HaulingStabilityProblem);
   m_HaulingStabilityProblem.SetSuperelevation(0.06);
   m_HaulingStabilityProblem.SetImpactUsage(HaulingImpact::NormalCrown);
   m_HaulingStabilityProblem.SetVelocity(0);
   m_HaulingStabilityProblem.SetTurningRadius(feet(100));

   initTruck(m_OneEndSeatedStabilityProblem);

   m_HaulingHgb = inches(72.0);
   m_OneEndSeatedHgb = m_HaulingHgb;

   // A new document starts without tension stress limits. The user enters them or chooses project criteria.
   m_LiftingCriteria.GetTensionLimit() = CPGStableLiftingCriteria::TensionLimit();
   m_LiftingCriteria.GetTensionLimit().bMaxTension = true;
   m_HaulingCriteria.GetTensionLimit() = CPGStableHaulingCriteria::TensionLimit();
   m_HaulingCriteria.GetTensionLimit().bMaxTension[+HaulingSlope::CrownSlope] = true;
   m_OneEndSeatedCriteria.GetTensionLimit() = CPGStableOneEndSeatedCriteria::TensionLimit();
   m_OneEndSeatedCriteria.GetTensionLimit().bMaxTension = true;

   for (auto girderType : { Prismatic, Nonprismatic })
   {
      for (auto& strands : m_Strands[girderType])
         MapSimplifiedToExactStrandLocations(strands, m_Girder[girderType]);
   }
}

std::optional<std::_tstring> CPGStableModel::FindError(ModelType modelType) const
{
   const auto& girder = m_Girder[m_GirderType];
   for (IndexType sectIdx = 0; sectIdx < girder.GetSectionCount(); sectIdx++)
   {
      if (!IsPositive(girder.GetSectionLength(sectIdx)))
         return _T("The length of every girder section must be more than zero.");

      for (auto section : { Section::Start, Section::End })
      {
         const auto f = GetFace(girder, sectIdx, section);
         if (!IsPositive(f.Ag) || !IsPositive(f.Ixx) || !IsPositive(f.Iyy) || !IsPositive(f.Hg))
            return _T("The height, area and moments of inertia of the girder must be more than zero.");

         if (!IsPositive(f.Ixx*f.Iyy - f.Ixy*f.Ixy))
            return _T("The product of inertia of the girder, Ixy, is too large for its moments of inertia.");

         if (!IsZeroOrMore(f.Wtf) || !IsZeroOrMore(f.Wbf))
            return _T("The width of a girder flange can't be less than zero.");
      }
   }

   const Float64 L = girder.GetGirderLength();
   for (const auto& [X, P] : girder.GetAdditionalLoads())
   {
      if (!::InRange(0.0, X, L))
         return _T("The point loads must be between the ends of the girder.");
   }

   auto findProblemError = [&](const auto& problem, bool bComputeEc) -> std::optional<std::_tstring>
   {
      Float64 Ll, Lr;
      problem.GetSupportLocations(&Ll, &Lr);
      if (!IsZeroOrMore(Ll) || !IsZeroOrMore(Lr) || L <= Ll + Lr)
         return _T("The girder must be supported at two different locations between its ends.");

      if (!IsPositive(problem.GetConcrete().GetFc()))
         return _T("The concrete strength must be more than zero.");

      if (!bComputeEc && !IsPositive(problem.GetConcrete().GetE()))
         return _T("The modulus of elasticity of the concrete must be more than zero.");

      if (bComputeEc && (!IsPositive(problem.GetConcrete().GetDensity()) || !IsPositive(m_K1) || !IsPositive(m_K2)))
         return _T("The unit weight of the concrete, K1 and K2 must be more than zero to compute the modulus of elasticity.");

      return std::nullopt;
   };

   // one end seated uses the setting for hauling, like the analysis
   auto error = modelType == Lifting ? findProblemError(m_LiftingStabilityProblem, m_bComputeEci) : modelType == Hauling ? findProblemError(m_HaulingStabilityProblem, m_bComputeEc) : findProblemError(m_OneEndSeatedStabilityProblem, m_bComputeEc);
   if (error)
      return error;

   if (modelType == Lifting && (!IsPositive(m_LiftingStabilityProblem.GetLiftAngle()) || !::IsLE(m_LiftingStabilityProblem.GetLiftAngle(), PI_OVER_2)))
      return _T("The lift angle must be more than 0 and not more than 90 degrees from the horizontal.");

   if (modelType == Hauling && !IsPositive(m_HaulingStabilityProblem.GetTurningRadius()))
      return _T("The turning radius must be more than zero.");

   const auto& strands = m_Strands[m_GirderType][modelType];
   if (!IsZeroOrMore(strands.XferLength) || L < strands.XferLength)
      return _T("The prestress transfer length must be between zero and the length of the girder.");

   // One section can be extended past the ends of the girder
   if (strands.strandMethod == CPGStableStrands::Simplified && 1 < girder.GetSectionCount())
   {
      auto isOnGirder = [L](Float64 X, int measure) { const Float64 x = measure == FRACTION ? X * L : X; return ::InRange(0.0, x, L); };
      if (!isOnGirder(strands.Xh1, strands.Xh1Measure) || !isOnGirder(strands.Xh2, strands.Xh2Measure) || !isOnGirder(strands.Xh3, strands.Xh3Measure) || !isOnGirder(strands.Xh4, strands.Xh4Measure))
         return _T("The harping points must be between the ends of the girder.");
   }

   return std::nullopt;
}

template <class Problem>
Float64 CPGStableModel::UpdateConcrete(Problem& problem,bool bComputeEc,Float64 frCoefficient) const
{
   const PGStableLrfd::LatestEdition edition;
   auto concrete = problem.GetConcrete();
   const Float64 fc = concrete.GetFc();
   if (bComputeEc)
   {
      Float64 Ec = WBFL::LRFD::ConcreteUtil::ModE(concrete.GetType(), fc, concrete.GetDensity(), false/*ignore LRFD range checks*/);
      Ec *= WBFL::LRFD::ConcreteUtil::GetEcCorrectionFactor(m_K1, m_K2);

      concrete.SetE(Ec);
   }

   const Float64 lambda = WBFL::LRFD::ConcreteUtil::ComputeConcreteDensityModificationFactor(concrete.GetType(), concrete.GetDensity(), false, 0, 0);
   concrete.SetLambda(lambda);
   concrete.SetFlexureFr(lambda * WBFL::LRFD::ConcreteUtil::ModRupture(fc, frCoefficient));

   problem.SetConcrete(concrete);
   return fc;
}

template <class Problem>
void CPGStableModel::AddAnalysisPoints(Problem& problem) const
{
   const Float64 L = m_Girder[m_GirderType].GetGirderLength();
   problem.ClearAnalysisPoints();
   const int n = 10;
   for (int i = 0; i <= n; i++)
      problem.AddAnalysisPoint(std::make_unique<AnalysisPoint>(i*L/n));
}

template <class Problem>
void CPGStableModel::AddTransferPoints(Problem& problem,ModelType modelType) const
{
   const Float64 L = m_Girder[m_GirderType].GetGirderLength();
   Float64 Ll, Lr;
   problem.GetSupportLocations(&Ll, &Lr);

   // The supports are analysis points already
   const Float64 XferLength = m_Strands[m_GirderType][modelType].XferLength;
   if (!IsEqual(Ll, XferLength))
      problem.AddAnalysisPoint(std::make_unique<AnalysisPoint>(XferLength));

   if (!IsEqual(Lr, XferLength))
      problem.AddAnalysisPoint(std::make_unique<AnalysisPoint>(L - XferLength));
}

template <class Problem>
void CPGStableModel::ApplyRollAxis(Problem& problem,Float64 Hgb) const
{
   // location of roll axis relative to the top of girder
   problem.SetYRollAxis(-(GetFace(m_Girder[m_GirderType], 0, Section::Start).Hg + Hgb) + problem.GetHeightOfRollAxis());
}

template <class Problem>
void CPGStableModel::ApplyStrands(Problem& problem,ModelType modelType) const
{
   const auto& strands = m_Strands[m_GirderType][modelType];
   const auto& girder = m_Girder[m_GirderType];
   const Float64 L = girder.GetGirderLength();

   problem.ClearFpe();
   if (strands.strandMethod == CPGStableStrands::Simplified)
   {
      problem.AdjustForXferLength(true);
      problem.SetXferLength(strands.XferLength, L);

      const auto locations = GetSimplifiedStrandLocations(strands, girder);
      const auto& hp = locations.HarpPoints;
      for (auto [X, Yharped] : { std::pair(0.0, hp.front().second), hp[0], hp[1], hp[2], hp[3], std::pair(L, hp.back().second) })
      {
         problem.AddFpe(_T("Straight"), X, strands.FpeStraight, locations.Xps, locations.YpsStraight);
         problem.AddFpe(_T("Harped"), X, strands.FpeHarped, locations.Xps, Yharped);
         problem.AddFpe(_T("Temporary"), X, strands.FpeTemp, locations.Xps, locations.YpsTemp);
      }
   }
   else
   {
      for (const auto& fpe : strands.m_vFpe)
      {
         if (::InRange(0.0, fpe.X, L))
         {
            const Float64 Hg = GetHeight(girder, fpe.X);
            problem.AddFpe(_T("Straight"), fpe.X, fpe.FpeStraight, fpe.XpsStraight, GetElevation(fpe.YpsStraight, fpe.YpsStraightMeasure, Hg));
            problem.AddFpe(_T("Harped"), fpe.X, fpe.FpeHarped, fpe.XpsHarped, GetElevation(fpe.YpsHarped, fpe.YpsHarpedMeasure, Hg));
            problem.AddFpe(_T("Temporary"), fpe.X, fpe.FpeTemp, fpe.XpsTemp, GetElevation(fpe.YpsTemp, fpe.YpsTempMeasure, Hg));
         }
      }
   }
}

LiftingResults CPGStableModel::GetLiftingResults() const
{
   return GetLiftingCheckArtifact().GetLiftingResults();
}

HaulingResults CPGStableModel::GetHaulingResults() const
{
   return GetHaulingCheckArtifact().GetHaulingResults();
}

OneEndSeatedResults CPGStableModel::GetOneEndSeatedResults() const
{
   return GetOneEndSeatedCheckArtifact().GetOneEndSeatedResults();
}

LiftingCheckArtifact CPGStableModel::GetLiftingCheckArtifact() const
{
   PRECONDITION(!FindError(Lifting));

   auto& problem = m_LiftingStabilityProblem;
   const Float64 fci = UpdateConcrete(problem, m_bComputeEci, m_LiftingFrCoefficient);

   AddAnalysisPoints(problem);

   // when the lifting cables are inclined, the moment diagram due to the horizontal component of the lift force
   // jumps from zero to some value at the lift point. We need to add analysis points just outside of the lift
   // point to capture the effect of the jump. There isn't anything outside of a lift point at the end of the girder.
   const bool bAddExtraLiftPointAnalysisPoints = !IsEqual(problem.GetLiftAngle(), PI_OVER_2);
   const Float64 offset = ConvertToSysUnits(0.001, Measure::Feet);
   const Float64 L = m_Girder[m_GirderType].GetGirderLength();
   Float64 Ll, Lr;
   problem.GetSupportLocations(&Ll, &Lr);

   if (bAddExtraLiftPointAnalysisPoints && offset <= Ll)
      problem.AddAnalysisPoint(std::make_unique<AnalysisPoint>(Ll - offset));

   problem.AddAnalysisPoint(std::make_unique<AnalysisPoint>(Ll));
   problem.AddAnalysisPoint(std::make_unique<AnalysisPoint>(L - Lr));

   if (bAddExtraLiftPointAnalysisPoints && offset <= Lr)
      problem.AddAnalysisPoint(std::make_unique<AnalysisPoint>(L - Lr + offset));

   AddTransferPoints(problem, Lifting);
   ApplyStrands(problem, Lifting);

   // Don't use longitudinal rebar for higher tensile stress unless the input says so
   const bool bUseRebar = DoUseTensileLongRebar();
   if (bUseRebar)
      problem.SetMaxCoverToUseHigherTensionStressLimit(m_LongitudinalRebarData.MaxCoverToUseHigherTensionStressLimit);

   auto criteria = m_LiftingCriteria;
   criteria.AllowableCompression_GlobalStress = -criteria.CompressionCoefficient_GlobalStress*fci;
   criteria.AllowableCompression_PeakStress   = -criteria.CompressionCoefficient_PeakStress*fci;

   auto& limit = criteria.GetTensionLimit();
   limit.Lambda = problem.GetConcrete().GetLambda();
   limit.bWithRebarLimit = bUseRebar;
   limit.AllowableTension = limit.Lambda*limit.TensionCoefficient*sqrt(fci);
   if (limit.bMaxTension)
      limit.AllowableTension = Min(limit.AllowableTension, limit.MaxTension);
   limit.AllowableTensionWithRebar = limit.Lambda*limit.TensionCoefficientWithRebar*sqrt(fci);

   return StabilityEngineer().CheckLifting(&m_Girder[m_GirderType], &problem, criteria);
}

HaulingCheckArtifact CPGStableModel::GetHaulingCheckArtifact() const
{
   PRECONDITION(!FindError(Hauling));

   auto& problem = m_HaulingStabilityProblem;
   const Float64 fc = UpdateConcrete(problem, m_bComputeEc, m_HaulingFrCoefficient);

   AddAnalysisPoints(problem);
   const Float64 L = m_Girder[m_GirderType].GetGirderLength();
   Float64 Ll, Lr;
   problem.GetSupportLocations(&Ll, &Lr);
   problem.AddAnalysisPoint(std::make_unique<AnalysisPoint>(Ll));
   problem.AddAnalysisPoint(std::make_unique<AnalysisPoint>(L - Lr));
   AddTransferPoints(problem, Hauling);

   ApplyRollAxis(problem, m_HaulingHgb);
   ApplyStrands(problem, Hauling);

   const bool bUseRebar = DoUseTensileLongRebar();
   if (bUseRebar)
      problem.SetMaxCoverToUseHigherTensionStressLimit(m_LongitudinalRebarData.MaxCoverToUseHigherTensionStressLimit);

   auto criteria = m_HaulingCriteria;
   criteria.AllowableCompression_GlobalStress = -criteria.CompressionCoefficient_GlobalStress*fc;
   criteria.AllowableCompression_PeakStress = -criteria.CompressionCoefficient_PeakStress*fc;

   auto& limit = criteria.GetTensionLimit();
   limit.Lambda = problem.GetConcrete().GetLambda();
   limit.bWithRebarLimit.fill(bUseRebar);

   constexpr auto crown = +HaulingSlope::CrownSlope;
   limit.AllowableTension[crown] = limit.Lambda*limit.TensionCoefficient[crown]*sqrt(fc);
   if (limit.bMaxTension[crown])
      limit.AllowableTension[crown] = Min(limit.AllowableTension[crown], limit.MaxTension[crown]);
   limit.AllowableTensionWithRebar[crown] = limit.Lambda*limit.TensionCoefficientWithRebar[crown]*sqrt(fc);

   // at the maximum superelevation the limit is the modulus of rupture
   constexpr auto super = +HaulingSlope::Superelevation;
   limit.AllowableTension[super] = problem.GetConcrete().GetFlexureFr();
   limit.TensionCoefficient[super] = m_HaulingFrCoefficient;
   limit.bMaxTension[super] = false;
   limit.AllowableTensionWithRebar[super] = limit.AllowableTension[super];
   limit.TensionCoefficientWithRebar[super] = m_HaulingFrCoefficient;

   return StabilityEngineer().CheckHauling(&m_Girder[m_GirderType], &problem, criteria);
}

OneEndSeatedCheckArtifact CPGStableModel::GetOneEndSeatedCheckArtifact() const
{
   PRECONDITION(!FindError(OneEndSeated));

   auto& problem = m_OneEndSeatedStabilityProblem;
   // One end seated is the girder on the truck with one end lifted off, so it uses hauling's choice to compute Ec
   const Float64 fc = UpdateConcrete(problem, m_bComputeEc, m_OneEndSeatedFrCoefficient);

   AddAnalysisPoints(problem);
   const Float64 L = m_Girder[m_GirderType].GetGirderLength();
   Float64 Ll, Lr;
   problem.GetSupportLocations(&Ll, &Lr);
   problem.AddAnalysisPoint(std::make_unique<AnalysisPoint>(Ll));
   problem.AddAnalysisPoint(std::make_unique<AnalysisPoint>(L - Lr));
   AddTransferPoints(problem, OneEndSeated);

   ApplyRollAxis(problem, m_OneEndSeatedHgb);
   ApplyStrands(problem, OneEndSeated);

   const bool bUseRebar = DoUseTensileLongRebar();
   if (bUseRebar)
      problem.SetMaxCoverToUseHigherTensionStressLimit(m_LongitudinalRebarData.MaxCoverToUseHigherTensionStressLimit);

   auto criteria = m_OneEndSeatedCriteria;
   criteria.AllowableCompression_GlobalStress = -criteria.CompressionCoefficient_GlobalStress*fc;
   criteria.AllowableCompression_PeakStress = -criteria.CompressionCoefficient_PeakStress*fc;

   auto& limit = criteria.GetTensionLimit();
   limit.Lambda = problem.GetConcrete().GetLambda();
   limit.bWithRebarLimit = bUseRebar;
   limit.AllowableTension = limit.Lambda*limit.TensionCoefficient*sqrt(fc);
   if (limit.bMaxTension)
      limit.AllowableTension = Min(limit.AllowableTension, limit.MaxTension);
   limit.AllowableTensionWithRebar = limit.Lambda*limit.TensionCoefficientWithRebar*sqrt(fc);

   return StabilityEngineer().CheckOneEndSeated(&m_Girder[m_GirderType], &problem, criteria);
}

CPGStableModel::StrandLocations CPGStableModel::GetSimplifiedStrandLocations(const CPGStableStrands& strands,const Girder& girder)
{
   const Float64 L = girder.GetGirderLength();
   const auto start = GetFace(girder, 0, Section::Start);

   StrandLocations locations;
   locations.Xps = start.Xleft + strands.ex;
   locations.YpsStraight = GetElevation(strands.Ys, strands.YsMeasure, start.Hg);
   locations.YpsTemp = GetElevation(strands.Yt, strands.YtMeasure, start.Hg);

   auto harpPoint = [&](Float64 X, int Xmeasure, Float64 Y, int Ymeasure)
   {
      if (Xmeasure == FRACTION)
         X *= L;
      return std::pair(X, GetElevation(Y, Ymeasure, GetHeight(girder, X)));
   };
   locations.HarpPoints = { harpPoint(strands.Xh1, strands.Xh1Measure, strands.Yh1, strands.Yh1Measure),
                            harpPoint(strands.Xh2, strands.Xh2Measure, strands.Yh2, strands.Yh2Measure),
                            harpPoint(strands.Xh3, strands.Xh3Measure, strands.Yh3, strands.Yh3Measure),
                            harpPoint(strands.Xh4, strands.Xh4Measure, strands.Yh4, strands.Yh4Measure) };
   return locations;
}

void CPGStableModel::MapSimplifiedToExactStrandLocations(CPGStableStrands& strands,const Girder& girder)
{
   PRECONDITION(strands.strandMethod == CPGStableStrands::Simplified);

   const Float64 L = girder.GetGirderLength();
   const Float64 Xps = GetFace(girder, 0, Section::Start).Xleft + strands.ex;

   strands.m_vFpe.clear();
   auto add = [&](Float64 X, int Xmeasure, Float64 Yh, int YhMeasure)
   {
      if (Xmeasure == FRACTION)
         X *= L;
      strands.m_vFpe.insert(CPGStableFpe(X, strands.FpeStraight, Xps, strands.Ys, strands.YsMeasure, strands.FpeHarped, Xps, Yh, YhMeasure, strands.FpeTemp, Xps, strands.Yt, strands.YtMeasure));
   };
   add(0.0, DISTANCE, strands.Yh1, strands.Yh1Measure);
   add(strands.Xh1, strands.Xh1Measure, strands.Yh1, strands.Yh1Measure);
   add(strands.Xh2, strands.Xh2Measure, strands.Yh2, strands.Yh2Measure);
   add(strands.Xh3, strands.Xh3Measure, strands.Yh3, strands.Yh3Measure);
   add(strands.Xh4, strands.Xh4Measure, strands.Yh4, strands.Yh4Measure);
   add(L, DISTANCE, strands.Yh4, strands.Yh4Measure);
}

bool CPGStableModel::SetConcreteType(WBFL::Materials::ConcreteType type)
{
   if (GetConcreteType() == type)
      return false;

   m_LiftingStabilityProblem.GetConcrete().SetType(type);
   m_HaulingStabilityProblem.GetConcrete().SetType(type);
   m_OneEndSeatedStabilityProblem.GetConcrete().SetType(type);
   return true;
}

WBFL::Materials::ConcreteType CPGStableModel::GetConcreteType() const
{
   return m_LiftingStabilityProblem.GetConcrete().GetType();
}

bool CPGStableModel::SetDensity(Float64 density)
{
   if (GetDensity() == density)
      return false;

   m_LiftingStabilityProblem.GetConcrete().SetDensity(density);
   m_HaulingStabilityProblem.GetConcrete().SetDensity(density);
   m_OneEndSeatedStabilityProblem.GetConcrete().SetDensity(density);
   return true;
}

Float64 CPGStableModel::GetDensity() const
{
   return m_LiftingStabilityProblem.GetConcrete().GetDensity();
}

bool CPGStableModel::SetDensityWithRebar(Float64 density)
{
   if (GetDensityWithRebar() == density)
      return false;

   m_LiftingStabilityProblem.GetConcrete().SetDensityForWeight(density);
   m_HaulingStabilityProblem.GetConcrete().SetDensityForWeight(density);
   m_OneEndSeatedStabilityProblem.GetConcrete().SetDensityForWeight(density);
   return true;
}

Float64 CPGStableModel::GetDensityWithRebar() const
{
   return m_LiftingStabilityProblem.GetConcrete().GetDensityForWeight();
}

bool CPGStableModel::SetGirderType(GirderType girderType)
{
   return Set(m_GirderType, girderType);
}

GirderType CPGStableModel::GetGirderType() const
{
   return m_GirderType;
}

bool CPGStableModel::SetStressPointType(int stressPointType)
{
   return Set(m_StressPointType, stressPointType);
}

int CPGStableModel::GetStressPointType() const
{
   return m_StressPointType;
}

namespace
{
   void CopyLayoutOfLifting(const CPGStableStrands& lifting, CPGStableStrands& strands)
   {
      // A file can have simplified strands for lifting and detailed ones for hauling. The girder tab uses one method for all of them,
      // but until the user changes something there, the prestress of the other method would be lost.
      if (strands.strandMethod == lifting.strandMethod)
         strands.CopyLayout(lifting);
      else
         strands.XferLength = lifting.XferLength;
   }
}

bool CPGStableModel::SetStrands(GirderType girderType,ModelType modelType,const CPGStableStrands& strands)
{
   auto& modelStrands = m_Strands[girderType];
   auto newStrands = strands;
   if (modelType != Lifting)
      CopyLayoutOfLifting(modelStrands[Lifting], newStrands);

   if (!Set(modelStrands[modelType], newStrands))
      return false;

   if (modelType == Lifting)
      ShareStrandLayout(girderType);
   else if (newStrands.strandMethod == CPGStableStrands::Simplified)
      MapSimplifiedToExactStrandLocations(modelStrands[modelType], m_Girder[girderType]);

   return true;
}

void CPGStableModel::ShareStrandLayout(GirderType girderType)
{
   auto& strands = m_Strands[girderType];
   for (auto modelType : { Lifting, Hauling, OneEndSeated })
   {
      if (modelType != Lifting)
         CopyLayoutOfLifting(strands[Lifting], strands[modelType]);

      if (strands[modelType].strandMethod == CPGStableStrands::Simplified)
         MapSimplifiedToExactStrandLocations(strands[modelType], m_Girder[girderType]);
   }
}

const CPGStableStrands& CPGStableModel::GetStrands(GirderType girderType,ModelType modelType) const
{
   return m_Strands[girderType][modelType];
}

bool CPGStableModel::SetGirder(GirderType girderType,const Girder& girder)
{
   PRECONDITION(0 < girder.GetSectionCount());

   // The rebar data provider isn't the user's input. It is made again every time the girder's view is read.
   Girder previous = m_Girder[girderType];
   previous.SetAlternateTensStressDataProvider(girder.GetAlternateTensStressDataProvider());

   // The stability library compares numbers with a tolerance of 0.00001. That is too much for moments of inertia.
   bool bChanged = previous != girder;
   for (IndexType i = 0; !bChanged && i < girder.GetSectionCount(); i++)
   {
      for (auto section : { Section::Start, Section::End })
      {
         const auto a = GetFace(previous, i, section), b = GetFace(girder, i, section);
         bChanged |= a.Ag != b.Ag || a.Ixx != b.Ixx || a.Iyy != b.Iyy || a.Ixy != b.Ixy;
      }
   }

   m_Girder[girderType] = girder;
   return bChanged;
}

const Girder& CPGStableModel::GetGirder(GirderType girderType) const
{
   return m_Girder[girderType];
}

bool CPGStableModel::SetLiftingStabilityProblem(const LiftingStabilityProblem& problem)
{
   return SetProblem(m_LiftingStabilityProblem, problem);
}

const LiftingStabilityProblem& CPGStableModel::GetLiftingStabilityProblem() const
{
   return m_LiftingStabilityProblem;
}

bool CPGStableModel::SetHaulingStabilityProblem(const HaulingStabilityProblem& problem)
{
   return SetProblem(m_HaulingStabilityProblem, problem);
}

const HaulingStabilityProblem& CPGStableModel::GetHaulingStabilityProblem() const
{
   return m_HaulingStabilityProblem;
}

bool CPGStableModel::SetOneEndSeatedStabilityProblem(const OneEndSeatedStabilityProblem& problem)
{
   return SetProblem(m_OneEndSeatedStabilityProblem, problem);
}

const OneEndSeatedStabilityProblem& CPGStableModel::GetOneEndSeatedStabilityProblem() const
{
   return m_OneEndSeatedStabilityProblem;
}

bool CPGStableModel::CopyHaulingToOneEndSeated()
{
   const auto& lifting_problem = m_LiftingStabilityProblem;
   const auto& hauling_problem = m_HaulingStabilityProblem;

   auto problem = m_OneEndSeatedStabilityProblem;

   // copy prestressing
   bool bChanged = SetStrands(m_GirderType, OneEndSeated, m_Strands[m_GirderType][Hauling]);

   // copy materials
   problem.SetConcrete(hauling_problem.GetConcrete());

   // copy wind loading
   WindLoadType windType;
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

   // copy the values of the haul truck
   bChanged |= Set(m_OneEndSeatedHgb, m_HaulingHgb);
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
   const CPGStableHaulingCriteria& hauling_criteria = m_HaulingCriteria;
   CPGStableOneEndSeatedCriteria criteria = m_OneEndSeatedCriteria;
   criteria.MinFScr = hauling_criteria.MinFScr;
   criteria.MinFSf = hauling_criteria.MinFSf;
   criteria.AllowableCompression_GlobalStress = hauling_criteria.AllowableCompression_GlobalStress;
   criteria.AllowableCompression_PeakStress = hauling_criteria.AllowableCompression_PeakStress;
   criteria.CompressionCoefficient_GlobalStress = hauling_criteria.CompressionCoefficient_GlobalStress;
   criteria.CompressionCoefficient_PeakStress = hauling_criteria.CompressionCoefficient_PeakStress;

   const auto* pHaulingTensionStressLimit = dynamic_cast<const CCHaulingTensionStressLimit*>(hauling_criteria.TensionStressLimit.get());
   auto* pOneEndSeatedTensionStressLimit = dynamic_cast<CCOneEndSeatedTensionStressLimit*>(criteria.TensionStressLimit.get());
   pOneEndSeatedTensionStressLimit->Lambda = pHaulingTensionStressLimit->Lambda;
   pOneEndSeatedTensionStressLimit->TensionCoefficient = pHaulingTensionStressLimit->TensionCoefficient[+HaulingSlope::CrownSlope];
   pOneEndSeatedTensionStressLimit->bMaxTension = pHaulingTensionStressLimit->bMaxTension[+HaulingSlope::CrownSlope];
   pOneEndSeatedTensionStressLimit->MaxTension = pHaulingTensionStressLimit->MaxTension[+HaulingSlope::CrownSlope];
   pOneEndSeatedTensionStressLimit->AllowableTension = pHaulingTensionStressLimit->AllowableTension[+HaulingSlope::CrownSlope];
   pOneEndSeatedTensionStressLimit->bWithRebarLimit = pHaulingTensionStressLimit->bWithRebarLimit[+HaulingSlope::CrownSlope];
   pOneEndSeatedTensionStressLimit->TensionCoefficientWithRebar = pHaulingTensionStressLimit->TensionCoefficientWithRebar[+HaulingSlope::CrownSlope];
   pOneEndSeatedTensionStressLimit->AllowableTensionWithRebar = pHaulingTensionStressLimit->AllowableTensionWithRebar[+HaulingSlope::CrownSlope];

   bChanged |= SetOneEndSeatedCriteria(criteria);
   bChanged |= SetOneEndSeatedStabilityProblem(problem);
   return bChanged;
}

bool CPGStableModel::SetLiftingCriteria(const CPGStableLiftingCriteria& criteria)
{
   return Set(m_LiftingCriteria, criteria);
}

const CPGStableLiftingCriteria& CPGStableModel::GetLiftingCriteria() const
{
   return m_LiftingCriteria;
}

bool CPGStableModel::SetHaulingCriteria(const CPGStableHaulingCriteria& criteria)
{
   return Set(m_HaulingCriteria, criteria);
}

const CPGStableHaulingCriteria& CPGStableModel::GetHaulingCriteria() const
{
   return m_HaulingCriteria;
}

bool CPGStableModel::SetOneEndSeatedCriteria(const CPGStableOneEndSeatedCriteria& criteria)
{
   return Set(m_OneEndSeatedCriteria, criteria);
}

const CPGStableOneEndSeatedCriteria& CPGStableModel::GetOneEndSeatedCriteria() const
{
   return m_OneEndSeatedCriteria;
}

Float64 CPGStableModel::GetK1() const
{
   return m_K1;
}

bool CPGStableModel::SetK1(Float64 k1)
{
   return Set(m_K1, k1);
}

Float64 CPGStableModel::GetK2() const
{
   return m_K2;
}

bool CPGStableModel::SetK2(Float64 k2)
{
   return Set(m_K2, k2);
}

void CPGStableModel::GetLiftingMaterials(Float64* pFci,bool* pbComputeEci,Float64* pFrCoefficient) const
{
   *pFci = m_LiftingStabilityProblem.GetConcrete().GetFc();
   *pbComputeEci = m_bComputeEci;
   *pFrCoefficient = m_LiftingFrCoefficient;
}

bool CPGStableModel::SetLiftingMaterials(Float64 fci,bool bComputeEci,Float64 frCoefficient)
{
   const bool bChanged = m_LiftingStabilityProblem.GetConcrete().GetFc() != fci || m_bComputeEci != bComputeEci || m_LiftingFrCoefficient != frCoefficient;
   m_LiftingStabilityProblem.GetConcrete().SetFc(fci);
   m_bComputeEci = bComputeEci;
   m_LiftingFrCoefficient = frCoefficient;
   return bChanged;
}

void CPGStableModel::GetHaulingMaterials(Float64* pFc,bool* pbComputeEc,Float64* pFrCoefficient) const
{
   *pFc = m_HaulingStabilityProblem.GetConcrete().GetFc();
   *pbComputeEc = m_bComputeEc;
   *pFrCoefficient = m_HaulingFrCoefficient;
}

bool CPGStableModel::SetHaulingMaterials(Float64 fc,bool bComputeEc,Float64 frCoefficient)
{
   const bool bChanged = m_HaulingStabilityProblem.GetConcrete().GetFc() != fc || m_bComputeEc != bComputeEc || m_HaulingFrCoefficient != frCoefficient;
   m_HaulingStabilityProblem.GetConcrete().SetFc(fc);
   m_bComputeEc = bComputeEc;
   m_HaulingFrCoefficient = frCoefficient;
   return bChanged;
}

void CPGStableModel::GetOneEndSeatedMaterials(Float64* pFc,bool* pbComputeEc,Float64* pFrCoefficient) const
{
   *pFc = m_OneEndSeatedStabilityProblem.GetConcrete().GetFc();
   *pbComputeEc = m_bComputeEcOneEndSeated;
   *pFrCoefficient = m_OneEndSeatedFrCoefficient;
}

bool CPGStableModel::SetOneEndSeatedMaterials(Float64 fc,bool bComputeEc,Float64 frCoefficient)
{
   const bool bChanged = m_OneEndSeatedStabilityProblem.GetConcrete().GetFc() != fc || m_bComputeEcOneEndSeated != bComputeEc || m_OneEndSeatedFrCoefficient != frCoefficient;
   m_OneEndSeatedStabilityProblem.GetConcrete().SetFc(fc);
   m_bComputeEcOneEndSeated = bComputeEc;
   m_OneEndSeatedFrCoefficient = frCoefficient;
   return bChanged;
}

Float64 CPGStableModel::GetHeightOfGirderBottomAboveRoadway(ModelType modelType) const
{
   PRECONDITION(modelType != Lifting);
   return modelType == Hauling ? m_HaulingHgb : m_OneEndSeatedHgb;
}

bool CPGStableModel::SetHeightOfGirderBottomAboveRoadway(ModelType modelType,Float64 Hgb)
{
   PRECONDITION(modelType != Lifting);
   return Set(modelType == Hauling ? m_HaulingHgb : m_OneEndSeatedHgb, Hgb);
}

bool CPGStableModel::SetPGStableLongitudinalRebarData(const CPGStableLongitudinalRebarData& rData)
{
   return Set(m_LongitudinalRebarData, rData);
}

const CPGStableLongitudinalRebarData& CPGStableModel::GetPGStableLongitudinalRebarData() const
{
   return m_LongitudinalRebarData;
}

void CPGStableModel::GetStrandProfiles(const CPGStableStrands& strands,const Girder& girder,Profile* pvStraight,Profile* pvHarped,Profile* pvTemp) const
{
   pvStraight->clear();
   pvHarped->clear();
   pvTemp->clear();

   const Float64 Lg = girder.GetGirderLength();
   if (strands.strandMethod == CPGStableStrands::Simplified)
   {
      const auto locations = GetSimplifiedStrandLocations(strands, girder);
      *pvStraight = { { 0.0, locations.YpsStraight }, { Lg, locations.YpsStraight } };
      *pvTemp = { { 0.0, locations.YpsTemp }, { Lg, locations.YpsTemp } };

      pvHarped->emplace_back(0.0, locations.HarpPoints.front().second);
      pvHarped->insert(pvHarped->end(), locations.HarpPoints.begin(), locations.HarpPoints.end());
      pvHarped->emplace_back(Lg, locations.HarpPoints.back().second);
   }
   else
   {
      auto add = [&](Float64 X, const CPGStableFpe& fpe)
      {
         const Float64 Hg = GetHeight(girder, fpe.X);
         pvStraight->emplace_back(X, GetElevation(fpe.YpsStraight, fpe.YpsStraightMeasure, Hg));
         pvHarped->emplace_back(X, GetElevation(fpe.YpsHarped, fpe.YpsHarpedMeasure, Hg));
         pvTemp->emplace_back(X, GetElevation(fpe.YpsTemp, fpe.YpsTempMeasure, Hg));
      };

      // ignore all fpe values that aren't on the girder, and extend the first and last one to the ends of the girder
      const CPGStableFpe* pLast = nullptr;
      for (const auto& fpe : strands.m_vFpe)
      {
         if (!::InRange(0.0, fpe.X, Lg))
            continue;

         if (pLast == nullptr)
            add(0.0, fpe);

         add(fpe.X, fpe);
         pLast = &fpe;
      }

      if (pLast)
         add(Lg, *pLast);
   }
}

bool CPGStableModel::DoUseTensileLongRebar() const
{
   // Use of long rebar for tension began in 10th edition (although we can use in previous), and girders need to be prismatic and defined by a library entry
   if (m_GirderType != Prismatic)
      return false;

   return m_Girder[Prismatic].GetAlternateTensStressDataProvider() != nullptr; // there is one if the girder is from a library
}

/////////////////////////////////////////////////////////////////////////////////////////////////
// File

namespace
{
   using namespace PGStablePersistence;

   constexpr Float64 ModelVersion = 4.0;
   constexpr Float64 GirderVersion = 3.0;
   constexpr Float64 FaceVersion = 2.0;

   // These two versions have the camber multiplier. The version before them is written when the multiplier is 1, so earlier
   // versions of the program can still open most files.
   constexpr Float64 ProblemVersion = 7.0;
   constexpr Float64 OneEndSeatedProblemVersion = 2.0;

   template <class Problem>
   Float64 GetProblemVersion(const Problem& problem, Float64 currentVersion)
   {
      return problem.GetCamberMultiplier() == 1.0 ? currentVersion - 1 : currentVersion;
   }

   void SavePoint(WBFL::System::IStructuredSave* pSave, LPCTSTR name, const Point& point)
   {
      pSave->BeginUnit(name, 1.0);
      pSave->Property(_T("X"), point.X());
      pSave->Property(_T("Y"), point.Y());
      pSave->EndUnit();
   }

   Point LoadPoint(WBFL::System::IStructuredLoad* pLoad, LPCTSTR name)
   {
      Point point;
      BeginUnit(pLoad, name, 1.0);
      point.X() = ReadNumber(pLoad, _T("X"));
      point.Y() = ReadNumber(pLoad, _T("Y"));
      EndUnit(pLoad);
      return point;
   }

   void SaveFace(WBFL::System::IStructuredSave* pSave, LPCTSTR name, const Face& face, bool bStressPoints)
   {
      pSave->BeginUnit(name, FaceVersion);
      pSave->Property(_T("Ag"), face.Ag);
      pSave->Property(_T("Ix"), face.Ixx);
      pSave->Property(_T("Iy"), face.Iyy);
      pSave->Property(_T("Ixy"), face.Ixy); // added in version 2
      pSave->Property(_T("Xleft"), face.Xleft); // added in version 2
      pSave->Property(_T("Ytop"), face.Ytop); // changed from "Yt" to "Ytop" in version 2
      pSave->Property(_T("Hg"), face.Hg);
      pSave->Property(_T("Wtf"), face.Wtf);
      pSave->Property(_T("Wbf"), face.Wbf);
      if (bStressPoints)
      {
         // added in version 2
         pSave->BeginUnit(_T("StressPoints"), 1.0);
         SavePoint(pSave, _T("TopLeft"), face.TL);
         SavePoint(pSave, _T("TopRight"), face.TR);
         SavePoint(pSave, _T("BottomLeft"), face.BL);
         SavePoint(pSave, _T("BottomRight"), face.BR);
         pSave->EndUnit(); // StressPoints
      }
      pSave->EndUnit();
   }

   Face LoadFace(WBFL::System::IStructuredLoad* pLoad, LPCTSTR name, bool bStressPoints)
   {
      Face face;
      const auto version = BeginUnit(pLoad, name, FaceVersion);
      face.Ag = ReadNumber(pLoad, _T("Ag"));
      face.Ixx = ReadNumber(pLoad, _T("Ix"));
      face.Iyy = ReadNumber(pLoad, _T("Iy"));
      if (version < 2)
      {
         face.Ytop = ReadNumber(pLoad, _T("Yt"));
      }
      else
      {
         face.Ixy = ReadNumber(pLoad, _T("Ixy"));
         face.Xleft = ReadNumber(pLoad, _T("Xleft"));
         face.Ytop = ReadNumber(pLoad, _T("Ytop"));
      }
      face.Hg = ReadNumber(pLoad, _T("Hg"));
      face.Wtf = ReadNumber(pLoad, _T("Wtf"));
      face.Wbf = ReadNumber(pLoad, _T("Wbf"));
      if (version < 2)
         face.Xleft = face.Wtf / 2; // these girders were symmetric

      if (bStressPoints)
      {
         BeginUnit(pLoad, _T("StressPoints"), 1.0);
         face.TL = LoadPoint(pLoad, _T("TopLeft"));
         face.TR = LoadPoint(pLoad, _T("TopRight"));
         face.BL = LoadPoint(pLoad, _T("BottomLeft"));
         face.BR = LoadPoint(pLoad, _T("BottomRight"));
         EndUnit(pLoad); // StressPoints
      }
      EndUnit(pLoad);
      return face;
   }

   // The next four pairs read and write properties that are next to each other for lifting, hauling and one end seated

   template <class Problem>
   void SaveCamber(WBFL::System::IStructuredSave* pSave, const Problem& problem)
   {
      pSave->Property(_T("Camber"), problem.GetCamber());
      if (problem.GetCamberMultiplier() != 1.0)
         pSave->Property(_T("CamberMultiplier"), problem.GetCamberMultiplier());
      pSave->Property(_T("LateralCamber"), problem.GetLateralCamber());
   }

   template <class Problem>
   void LoadCamber(WBFL::System::IStructuredLoad* pLoad, bool bMultiplier, bool bLateralCamber, Problem& problem)
   {
      problem.SetCamber(ReadNumber(pLoad, _T("Camber")));
      problem.SetCamberMultiplier(bMultiplier ? ReadNumber(pLoad, _T("CamberMultiplier")) : 1.0);
      if (bLateralCamber)
         problem.SetLateralCamber(ReadNumber(pLoad, _T("LateralCamber")));

      // isn't in the file, because it always depends on the lateral camber
      problem.IncludeLateralRollAxisOffset(!IsZero(problem.GetLateralCamber()));
   }

   template <class Problem>
   void SaveTolerances(WBFL::System::IStructuredSave* pSave, const Problem& problem)
   {
      pSave->Property(_T("SweepTolerance"), problem.GetSweepTolerance());
      pSave->Property(_T("SweepGrowth"), problem.GetSweepGrowth());
      pSave->Property(_T("SupportPlacementTolerance"), problem.GetSupportPlacementTolerance());
   }

   template <class Problem>
   void LoadTolerances(WBFL::System::IStructuredLoad* pLoad, bool bSweepGrowth, Problem& problem)
   {
      problem.SetSweepTolerance(ReadNumber(pLoad, _T("SweepTolerance")));
      if (bSweepGrowth)
         problem.SetSweepGrowth(ReadNumber(pLoad, _T("SweepGrowth")));
      problem.SetSupportPlacementTolerance(ReadNumber(pLoad, _T("SupportPlacementTolerance")));
   }

   template <class Problem>
   void SaveImpact(WBFL::System::IStructuredSave* pSave, const Problem& problem)
   {
      Float64 up, down;
      problem.GetImpact(&up, &down);
      pSave->Property(_T("ImpactUp"), up);
      pSave->Property(_T("ImpactDown"), down);
   }

   template <class Problem>
   void LoadImpact(WBFL::System::IStructuredLoad* pLoad, Problem& problem)
   {
      const auto up = ReadNumber(pLoad, _T("ImpactUp"));
      const auto down = ReadNumber(pLoad, _T("ImpactDown"));
      problem.SetImpact(up, down);
   }

   template <class Problem>
   void SaveLoads(WBFL::System::IStructuredSave* pSave, const Problem& problem)
   {
      WindLoadType type;
      Float64 load;
      problem.GetWindLoading(&type, &load);
      pSave->Property(_T("WindLoadType"), static_cast<Int32>(+type));
      pSave->Property(_T("WindLoad"), load);

      Float64 eb, Wb;
      problem.GetAppurtenanceLoading(&eb, &Wb);
      pSave->Property(_T("BracketEccentricity"), eb);
      pSave->Property(_T("BracketWeight"), Wb);
   }

   template <class Problem>
   void LoadLoads(WBFL::System::IStructuredLoad* pLoad, bool bBracket, Problem& problem)
   {
      const auto type = ReadEnum(pLoad, _T("WindLoadType"), { WindLoadType::Speed, WindLoadType::Pressure });
      problem.SetWindLoading(type, ReadNumber(pLoad, _T("WindLoad")));
      if (bBracket)
      {
         const auto eb = ReadNumber(pLoad, _T("BracketEccentricity"));
         problem.SetAppurtenanceLoading(eb, ReadNumber(pLoad, _T("BracketWeight")));
      }
   }

   template <class Problem>
   void SaveBunkPoints(WBFL::System::IStructuredSave* pSave, const Problem& problem)
   {
      Float64 Ll, Lr;
      problem.GetSupportLocations(&Ll, &Lr);
      pSave->Property(_T("LeftBunkPoint"), Ll);
      pSave->Property(_T("RightBunkPoint"), Lr);
   }

   template <class Problem>
   void LoadBunkPoints(WBFL::System::IStructuredLoad* pLoad, Problem& problem)
   {
      const auto Ll = ReadNumber(pLoad, _T("LeftBunkPoint"));
      problem.SetSupportLocations(Ll, ReadNumber(pLoad, _T("RightBunkPoint")));
   }
}

void CPGStableModel::Save(WBFL::System::IStructuredSave* pSave,WBFL::EAF::UnitMode unitMode) const
{
   PRECONDITION_NOT_NULL(pSave);
   const auto& girder = m_Girder[m_GirderType];

   pSave->BeginUnit(_T("PGStable"), ModelVersion);
   pSave->Property(_T("Units"), static_cast<Int32>(unitMode));
   pSave->Property(_T("GirderType"), static_cast<Int32>(m_GirderType));
   pSave->Property(_T("StressPointType"), static_cast<Int32>(m_StressPointType)); // added in version 2
   pSave->Property(_T("DragCoefficient"), girder.GetDragCoefficient());
   pSave->Property(_T("Precamber"), girder.GetPrecamber()); // added in version 2

   pSave->BeginUnit(_T("Girder"), GirderVersion);
   pSave->BeginUnit(_T("Sections"), 1.0);
   for (IndexType sectIdx = 0; sectIdx < girder.GetSectionCount(); sectIdx++)
   {
      const bool bStressPoints = m_StressPointType == DEFINE_STRESS_POINTS;
      pSave->BeginUnit(_T("Section"), 1.0);
      pSave->Property(_T("L"), girder.GetSectionLength(sectIdx));
      SaveFace(pSave, _T("StartFace"), GetFace(girder, sectIdx, Section::Start), bStressPoints);
      SaveFace(pSave, _T("EndFace"), GetFace(girder, sectIdx, Section::End), bStressPoints);
      pSave->EndUnit(); // Section
   }
   pSave->EndUnit(); // Sections

   pSave->Property(_T("DensityWithRebar"), GetDensityWithRebar());
   pSave->Property(_T("Density"), GetDensity());
   pSave->Property(_T("K1"), m_K1);
   pSave->Property(_T("K2"), m_K2);
   pSave->Property(_T("ConcreteType"), static_cast<Int32>(+GetConcreteType())); // added in version 2 of Girder

   const auto loads = girder.GetAdditionalLoads();
   if (!loads.empty())
   {
      pSave->BeginUnit(_T("AdditionalLoads"), 1.0);
      for (const auto& [X, P] : loads)
      {
         pSave->BeginUnit(_T("AdditionalLoad"), 1.0);
         pSave->Property(_T("X"), X);
         pSave->Property(_T("P"), P);
         pSave->EndUnit(); // AdditionalLoad
      }
      pSave->EndUnit(); // AdditionalLoads
   }

   m_LongitudinalRebarData.Save(pSave); // Added in version 3 of Girder, 4 of PGStable
   pSave->EndUnit(); // Girder

   {
      const auto& problem = m_LiftingStabilityProblem;
      pSave->BeginUnit(_T("LiftingProblem"), GetProblemVersion(problem, ProblemVersion));
      m_Strands[m_GirderType][Lifting].Save(pSave);
      SaveCamber(pSave, problem);

      Float64 Ll, Lr;
      problem.GetSupportLocations(&Ll, &Lr);
      pSave->Property(_T("LiftPoint"), Ll); // the lift points are symmetric

      pSave->Property(_T("Yra"), problem.GetYRollAxis());
      SaveTolerances(pSave, problem);
      SaveImpact(pSave, problem);
      SaveLoads(pSave, problem);
      pSave->Property(_T("LiftAngle"), problem.GetLiftAngle());
      pSave->Property(_T("FrCoefficient"), m_LiftingFrCoefficient);
      pSave->Property(_T("Fci"), problem.GetConcrete().GetFc());
      pSave->Property(_T("ComputeEci"), m_bComputeEci);
      pSave->Property(_T("Eci"), problem.GetConcrete().GetE());
      pSave->EndUnit(); // LiftingProblem
   }

   {
      const auto& problem = m_HaulingStabilityProblem;
      pSave->BeginUnit(_T("HaulingProblem"), GetProblemVersion(problem, ProblemVersion));
      m_Strands[m_GirderType][Hauling].Save(pSave);
      SaveCamber(pSave, problem);
      SaveBunkPoints(pSave, problem);
      pSave->Property(_T("Hgb"), m_HaulingHgb);
      SaveTolerances(pSave, problem);
      SaveImpact(pSave, problem);
      pSave->Property(_T("ImpactUsage"), static_cast<Int32>(+problem.GetImpactUsage()));
      SaveLoads(pSave, problem);
      pSave->Property(_T("Ktheta"), problem.GetRotationalStiffness());
      pSave->Property(_T("Wcc"), problem.GetSupportWidth());
      pSave->Property(_T("Hrc"), problem.GetHeightOfRollAxis());
      pSave->Property(_T("CrownSlope"), problem.GetSupportSlope());
      pSave->Property(_T("Superelevation"), problem.GetSuperelevation());
      pSave->Property(_T("Velocity"), problem.GetVelocity());
      pSave->Property(_T("Radius"), problem.GetTurningRadius());
      pSave->Property(_T("CFType"), static_cast<Int32>(+problem.GetCentrifugalForceType()));
      pSave->Property(_T("FrCoefficient"), m_HaulingFrCoefficient);
      pSave->Property(_T("Fc"), problem.GetConcrete().GetFc());
      pSave->Property(_T("ComputeEc"), m_bComputeEc);
      pSave->Property(_T("Ec"), problem.GetConcrete().GetE());
      pSave->EndUnit(); // HaulingProblem
   }

   {
      // added in version 3 of PGStable
      const auto& problem = m_OneEndSeatedStabilityProblem;
      pSave->BeginUnit(_T("OneEndSeatedProblem"), GetProblemVersion(problem, OneEndSeatedProblemVersion));
      m_Strands[m_GirderType][OneEndSeated].Save(pSave);
      SaveCamber(pSave, problem);
      SaveBunkPoints(pSave, problem);
      pSave->Property(_T("Hgb"), m_OneEndSeatedHgb);
      SaveTolerances(pSave, problem);
      pSave->Property(_T("YrollLiftEnd"), problem.GetYRollLiftEnd());
      pSave->Property(_T("LiftPlacementTolerance"), problem.GetLiftPlacementTolerance());
      SaveImpact(pSave, problem);
      SaveLoads(pSave, problem);
      pSave->Property(_T("Ktheta"), problem.GetRotationalStiffness());
      pSave->Property(_T("Kadjust"), problem.GetRotationalStiffnessAdjustmentFactor());
      pSave->Property(_T("Wcc"), problem.GetSupportWidth());
      pSave->Property(_T("Hrc"), problem.GetHeightOfRollAxis());
      pSave->Property(_T("CrownSlope"), problem.GetSupportSlope());
      pSave->Property(_T("FrCoefficient"), m_OneEndSeatedFrCoefficient);
      pSave->Property(_T("Fc"), problem.GetConcrete().GetFc());
      pSave->Property(_T("ComputeEc"), m_bComputeEcOneEndSeated);
      pSave->Property(_T("Ec"), problem.GetConcrete().GetE());
      pSave->EndUnit(); // OneEndSeatedProblem
   }

   pSave->BeginUnit(_T("LiftingCriteria"), 1.0);
   m_LiftingCriteria.Save(pSave);
   pSave->EndUnit(); // LiftingCriteria

   pSave->BeginUnit(_T("HaulingCriteria"), 1.0);
   m_HaulingCriteria.Save(pSave);
   pSave->EndUnit(); // HaulingCriteria

   // added in version 3 of PGStable
   pSave->BeginUnit(_T("OneEndSeatedCriteria"), 1.0);
   m_OneEndSeatedCriteria.Save(pSave);
   pSave->EndUnit(); // OneEndSeatedCriteria

   pSave->EndUnit(); // PGStable
}

WBFL::EAF::UnitMode CPGStableModel::Load(WBFL::System::IStructuredLoad* pLoad)
{
   PRECONDITION_NOT_NULL(pLoad);

   // Everything is read into another model, so this one doesn't change if the file isn't right
   CPGStableModel model;

   const auto modelVersion = BeginUnit(pLoad, _T("PGStable"), ModelVersion);
   const auto unitMode = ReadEnum(pLoad, _T("Units"), { WBFL::EAF::UnitMode::SI, WBFL::EAF::UnitMode::US });
   model.m_GirderType = static_cast<GirderType>(ReadChoice(pLoad, _T("GirderType")));
   if (1 < modelVersion)
      model.m_StressPointType = ReadChoice(pLoad, _T("StressPointType"));

   auto& girder = model.m_Girder[model.m_GirderType];
   girder.SetDragCoefficient(ReadNumber(pLoad, _T("DragCoefficient")));
   if (1 < modelVersion)
      girder.SetPrecamber(ReadNumber(pLoad, _T("Precamber")));

   const auto girderVersion = BeginUnit(pLoad, _T("Girder"), GirderVersion);
   girder.ClearSections();
   BeginUnit(pLoad, _T("Sections"), 1.0);
   while (pLoad->BeginUnit(_T("Section")))
   {
      const bool bStressPoints = model.m_StressPointType == DEFINE_STRESS_POINTS;
      const auto L = ReadNumber(pLoad, _T("L"));
      const auto s = LoadFace(pLoad, _T("StartFace"), bStressPoints);
      const auto e = LoadFace(pLoad, _T("EndFace"), bStressPoints);
      const auto sectIdx = girder.AddSection(L, s.Ag, s.Ixx, s.Iyy, s.Ixy, s.Xleft, s.Ytop, s.Hg, s.Wtf, s.Wbf, e.Ag, e.Ixx, e.Iyy, e.Ixy, e.Xleft, e.Ytop, e.Hg, e.Wtf, e.Wbf);
      if (bStressPoints)
         girder.SetStressPoints(sectIdx, s.TL, s.TR, s.BL, s.BR, e.TL, e.TR, e.BL, e.BR);
      EndUnit(pLoad); // Section
   }

   // the views need at least one section
   if (girder.GetSectionCount() == 0)
      THROW_LOAD(InvalidFileFormat, pLoad);
   EndUnit(pLoad); // Sections

   model.SetDensityWithRebar(ReadNumber(pLoad, _T("DensityWithRebar")));
   model.SetDensity(ReadNumber(pLoad, _T("Density")));
   model.m_K1 = ReadNumber(pLoad, _T("K1"));
   model.m_K2 = ReadNumber(pLoad, _T("K2"));
   if (1 < girderVersion)
      model.SetConcreteType(ReadEnum(pLoad, _T("ConcreteType"), WBFL::Materials::ConcreteType::Normal, WBFL::Materials::ConcreteType::UHPC));

   if (pLoad->BeginUnit(_T("AdditionalLoads")))
   {
      while (pLoad->BeginUnit(_T("AdditionalLoad")))
      {
         const auto X = ReadNumber(pLoad, _T("X"));
         girder.AddPointLoad(X, ReadNumber(pLoad, _T("P")));
         EndUnit(pLoad); // AdditionalLoad
      }
      EndUnit(pLoad); // AdditionalLoads
   }

   if (3 <= girderVersion)
      model.m_LongitudinalRebarData.Load(pLoad);

   EndUnit(pLoad); // Girder

   auto& strands = model.m_Strands[model.m_GirderType];
   auto loadStrands = [&](ModelType modelType)
   {
      strands[modelType].Load(pLoad);
   };

   {
      auto& problem = model.m_LiftingStabilityProblem;
      const auto version = BeginUnit(pLoad, _T("LiftingProblem"), ProblemVersion);
      loadStrands(Lifting);
      if (version < 4)
         (void)Read<bool>(pLoad, _T("DirectCamber")); // removed in version 4

      LoadCamber(pLoad, 6 < version, 2 < version, problem);
      const auto liftPoint = ReadNumber(pLoad, _T("LiftPoint"));
      problem.SetSupportLocations(liftPoint, liftPoint);
      problem.SetYRollAxis(ReadNumber(pLoad, _T("Yra")));
      LoadTolerances(pLoad, 4 < version, problem);
      LoadImpact(pLoad, problem);
      if (version < 4)
         (void)Read<bool>(pLoad, version < 2 ? _T("PlumbGirderStresses") : _T("EvaluateStressesAtEquilibriumAngle")); // removed in version 4

      LoadLoads(pLoad, 5 < version, problem);
      problem.SetLiftAngle(ReadNumber(pLoad, _T("LiftAngle")));
      model.m_LiftingFrCoefficient = ReadNumber(pLoad, _T("FrCoefficient"));
      problem.GetConcrete().SetFc(ReadNumber(pLoad, _T("Fci")));
      model.m_bComputeEci = Read<bool>(pLoad, _T("ComputeEci"));
      problem.GetConcrete().SetE(ReadNumber(pLoad, _T("Eci")));
      EndUnit(pLoad); // LiftingProblem
   }

   {
      auto& problem = model.m_HaulingStabilityProblem;
      const auto version = BeginUnit(pLoad, _T("HaulingProblem"), ProblemVersion);
      loadStrands(Hauling);
      if (version < 4)
         (void)Read<bool>(pLoad, _T("DirectCamber")); // removed in version 4

      LoadCamber(pLoad, 6 < version, 2 < version, problem);
      LoadBunkPoints(pLoad, problem);
      model.m_HaulingHgb = ReadNumber(pLoad, _T("Hgb"));
      model.m_OneEndSeatedHgb = model.m_HaulingHgb; // for files without one end seated
      LoadTolerances(pLoad, 4 < version, problem);
      LoadImpact(pLoad, problem);
      problem.SetImpactUsage(ReadEnum(pLoad, _T("ImpactUsage"), { HaulingImpact::NormalCrown, HaulingImpact::MaxSuper, HaulingImpact::Both }));
      if (1 < version && version < 4)
         (void)Read<bool>(pLoad, _T("EvaluateStressesAtEquilibriumAngle")); // added in version 2, removed in version 4

      LoadLoads(pLoad, 5 < version, problem);
      problem.SetRotationalStiffness(ReadNumber(pLoad, _T("Ktheta")));
      problem.SetSupportWidth(ReadNumber(pLoad, _T("Wcc")));
      problem.SetHeightOfRollAxis(ReadNumber(pLoad, _T("Hrc")));
      problem.SetSupportSlope(ReadNumber(pLoad, _T("CrownSlope")));
      problem.SetSuperelevation(ReadNumber(pLoad, _T("Superelevation")));
      problem.SetVelocity(ReadNumber(pLoad, _T("Velocity")));
      problem.SetTurningRadius(ReadNumber(pLoad, _T("Radius")));
      problem.SetCentrifugalForceType(ReadEnum(pLoad, _T("CFType"), { CFType::Adverse, CFType::Favorable }));
      model.m_HaulingFrCoefficient = ReadNumber(pLoad, _T("FrCoefficient"));
      problem.GetConcrete().SetFc(ReadNumber(pLoad, _T("Fc")));
      model.m_bComputeEc = Read<bool>(pLoad, _T("ComputeEc"));
      problem.GetConcrete().SetE(ReadNumber(pLoad, _T("Ec")));
      EndUnit(pLoad); // HaulingProblem
   }

   if (2 < modelVersion)
   {
      auto& problem = model.m_OneEndSeatedStabilityProblem;
      const auto version = BeginUnit(pLoad, _T("OneEndSeatedProblem"), OneEndSeatedProblemVersion);
      loadStrands(OneEndSeated);
      LoadCamber(pLoad, 1 < version, true, problem);
      LoadBunkPoints(pLoad, problem);
      model.m_OneEndSeatedHgb = ReadNumber(pLoad, _T("Hgb"));
      LoadTolerances(pLoad, true, problem);
      problem.SetYRollLiftEnd(ReadNumber(pLoad, _T("YrollLiftEnd")));
      problem.SetLiftPlacementTolerance(ReadNumber(pLoad, _T("LiftPlacementTolerance")));
      LoadImpact(pLoad, problem);
      LoadLoads(pLoad, true, problem);
      problem.SetRotationalStiffness(ReadNumber(pLoad, _T("Ktheta")));
      problem.SetRotationalStiffnessAdjustmentFactor(ReadNumber(pLoad, _T("Kadjust")));
      problem.SetSupportWidth(ReadNumber(pLoad, _T("Wcc")));
      problem.SetHeightOfRollAxis(ReadNumber(pLoad, _T("Hrc")));
      problem.SetSupportSlope(ReadNumber(pLoad, _T("CrownSlope")));
      model.m_OneEndSeatedFrCoefficient = ReadNumber(pLoad, _T("FrCoefficient"));
      problem.GetConcrete().SetFc(ReadNumber(pLoad, _T("Fc")));
      model.m_bComputeEcOneEndSeated = Read<bool>(pLoad, _T("ComputeEc"));
      problem.GetConcrete().SetE(ReadNumber(pLoad, _T("Ec")));
      EndUnit(pLoad); // OneEndSeatedProblem
   }

   BeginUnit(pLoad, _T("LiftingCriteria"), 1.0);
   model.m_LiftingCriteria.Load(pLoad);
   EndUnit(pLoad); // LiftingCriteria

   BeginUnit(pLoad, _T("HaulingCriteria"), 1.0);
   model.m_HaulingCriteria.Load(pLoad);
   EndUnit(pLoad); // HaulingCriteria

   if (2 < modelVersion)
   {
      BeginUnit(pLoad, _T("OneEndSeatedCriteria"), 1.0);
      model.m_OneEndSeatedCriteria.Load(pLoad);
      EndUnit(pLoad); // OneEndSeatedCriteria
   }

   EndUnit(pLoad); // PGStable

   // Older files can have other harping points for hauling than for lifting, often the default ones, because the program didn't give
   // hauling all the values. The girder has only one strand layout, the one for lifting.
   model.ShareStrandLayout(model.m_GirderType);

   // Files without one end seated. The window copies the input each time a file is opened, the command line program doesn't.
   if (modelVersion < 3)
      model.CopyHaulingToOneEndSeated();

   // The file has only one type of girder. The other one starts with the same data.
   if (model.m_GirderType == Prismatic)
   {
      model.m_Girder[Nonprismatic] = girder;
      for (auto modelType : { Lifting, Hauling, OneEndSeated })
         model.m_Strands[Nonprismatic][modelType] = strands[modelType];
   }
   else
   {
      const auto s = GetFace(girder, 0, Section::Start);
      auto& prismatic = model.m_Girder[Prismatic];
      prismatic = girder;
      prismatic.ClearSections();
      prismatic.AddSection(girder.GetSectionLength(0), s.Ag, s.Ixx, s.Iyy, s.Ixy, s.Xleft, s.Ytop, s.Hg, s.Wtf, s.Wbf);
   }

   *this = std::move(model);
   return unitMode;
}
