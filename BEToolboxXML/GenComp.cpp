///////////////////////////////////////////////////////////////////////
// BEToolboxXML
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
#include "resource.h"
#include "GenComp.h"
#include "XmlFile.h"
#include <System\XStructuredLoad.h>
#include <Units\UnitsXML.h>
#include <Units\XUnit.h>
#include <xercesc/dom/DOMDocument.hpp>
#include <xercesc/dom/DOMElement.hpp>
#include <xsd/cxx/xml/dom/elements.hxx>

namespace
{
   // Converts the coordinates from the file's units to the document's
   void ConvertShape(ShapeType& shape, const WBFL::Units::DynamicUnitTypeManager& fileUnits, const WBFL::Units::DynamicUnitTypeManager& docUnits)
   {
      for (auto& point : shape.Point())
      {
         WBFL::Units::UnitsXML::ConvertBetweenBaseUnits(point.X(), fileUnits, docUnits);
         WBFL::Units::UnitsXML::ConvertBetweenBaseUnits(point.Y(), fileUnits, docUnits);
      }
   }

   void ConvertUnits(GenComp& genComp, const WBFL::Units::DynamicUnitTypeManager& docUnits)
   {
      try
      {
         auto fileUnits = WBFL::Units::UnitsXML::CreateUnitTypeManager();
         auto& declaration = genComp.UnitsDeclaration();
         if (declaration.present())
            WBFL::Units::UnitsXML::Initialize(&declaration.get(), fileUnits);

         ConvertShape(genComp.PrimaryShape(), fileUnits, docUnits);
         ConvertShape(genComp.SecondaryShape(), fileUnits, docUnits);

         declaration.reset(); // the values are no longer in those units
      }
      catch (const WBFL::Units::XUnit& e) // a unit the file doesn't declare
      {
         WBFL::System::XStructuredLoad error(WBFL::System::XStructuredLoad::Reason::BadValue, _T(__FILE__), __LINE__);
         error.SetExtendedMessage(e.GetErrorMessage().c_str());
         throw error;
      }
   }

   // The generated reader stops at the first thing in an element that it doesn't know, and says nothing about what
   // comes after it. A section with some of its points missing, or with its units ignored, isn't the one in the file.
   void CheckEverythingWasRead(const xercesc::DOMDocument& document, GenComp& genComp)
   {
      std::size_t nElements = 0;
      for (auto* pElement = document.getDocumentElement()->getFirstElementChild(); pElement; pElement = pElement->getNextElementSibling())
      {
         const std::wstring name(xsd::cxx::xml::dom::name<wchar_t>(*pElement).name());
         if (name == L"PrimaryShape" || name == L"SecondaryShape" || name == L"UnitsDeclaration")
            nElements += pElement->getChildElementCount();
      }

      std::size_t nRead = genComp.PrimaryShape().Point().size() + genComp.SecondaryShape().Point().size();
      auto& declaration = genComp.UnitsDeclaration();
      if (declaration.present())
         nRead += (declaration->ConsistentUnits().present() ? 1 : 0) + (declaration->ExtendedUnits().present() ? 1 : 0);

      if (nElements != nRead)
         THROW_LOAD(InvalidFileFormat, nullptr);
   }
}

std::unique_ptr<GenComp> CreateGenCompModel()
{
   return std::make_unique<GenComp>(UnitMode::US, 1.0, ShapeType(), ShapeType());
}

std::unique_ptr<GenComp> CreateGenCompModel(LPCTSTR lpszFilePath, const WBFL::Units::DynamicUnitTypeManager& docUnitManager)
{
   std::unique_ptr<GenComp> genComp;
   ReadXMLFile(lpszFilePath, IDR_GENCOMP_10_TO_20_XSLT, [&genComp](const xercesc::DOMDocument& document)
   {
      CheckNumbers(document, { L"ModularRatio", L"X", L"Y" });
      genComp = GenComp_(document);
      CheckEverythingWasRead(document, *genComp);
   });

   ConvertUnits(*genComp, docUnitManager);
   return genComp;
}

void SaveGenCompModel(LPCTSTR lpszFilePath, const GenComp& genComp)
{
   WriteXMLFile(lpszFilePath, [&genComp](std::ostream& file) { GenComp_(file, genComp); });
}
