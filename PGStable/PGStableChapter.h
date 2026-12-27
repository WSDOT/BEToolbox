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

#include "PGStableDoc.h"
#include <Reporter\Reporter.h>
#include <System\Exception.h>
#include <System\Logger.h>
#include <memory>

/// Makes a chapter of the lifting, hauling or one end seated report. build(pChapter) adds the results. If the girder can't be
/// analyzed with the input, the chapter says why.
template <class Build>
WBFL::Reporter::Chapter* BuildPGStableChapter(const CPGStableDoc& doc, ModelType modelType, Build build)
{
   auto error = doc.FindError(modelType);
   if (!error)
   {
      try
      {
         auto pChapter = std::make_unique<WBFL::Reporter::Chapter>();
         build(pChapter.get());
         return pChapter.release();
      }
      catch (const WBFL::System::XBase& e)
      {
         WBFL::System::Logger::Exception(_T("BET.PGStable"), e, WBFL::System::LogSeverity::Warning);
         error = _T("The girder can't be analyzed with these values. Check the input. The log has more information.");
      }
   }

   auto pChapter = std::make_unique<WBFL::Reporter::Chapter>();
   auto* pPara = new WBFL::Reporter::Paragraph;
   *pChapter << pPara;
   *pPara << error->c_str();
   return pChapter.release();
}
