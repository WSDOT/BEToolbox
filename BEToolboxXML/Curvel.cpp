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
#include <cassert>
#include "resource.h"
#include "Curvel.h"
#include <Units\UnitsXML.h>
#include "Helpers.h"

#include <fstream>

#include <xalanc/Include/PlatformDefinitions.hpp>
#include <xercesc/dom/DOMDocument.hpp>
#include <xercesc/dom/DOMImplementation.hpp>
#include <xercesc/util/PlatformUtils.hpp>
#include <xercesc/framework/LocalFileInputSource.hpp>
#include <xalanc/Include/XalanAutoPtr.hpp>
#include <xalanc/XalanDOM/XalanDocument.hpp>
#include <xalanc/XalanDOM/XalanElement.hpp>
#include <xalanc/PlatformSupport/XalanOutputStreamPrintWriter.hpp>
#include <xalanc/PlatformSupport/XalanStdOutputStream.hpp>
#include <xalanc/XMLSupport/FormatterToXML.hpp>
#include <xalanc/XercesParserLiaison/FormatterToXercesDOM.hpp>
#include <xalanc/XercesParserLiaison/XercesDOMFormatterWalker.hpp>
#include <xalanc/XalanTransformer/XalanTransformer.hpp>



//using xercesc::DOMDocument;

using xalanc::XalanCompiledStylesheet;
using xalanc::XalanParsedSource;
using xalanc::XalanTransformer;

std::unique_ptr<Curvel> CreateCurvelModel()
{
   std::unique_ptr<Curvel> curvelXML(std::make_unique<Curvel>(VerticalCurveDataType(0.0,0.0,0.0,0.0,0.0)));

   return curvelXML;
}


