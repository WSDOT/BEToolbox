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

/// \file PGStableModel.h
/// The PGStable tool's data, calculation and part of the file. It doesn't use MFC, so the unit tests can use it without
/// the program.

#include "..\BEToolboxLib.h"
#include <WBFLTypes.h>

#include "PGStableStrands.h"
#include "PGStableLiftingCriteria.h"
#include "PGStableHaulingCriteria.h"
#include "PGStableOneEndSeatedCriteria.h"
#include "PGStableLongitudinalRebarData.h"
#include <EAF\EAFTypes.h>
#include <Materials\MaterialTypes.h>
#include <Stability\Stability.h>
#include <System\IStructuredLoad.h>
#include <System\IStructuredSave.h>
#include <array>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// Girder Type
enum GirderType
{
   Prismatic,
   Nonprismatic
};

// Model Type
enum ModelType
{
   Lifting,
   Hauling,
   OneEndSeated
};

// Stress Point Type
#define COMPUTE_STRESS_POINTS 0
#define DEFINE_STRESS_POINTS  1

class BETCLASS CPGStableModel
{
public:
   CPGStableModel();

   /// Looks for values that the girder can't be analyzed with. Returns text for the user, or nothing if there aren't any.
   std::optional<std::_tstring> FindError(ModelType modelType) const;

   // The analysis puts the analysis points, strand forces and concrete properties into the stability problem,
   // and the reports get them from there. It throws WBFL::System::XProgrammingError if FindError finds something.
   WBFL::Stability::LiftingCheckArtifact GetLiftingCheckArtifact() const;
   WBFL::Stability::HaulingCheckArtifact GetHaulingCheckArtifact() const;
   WBFL::Stability::OneEndSeatedCheckArtifact GetOneEndSeatedCheckArtifact() const;

   WBFL::Stability::LiftingResults GetLiftingResults() const;
   WBFL::Stability::HaulingResults GetHaulingResults() const;
   WBFL::Stability::OneEndSeatedResults GetOneEndSeatedResults() const;

   // NOTE: All the "Set" methods return true if the value changed and false if it didn't

   bool SetConcreteType(WBFL::Materials::ConcreteType type);
   WBFL::Materials::ConcreteType GetConcreteType() const;

   bool SetDensity(Float64 density);
   Float64 GetDensity() const;

   Float64 GetDensityWithRebar() const;
   bool SetDensityWithRebar(Float64 density);

   bool SetGirderType(GirderType girderType);
   GirderType GetGirderType() const;

   bool SetStressPointType(int stressPointType);
   int GetStressPointType() const;

   /// The girder has only one strand layout. Hauling and one end seated get the layout and the transfer length of lifting,
   /// and keep their own effective prestress.
   bool SetStrands(GirderType girderType,ModelType modelType,const CPGStableStrands& strands);
   const CPGStableStrands& GetStrands(GirderType girderType,ModelType modelType) const;

   bool SetGirder(GirderType girderType,const WBFL::Stability::Girder& girder);
   const WBFL::Stability::Girder& GetGirder(GirderType girderType) const;

   bool SetLiftingStabilityProblem(const WBFL::Stability::LiftingStabilityProblem& problem);
   const WBFL::Stability::LiftingStabilityProblem& GetLiftingStabilityProblem() const;

   bool SetHaulingStabilityProblem(const WBFL::Stability::HaulingStabilityProblem& problem);
   const WBFL::Stability::HaulingStabilityProblem& GetHaulingStabilityProblem() const;

   bool SetOneEndSeatedStabilityProblem(const WBFL::Stability::OneEndSeatedStabilityProblem& problem);
   const WBFL::Stability::OneEndSeatedStabilityProblem& GetOneEndSeatedStabilityProblem() const;

   bool SetLiftingCriteria(const CPGStableLiftingCriteria& criteria);
   const CPGStableLiftingCriteria& GetLiftingCriteria() const;

   bool SetHaulingCriteria(const CPGStableHaulingCriteria& criteria);
   const CPGStableHaulingCriteria& GetHaulingCriteria() const;

   bool SetOneEndSeatedCriteria(const CPGStableOneEndSeatedCriteria& criteria);

   /// One end seated is the girder on the truck with one end lifted off. Copies its input from hauling, and the lift point from lifting.
   bool CopyHaulingToOneEndSeated();
   const CPGStableOneEndSeatedCriteria& GetOneEndSeatedCriteria() const;

   Float64 GetK1() const;
   bool SetK1(Float64 k1);
   Float64 GetK2() const;
   bool SetK2(Float64 k2);

   void GetLiftingMaterials(Float64* pFci,bool* pbComputeEci,Float64* pFrCoefficient) const;
   bool SetLiftingMaterials(Float64 fci,bool bComputeEci,Float64 frCoefficient);

