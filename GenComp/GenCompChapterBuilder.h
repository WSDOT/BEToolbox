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
#include "GenCompDoc.h"
#include "..\TemporaryFiles.h"

class CGenCompChapterBuilder :
   public WBFL::ReportMgr::ChapterBuilder
{
public:
   CGenCompChapterBuilder(CGenCompDoc* pDoc);

   virtual LPCTSTR GetName() const override;
   virtual Uint16 GetMaxLevel() const override;
   virtual WBFL::Reporter::Chapter* Build(const std::shared_ptr<const WBFL::ReportMgr::ReportSpecification>& pRptSpec,Uint16 level) const override;
   virtual bool Select() const override { return true; }

private:
   void WriteSectionProperties(WBFL::Reporter::Paragraph& para, const WBFL::Geometry::ShapeProperties& shapeProps) const;

   /// Draws the shapes. Returns nullptr if the image can't be saved.
   WBFL::Reporter::Image* CreateImage() const;

   mutable CTemporaryFiles m_TemporaryFiles; ///< the images in the reports. Build is a const function.

   CGenCompDoc* m_pDoc;
};