BOOL ConvertToBaseUnits(Curvel* pCurvel, const WBFL::Units::DynamicUnitTypeManager& docUnitManager)
{
   // Walk the XML data structure and make sure all units of measure are in base units

   // The unit manager will usually be an application level object, but
   // I am using a local one here just because this is a test/proof of concept.
   // This represents one technique for applications to deal with units:
   // 1) Load document as is
   // 2) Walk document and convert all units to Consistent Base Units
   // 3) Do all work in consistent base units
   // 4) Save document with consistent base units
   WBFL::Units::DynamicUnitTypeManager xmlDocUnitManager = WBFL::Units::UnitsXML::CreateUnitTypeManager();

   Curvel::UnitsDeclaration_optional& unitsDeclaration(pCurvel->UnitsDeclaration());
   if ( unitsDeclaration.present())
   {
      WBFL::Units::UnitsXML::Initialize(&unitsDeclaration.get(), xmlDocUnitManager);
   }

   // Convert Vertical Curve Parameters
   VerticalCurveDataType& vc(pCurvel->VerticalCurveData());
   WBFL::Units::UnitsXML::ConvertBetweenBaseUnits(vc.Length(),       xmlDocUnitManager, docUnitManager);
   WBFL::Units::UnitsXML::ConvertBetweenBaseUnits(vc.PVIStation(),   xmlDocUnitManager, docUnitManager);
   WBFL::Units::UnitsXML::ConvertBetweenBaseUnits(vc.PVIElevation(), xmlDocUnitManager, docUnitManager);

   // Superelevation Data
   Curvel::SuperelevationData_optional& seData(pCurvel->SuperelevationData());
   if ( seData.present() )
   {
      WBFL::Units::UnitsXML::ConvertBetweenBaseUnits(seData->ProfileGradeOffset(), xmlDocUnitManager, docUnitManager);

      CrownSlopeType& crownSlope( seData->CrownSlope() );
      CrownSlopeType::SuperelevationProfilePoint_sequence& superPP(crownSlope.SuperelevationProfilePoint());

      ATLASSERT(superPP.size() == 3);
      for ( int i = 0; i < 3; i++ )
      {
         WBFL::Units::UnitsXML::ConvertBetweenBaseUnits(superPP[i].Station(), xmlDocUnitManager, docUnitManager);
      }
   }

   // Individual Stations
   Curvel::IndividualStations_optional& individualStationsOptional(pCurvel->IndividualStations());
   if ( individualStationsOptional.present() )
   {
      IndividualStationsType::IndividualStation_sequence& individualStations(individualStationsOptional->IndividualStation());
      IndividualStationsType::IndividualStation_iterator iter(individualStations.begin());
      IndividualStationsType::IndividualStation_iterator end(individualStations.end());
      for ( ; iter != end; iter++ )
      {
         IndividualStationType& individualStation(*iter);

         WBFL::Units::UnitsXML::ConvertBetweenBaseUnits(individualStation.Station(), xmlDocUnitManager, docUnitManager);
         WBFL::Units::UnitsXML::ConvertBetweenBaseUnits(individualStation.Offset(),  xmlDocUnitManager, docUnitManager);
      }
   }

   // Station Ranges
   Curvel::StationRanges_optional& stationRangesOptional(pCurvel->StationRanges());
   if ( stationRangesOptional.present() )
   {
      StationRangesType::StationRange_sequence& stationRanges(stationRangesOptional->StationRange());
      StationRangesType::StationRange_iterator iter(stationRanges.begin());
      StationRangesType::StationRange_iterator end(stationRanges.end());
      for ( ; iter != end; iter++ )
      {
         StationRangeType& stationRange(*iter);

         WBFL::Units::UnitsXML::ConvertBetweenBaseUnits(stationRange.StartStation(), xmlDocUnitManager, docUnitManager);
         WBFL::Units::UnitsXML::ConvertBetweenBaseUnits(stationRange.EndStation(),   xmlDocUnitManager, docUnitManager);
         WBFL::Units::UnitsXML::ConvertBetweenBaseUnits(stationRange.Offset(),       xmlDocUnitManager, docUnitManager);
      }
   }

   // Skew Lines
   Curvel::SkewLines_optional& skewLinesOptional(pCurvel->SkewLines());
   if ( skewLinesOptional.present() )
   {
      SkewLinesType::SkewLine_sequence& skewLines(skewLinesOptional->SkewLine());
      SkewLinesType::SkewLine_iterator iter(skewLines.begin());
      SkewLinesType::SkewLine_iterator end(skewLines.end());
      for ( ; iter != end; iter++ )
      {
         SkewLineType& skewLine(*iter);

         WBFL::Units::UnitsXML::ConvertBetweenBaseUnits(skewLine.Station(),     xmlDocUnitManager, docUnitManager);
         WBFL::Units::UnitsXML::ConvertBetweenBaseUnits(skewLine.Offset(),      xmlDocUnitManager, docUnitManager);
         WBFL::Units::UnitsXML::ConvertBetweenBaseUnits(skewLine.Radius(),      xmlDocUnitManager, docUnitManager);
         WBFL::Units::UnitsXML::ConvertBetweenBaseUnits(skewLine.CrownOffset(), xmlDocUnitManager, docUnitManager);
      }
   }

   return TRUE;
}

