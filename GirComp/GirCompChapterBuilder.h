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
#include <ReportManager\ChapterBuilder.h>
#include "GirCompSession.h"

class CGirCompChapterBuilder :
   public WBFL::ReportMgr::ChapterBuilder
{
public:
   explicit CGirCompChapterBuilder(const CGirCompSession& session);
   ~CGirCompChapterBuilder(void);

   virtual LPCTSTR GetName() const override;
   virtual Uint16 GetMaxLevel() const override;
   virtual WBFL::Reporter::Chapter* Build(const std::shared_ptr<const WBFL::ReportMgr::ReportSpecification>& pRptSpec,Uint16 level) const override;
   virtual bool Select() const override { return true; }

private:
   const CGirCompSession& m_Session;

   void ReportGirder(WBFL::Reporter::Chapter* pChapter, const CompositeGirder& girder) const;
   void ReportGirderProperties(WBFL::Reporter::Chapter* pChapter, const CompositeGirder& girder) const;
   void ReportCompositeProperties(WBFL::Reporter::Chapter* pChapter, const CompositeGirder& girder, std::size_t modularRatio) const;

   /// Explains which properties to use for the stress in the steel and in the concrete
   void ExplainStresses(WBFL::Reporter::Chapter* pChapter) const;

   mutable WBFL::Units::IndirectMeasureDataT<WBFL::Units::Length>  m_Length;
   mutable WBFL::Units::IndirectMeasureDataT<WBFL::Units::Length2> m_Area;
   mutable WBFL::Units::IndirectMeasureDataT<WBFL::Units::Length3> m_SectionModulus;
   mutable WBFL::Units::IndirectMeasureDataT<WBFL::Units::Length4> m_MomentOfInertia;

};