   void GetHaulingMaterials(Float64* pFc, bool* pbComputeEc, Float64* pFrCoefficient) const;
   bool SetHaulingMaterials(Float64 fc, bool bComputeEc, Float64 frCoefficient);

   void GetOneEndSeatedMaterials(Float64* pFc, bool* pbComputeEc, Float64* pFrCoefficient) const;
   bool SetOneEndSeatedMaterials(Float64 fc, bool bComputeEc, Float64 frCoefficient);

   /// The height of the girder bottom above the roadway when the girder is on the truck. modelType is Hauling or OneEndSeated.
   /// They can use different trucks.
   Float64 GetHeightOfGirderBottomAboveRoadway(ModelType modelType) const;
   bool SetHeightOfGirderBottomAboveRoadway(ModelType modelType,Float64 Hgb);

   bool SetPGStableLongitudinalRebarData(const CPGStableLongitudinalRebarData& rData);
   const CPGStableLongitudinalRebarData& GetPGStableLongitudinalRebarData() const;

   using Profile = std::vector<std::pair<Float64,Float64>>; ///< distance from the start of the girder, elevation from the top of the girder

   /// Gets the profiles of the strands along a girder. They are empty if there aren't any sections in detailed strands.
   void GetStrandProfiles(const CPGStableStrands& strands,const WBFL::Stability::Girder& girder,Profile* pvStraight,Profile* pvHarped,Profile* pvTemp) const;

   void Save(WBFL::System::IStructuredSave* pSave,WBFL::EAF::UnitMode unitMode) const;

   /// Returns the display units that are saved with the data. Throws WBFL::System::XStructuredLoad if the data isn't
   /// right. The model is then unchanged.
   WBFL::EAF::UnitMode Load(WBFL::System::IStructuredLoad* pLoad);

private:
   GirderType m_GirderType = GirderType::Prismatic;
   int m_StressPointType = COMPUTE_STRESS_POINTS;

   std::array<std::array<CPGStableStrands,3>,2> m_Strands; // array index [girderType][modelType]
   std::array<WBFL::Stability::Girder, 2> m_Girder; // array index [girderType]

   // the analysis changes these
   mutable WBFL::Stability::LiftingStabilityProblem m_LiftingStabilityProblem;
   mutable WBFL::Stability::HaulingStabilityProblem m_HaulingStabilityProblem;
   mutable WBFL::Stability::OneEndSeatedStabilityProblem m_OneEndSeatedStabilityProblem;

   CPGStableLiftingCriteria m_LiftingCriteria;
   CPGStableHaulingCriteria m_HaulingCriteria;
   CPGStableOneEndSeatedCriteria m_OneEndSeatedCriteria;

   Float64 m_K1 = 1.0; // averaging factor for computing Ec
   Float64 m_K2 = 1.0; // bounding factor for computing Ec
   Float64 m_LiftingFrCoefficient;
   Float64 m_HaulingFrCoefficient;
   Float64 m_OneEndSeatedFrCoefficient;
   bool m_bComputeEci = true;
   bool m_bComputeEc = true;
   bool m_bComputeEcOneEndSeated = true;

   // height of the girder bottom above the roadway
   Float64 m_HaulingHgb;
   Float64 m_OneEndSeatedHgb;

   CPGStableLongitudinalRebarData m_LongitudinalRebarData;

   /// The location of strands that are defined with the simplified dimensions, in girder section coordinates
   struct StrandLocations
   {
      Float64 Xps; ///< for all types of strands
      Float64 YpsStraight;
      Float64 YpsTemp;
      std::array<std::pair<Float64,Float64>,4> HarpPoints; ///< distance from the start of the girder, elevation
   };
   static StrandLocations GetSimplifiedStrandLocations(const CPGStableStrands& strands,const WBFL::Stability::Girder& girder);

   /// Fills in the detailed definition from the simplified one, as the starting point if the user changes to detailed strands
   void ShareStrandLayout(GirderType girderType);
   static void MapSimplifiedToExactStrandLocations(CPGStableStrands& strands,const WBFL::Stability::Girder& girder);

   // The parts of the analysis that are the same for lifting, hauling and one end seated
   template <class Problem> Float64 UpdateConcrete(Problem& problem,bool bComputeEc,Float64 frCoefficient) const;
   template <class Problem> void AddAnalysisPoints(Problem& problem) const;
   template <class Problem> void AddTransferPoints(Problem& problem,ModelType modelType) const;
   template <class Problem> void ApplyStrands(Problem& problem,ModelType modelType) const;
   template <class Problem> void ApplyRollAxis(Problem& problem,Float64 Hgb) const;

   // Return true if UI input shows longitudinal rebar input
   bool DoUseTensileLongRebar() const;
};
