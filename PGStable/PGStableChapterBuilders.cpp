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
#include "PGStableChapterBuilders.h"
#include "PGStableLrfdEdition.h"
#include "PGStableSession.h"
#include <Reporter\Reporter.h>
#include <Stability\Stability.h>
#include <System\Exception.h>
#include <System\Logger.h>
#include <memory>

using namespace WBFL::Reporter;

namespace
{
   std::_tstring GetTitle(ModelType modelType)
   {
      switch (modelType)
      {
      case ModelType::Lifting: return _T("Lifting");
      case ModelType::Hauling: return _T("Hauling");
      default:                 return _T("One End Seated");
      }
   }
}

CPGStableChapterBuilder::CPGStableChapterBuilder(const CPGStableSession& session, ModelType modelType, std::_tstring name) :
   m_Session(session), m_ModelType(modelType), m_Name(std::move(name))
{
}

Chapter* CPGStableChapterBuilder::Build(const std::shared_ptr<const WBFL::ReportMgr::ReportSpecification>&, Uint16) const
{
   auto error = m_Session.GetModel().Model.FindError(m_ModelType);
   if (!error)
   {
      try
      {
         const PGStableLrfd::LatestEdition edition; // the reports of the stability library ask for it
         auto pChapter = std::make_unique<Chapter>();
         BuildResults(pChapter.get());
         return pChapter.release();
      }
      catch (const WBFL::System::XBase& e)
      {
         WBFL::System::Logger::Exception(_T("BET.PGStable"), e, WBFL::System::LogSeverity::Warning);
         error = _T("The girder can't be analyzed with these values. Check the input. The log has more information.");
      }
   }

   auto pChapter = std::make_unique<Chapter>();
   auto* pPara = new Paragraph;
   *pChapter << pPara;
   *pPara << error->c_str();
   return pChapter.release();
}

CPGStableSummaryChapterBuilder::CPGStableSummaryChapterBuilder(const CPGStableSession& session, ModelType modelType) :
   CPGStableChapterBuilder(session, modelType, GetTitle(modelType) + _T(" Summary"))
{
}

void CPGStableSummaryChapterBuilder::BuildResults(Chapter* pChapter) const
{
   const auto& model = m_Session.GetModel().Model;
   const auto& girder = model.GetGirder(model.GetGirderType());
   switch (m_ModelType)
   {
   case ModelType::Lifting:
   {
      const auto artifact = model.GetLiftingCheckArtifact(); // the analysis puts its values into the problem
      WBFL::Stability::LiftingStabilityReporter().BuildSpecCheckChapter(&girder, &model.GetLiftingStabilityProblem(), &artifact, pChapter, &m_Session.GetDisplayUnits());
      break;
   }

   case ModelType::Hauling:
   {
      const auto artifact = model.GetHaulingCheckArtifact(); // the analysis puts its values into the problem
      WBFL::Stability::HaulingStabilityReporter().BuildSpecCheckChapter(&girder, &model.GetHaulingStabilityProblem(), &artifact, pChapter, &m_Session.GetDisplayUnits());
      break;
   }

   case ModelType::OneEndSeated:
   {
      const auto artifact = model.GetOneEndSeatedCheckArtifact(); // the analysis puts its values into the problem
      WBFL::Stability::OneEndSeatedStabilityReporter().BuildSpecCheckChapter(&girder, &model.GetOneEndSeatedStabilityProblem(), &artifact, pChapter, &m_Session.GetDisplayUnits());
      break;
   }
   }
}

CPGStableDetailsChapterBuilder::CPGStableDetailsChapterBuilder(const CPGStableSession& session, ModelType modelType) :
   CPGStableChapterBuilder(session, modelType, GetTitle(modelType) + _T(" Details"))
{
}

void CPGStableDetailsChapterBuilder::BuildResults(Chapter* pChapter) const
{
   const auto& model = m_Session.GetModel().Model;
   const auto& girder = model.GetGirder(model.GetGirderType());
   switch (m_ModelType)
   {
   case ModelType::Lifting:
   {
      const auto results = model.GetLiftingResults(); // the analysis puts its values into the problem
      WBFL::Stability::LiftingStabilityReporter().BuildDetailsChapter(&girder, &model.GetLiftingStabilityProblem(), &results, pChapter, &m_Session.GetDisplayUnits());
      break;
   }

   case ModelType::Hauling:
   {
      const auto results = model.GetHaulingResults(); // the analysis puts its values into the problem
      WBFL::Stability::HaulingStabilityReporter().BuildDetailsChapter(&girder, &model.GetHaulingStabilityProblem(), &results, pChapter, &m_Session.GetDisplayUnits());
      break;
   }

   case ModelType::OneEndSeated:
   {
      const auto results = model.GetOneEndSeatedResults(); // the analysis puts its values into the problem
      WBFL::Stability::OneEndSeatedStabilityReporter().BuildDetailsChapter(&girder, &model.GetOneEndSeatedStabilityProblem(), &results, pChapter, &m_Session.GetDisplayUnits());
      break;
   }
   }
}
