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
#include "ExampleToolChapterBuilder.h"
#include "ExampleToolSession.h"
#include <Reporter\Reporter.h>

using namespace WBFL::Reporter;

CExampleToolChapterBuilder::CExampleToolChapterBuilder(const CExampleToolSession& session) :
   m_Session(session)
{
}

LPCTSTR CExampleToolChapterBuilder::GetName() const
{
   return _T("Simple Span Beam");
}

Uint16 CExampleToolChapterBuilder::GetMaxLevel() const
{
   return 1;
}

Chapter* CExampleToolChapterBuilder::Build(const std::shared_ptr<const WBFL::ReportMgr::ReportSpecification>& pRptSpec, Uint16 level) const
{
   // Take the data and the units from the session, never from the document or the application: there may not be one
   const auto& beam = m_Session.GetModel();

   Chapter* pChapter = new Chapter;

   // These objects convert values from system units to the user's units
   const WBFL::Units::IndirectMeasure* pDisplayUnits = &m_Session.GetDisplayUnits();
   INIT_UV_PROTOTYPE(LengthUnitValue, length, pDisplayUnits->SpanLength, true);
   INIT_UV_PROTOTYPE(ForcePerLengthUnitValue, load, pDisplayUnits->ForcePerLength, true);
   INIT_UV_PROTOTYPE(ForceUnitValue, force, pDisplayUnits->GeneralForce, true);
   INIT_UV_PROTOTYPE(MomentUnitValue, moment, pDisplayUnits->Moment, true);

   Paragraph* pHeading = new Paragraph(StyleManager::GetHeadingStyle());
   *pChapter << pHeading;
   *pHeading << _T("Input") << rptNewLine;

   Paragraph* pPara = new Paragraph;
   *pChapter << pPara;
   *pPara << _T("Span Length, L = ") << length.SetValue(beam.GetSpanLength()) << rptNewLine;
   *pPara << _T("Uniform Load, w = ") << load.SetValue(beam.GetUniformLoad()) << rptNewLine;

   pHeading = new Paragraph(StyleManager::GetHeadingStyle());
   *pChapter << pHeading;
   *pHeading << _T("Results") << rptNewLine;

   auto results = beam.Analyze(); // a report only reports: the beam calculates

   pPara = new Paragraph;
   *pChapter << pPara;
   *pPara << _T("End Reaction, R = wL/2 = ") << force.SetValue(results.EndReaction) << rptNewLine;
   *pPara << _T("Maximum Moment, M = w") << Super2(_T("L"), _T("2")) << _T("/8 = ") << moment.SetValue(results.MaxMoment) << rptNewLine;

   return pChapter;
}