std::unique_ptr<Curvel> CreateCurvelModel(LPCTSTR lpszFilePath, const WBFL::Units::DynamicUnitTypeManager& docUnitManager)
{
   ATLASSERT(lpszFilePath != nullptr);

   USES_CONVERSION;

   // Creating is a two phase process.
   // Step 1 is to run the document through the Xalan XSLT engine,
   // applying XSL Transforms to bring the document model up to
   // the most current version.
   // Step 2 is to run the document through the C++\Tree binding
   // to populate the object model.
   //
   // Most of this code is taken from the TransformToXercesDOM example
   // from the Xalan distribution.
   std::unique_ptr<Curvel> curvelXML;
   try
   {
      using xercesc::XMLPlatformUtils;
      XMLPlatformUtils::Initialize();
      XalanTransformer::initialize();

      {
      XalanTransformer  theTransformer;
      const XalanParsedSource* theParsedSource = 0;

      // XMLCh is char16_t (xerces-c 3.2+); LPCTSTR is wchar_t. Identical representation on
      // Windows, so reinterpret_cast is the standard way to bridge the two (same pattern
      // Xerces-based Windows code has always used for this).
      int theResult = theTransformer.parseSource(reinterpret_cast<const XMLCh*>(lpszFilePath), theParsedSource);

      if (theResult != 0)
      {
         CString strMsg;
         strMsg.Format(_T("Error parsing source document: %s"),A2T(theTransformer.getLastError()));
         AfxMessageBox(strMsg);
         return std::unique_ptr<Curvel>();
      }
      else
      {
           assert(theParsedSource != 0);

           const XalanCompiledStylesheet*  theCompiledStylesheet = 0;

           const char* lpstrXSLT = nullptr;
           DWORD size = 0;
#pragma Reminder("UPDATE: add error handling")
           if ( !LoadXMLResource(IDR_CURVEL_10_TO_20_XSLT,XSLTFILE,size,lpstrXSLT) )
           {
              AfxMessageBox(_T("Error loading XSL Transform resource"));
              return std::unique_ptr<Curvel>();
           }

           std::string strXSLT(lpstrXSLT,size);
           std::istringstream xsltStream(strXSLT);

           theResult = theTransformer.compileStylesheet(xsltStream, theCompiledStylesheet);
           // Note: create multiple XalanTransformer objects, one for each transformation
           // Version 1.0 -> Version 2.0
           // Version 2.0 -> Version 2.1
           // etc

           if (theResult != 0)
           {
              CString strMsg;
              strMsg.Format(_T("Error compiling stylesheet: %s"),A2T(theTransformer.getLastError()));
              AfxMessageBox(strMsg);
              return std::unique_ptr<Curvel>();
           }
           else
           {
                using xercesc::DOMDocument;
                using xercesc::DOMImplementation;
                using xalanc::FormatterToXercesDOM;
                using xalanc::XalanAutoPtr;

                // This is the document which we'll build...
                const XalanAutoPtr<DOMDocument>     theDocument(DOMImplementation::getImplementation()->createDocument());
                assert(theDocument.get() != nullptr);

                // This is a class derived from FormatterListener, which
                // we'll hook up to Xalan's output stage...
                FormatterToXercesDOM    theFormatter(theDocument.get(), 0);

                // Do the transformation...
                int     theResult =
                    theTransformer.transform(
                        *theParsedSource,
                        theCompiledStylesheet,
                        theFormatter);
                // NOTE: do the transformation for each transformer

                if (theResult != 0)
                {
                    CString strMsg;
                    strMsg.Format(_T("Error transforming: %s"),theTransformer.getLastError());
                    AfxMessageBox(strMsg);
                    return std::unique_ptr<Curvel>();
                }
                else
                {
                   // Now that theDocument has been converted to the latest format
                   // create the C++ binding
#pragma Reminder("UPDATE: try to make the schema be a resource that is compiled into this dll")
                     xml_schema::properties props;
                     props.no_namespace_schema_location(_T("Curvel_Version_2.0.xsd"));
                     curvelXML = Curvel_(*theDocument.get()/*lpszPathName*/,0,props);
                }
           }
      }
      }
      XalanTransformer::terminate();
      XMLPlatformUtils::Terminate();
   }
   catch(const xml_schema::exception& /*e*/)
   {
#pragma Reminder("UPDATE: provide better error handling")
      AfxMessageBox(_T("An error occured while loading the file"));
      return std::unique_ptr<Curvel>();
   }
   catch(...)
   {
#pragma Reminder("UPDATE: provide better error handling")
      AfxMessageBox(_T("An error occured while loading the file"));
      return std::unique_ptr<Curvel>();
   }

   if ( !ConvertToBaseUnits(curvelXML.get(),docUnitManager) )
   {
      // something went wrong in the unit conversion
#pragma Reminder("UPDATE: provide better error handling")
      AfxMessageBox(_T("An error occured while loading the file"));
      return std::unique_ptr<Curvel>();
   }

   return curvelXML;
}

BOOL SaveCurvelModel(LPCTSTR lpszPathName,Curvel* pCurvelXML)
{
   try
   {
      std::ofstream file(lpszPathName);
#pragma Reminder("UPDATE: error handle file opening")
      Curvel_(file,*pCurvelXML);
   }
   catch(const xml_schema::exception& /*e*/)
   {
#pragma Reminder("UPDATE: provide better error handling")
      AfxMessageBox(_T("An error occured while saving the file"));
      return FALSE;
   }
   return TRUE;
}