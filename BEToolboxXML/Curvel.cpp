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
#include "Curvel.h"
#include "XmlFile.h"
#include <System\XStructuredLoad.h>
#include <Units\UnitsXML.h>
#include <Units\XUnit.h>
#include <xercesc/dom/DOMDocument.hpp>
#include <xercesc/dom/DOMElement.hpp>
#include <xsd/cxx/xml/dom/elements.hxx>

namespace
{
   // Converts the values from the file's units to the document's
   void ConvertUnits(Curvel& curvel, const WBFL::Units::DynamicUnitTypeManager& docUnits)
   {
      try
      {
         auto fileUnits = WBFL::Units::UnitsXML::CreateUnitTypeManager();
         auto& declaration = curvel.UnitsDeclaration();
         if (declaration.present())
            WBFL::Units::UnitsXML::Initialize(&declaration.get(), fileUnits);

         auto convert = [&](auto& value) { WBFL::Units::UnitsXML::ConvertBetweenBaseUnits(value, fileUnits, docUnits); };

         auto& curve = curvel.VerticalCurveData();
         convert(curve.Length());
         convert(curve.PVIStation());
         convert(curve.PVIElevation());

         if (auto& superelevation = curvel.SuperelevationData(); superelevation.present())
         {
            convert(superelevation->ProfileGradeOffset());
            for (auto& point : superelevation->CrownSlope().SuperelevationProfilePoint())
               convert(point.Station());
         }

         if (auto& stations = curvel.IndividualStations(); stations.present())
         {
            for (auto& station : stations->IndividualStation())
            {
               convert(station.Station());
               convert(station.Offset());
            }
         }

         if (auto& ranges = curvel.StationRanges(); ranges.present())
         {
            for (auto& range : ranges->StationRange())
            {
               convert(range.StartStation());
               convert(range.EndStation());
               convert(range.Offset());
            }
         }

         if (auto& skewLines = curvel.SkewLines(); skewLines.present())
         {
            for (auto& skewLine : skewLines->SkewLine())
            {
               convert(skewLine.Station());
               convert(skewLine.Offset());
               convert(skewLine.Radius());
               convert(skewLine.CrownOffset());
            }
         }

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
   // comes after it. Locations that are missing, or units that are ignored, aren't what is in the file.
   void CheckEverythingWasRead(const xercesc::DOMDocument& document, Curvel& curvel)
   {
      std::size_t nElements = 0;
      for (auto* pElement = document.getDocumentElement()->getFirstElementChild(); pElement; pElement = pElement->getNextElementSibling())
      {
         nElements++;
         const std::wstring name(xsd::cxx::xml::dom::name<wchar_t>(*pElement).name());
         if (name == L"IndividualStations" || name == L"StationRanges" || name == L"SkewLines" || name == L"UnitsDeclaration")
            nElements += pElement->getChildElementCount();
      }

      std::size_t nRead = 1; // the vertical curve
      if (curvel.SuperelevationData().present())
         nRead++;
      if (auto& stations = curvel.IndividualStations(); stations.present())
         nRead += 1 + stations->IndividualStation().size();
      if (auto& ranges = curvel.StationRanges(); ranges.present())
         nRead += 1 + ranges->StationRange().size();
      if (auto& skewLines = curvel.SkewLines(); skewLines.present())
         nRead += 1 + skewLines->SkewLine().size();
      if (auto& declaration = curvel.UnitsDeclaration(); declaration.present())
         nRead += 1 + (declaration->ConsistentUnits().present() ? 1 : 0) + (declaration->ExtendedUnits().present() ? 1 : 0);

      if (nElements != nRead)
         THROW_LOAD(InvalidFileFormat, nullptr);
   }
}

std::unique_ptr<Curvel> CreateCurvelModel()
{
   return std::make_unique<Curvel>(VerticalCurveDataType(0.0, 0.0, 0.0, 0.0, 0.0));
}

std::unique_ptr<Curvel> CreateCurvelModel(LPCTSTR lpszFilePath, const WBFL::Units::DynamicUnitTypeManager& docUnitManager)
{
   std::unique_ptr<Curvel> curvel;
   ReadXMLFile(lpszFilePath, IDR_CURVEL_10_TO_20_XSLT, [&curvel](const xercesc::DOMDocument& document)
   {
      CheckNumbers(document, { L"g1", L"g2", L"PVIStation", L"PVIElevation", L"Length", L"ProfileGradeOffset", L"Station", L"LeftSlope", L"RightSlope",
         L"Offset", L"StartStation", L"EndStation", L"Radius", L"CrownOffset" });
      CheckCounts(document, { L"NumSpaces" });
      curvel = Curvel_(document);
      CheckEverythingWasRead(document, *curvel);
   });

   ConvertUnits(*curvel, docUnitManager);
   return curvel;
}

void SaveCurvelModel(LPCTSTR lpszFilePath, const Curvel& curvel)
{
   WriteXMLFile(lpszFilePath, [&curvel](std::ostream& file) { Curvel_(file, curvel); });
}
