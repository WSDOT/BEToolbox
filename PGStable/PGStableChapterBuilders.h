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

#include "PGStableModel.h"
#include <ReportManager\ChapterBuilder.h>

class CPGStableSession;

/// A chapter of the lifting, hauling or one end seated report. If the girder can't be analyzed with the input, the chapter says why.
class CPGStableChapterBuilder : public WBFL::ReportMgr::ChapterBuilder
{
public:
   CPGStableChapterBuilder(const CPGStableSession& session, ModelType modelType, std::_tstring name);

   LPCTSTR GetName() const override { return m_Name.c_str(); }
   Uint16 GetMaxLevel() const override { return 1; }
   bool Select() const override { return true; }
   WBFL::Reporter::Chapter* Build(const std::shared_ptr<const WBFL::ReportMgr::ReportSpecification>& pRptSpec, Uint16 level) const override;

protected:
   virtual void BuildResults(WBFL::Reporter::Chapter* pChapter) const = 0;

   const CPGStableSession& m_Session;
   const ModelType m_ModelType;

private:
   const std::_tstring m_Name;
};

/// The specification checks
class CPGStableSummaryChapterBuilder : public CPGStableChapterBuilder
{
public:
   CPGStableSummaryChapterBuilder(const CPGStableSession& session, ModelType modelType);

protected:
   void BuildResults(WBFL::Reporter::Chapter* pChapter) const override;
};

/// The details of the analysis
class CPGStableDetailsChapterBuilder : public CPGStableChapterBuilder
{
public:
   CPGStableDetailsChapterBuilder(const CPGStableSession& session, ModelType modelType);

protected:
   void BuildResults(WBFL::Reporter::Chapter* pChapter) const override;
};
