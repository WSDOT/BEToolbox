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

/// \file BearingModel.h
/// The Bearing tool's data, calculation and file format. It doesn't use MFC, so the unit tests can use it
/// without the program.

#include <EAF\EAFTypes.h>
#include <EngTools\Bearing.h>
#include <EngTools\BearingLoads.h>
#include <EngTools\BearingDesignCriteria.h>
#include <EngTools\BearingCheckArtifact.h>
#include <LRFD\BDSManager.h>
#include <System\IStructuredLoad.h>
#include <System\IStructuredSave.h>

/// A bearing, its loads, and the criteria it is checked with.
///
/// The library's design criteria keep their own copy of the bearing and the loads, and compute the allowable
/// values from that copy. This class changes all three together, so the allowable values are always for the
/// bearing being checked.
class CBearingModel
{
public:
   using Edition = WBFL::LRFD::BDSManager::Edition;

   static constexpr Edition OldestEdition = Edition::FourthEditionWith2009Interims; ///< Oldest edition the tool offers

   /// Creates the bearing in a new document
   CBearingModel();

   /// The rules for the input. The input panel has the same ones, and tells the user which value is wrong.
   static bool IsValid(const WBFL::EngTools::Bearing& bearing) noexcept;
   static bool IsValid(Edition edition) noexcept;

   /// Changes the bearing, its loads and the criteria. They must be valid: callers check input first.
   void Set(const WBFL::EngTools::Bearing& bearing, const WBFL::EngTools::BearingLoads& loads, WBFL::EngTools::BearingAnalysisMethod method, Edition edition);

   const WBFL::EngTools::Bearing& GetBearing() const noexcept { return m_Bearing; }
   const WBFL::EngTools::BearingLoads& GetLoads() const noexcept { return m_Loads; }
   const WBFL::EngTools::BearingDesignCriteria& GetCriteria() const noexcept { return m_Criteria; }

   /// Checks the bearing
   [[nodiscard]] WBFL::EngTools::BearingCheckArtifact Check() const;

   /// Writes the bearing. The display units are saved with it.
   void Save(WBFL::System::IStructuredSave* pSave, WBFL::EAF::UnitMode unitMode) const;

   /// Reads a bearing and returns the display units saved with it.
   /// Throws WBFL::System::XStructuredLoad if the file isn't right; this bearing is then unchanged.
   [[nodiscard]] WBFL::EAF::UnitMode Load(WBFL::System::IStructuredLoad* pLoad);

private:
   WBFL::EngTools::Bearing m_Bearing;
   WBFL::EngTools::BearingLoads m_Loads;
   WBFL::EngTools::BearingDesignCriteria m_Criteria;
};
