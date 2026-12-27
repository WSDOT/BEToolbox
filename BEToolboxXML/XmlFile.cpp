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
#include <WBFLUnits.hxx> // Its classes are derived from std::wstring and exported. Every file in this library must see them, or it doesn't link.
#include "XmlFile.h"
#include "resource.h"
#include "Helpers.h"
#include <System\Tokenizer.h>
#include <System\XStructuredLoad.h>
#include <System\XStructuredSave.h>
#include <algorithm>
#include <fstream>
#include <sstream>

#include <xalanc/Include/PlatformDefinitions.hpp>
#include <xercesc/dom/DOMDocument.hpp>
#include <xercesc/dom/DOMElement.hpp>
#include <xercesc/dom/DOMException.hpp>
#include <xercesc/dom/DOMImplementation.hpp>
#include <xercesc/parsers/SAXParser.hpp>
#include <xercesc/sax/HandlerBase.hpp>
#include <xercesc/sax/SAXParseException.hpp>
#include <xercesc/util/PlatformUtils.hpp>
#include <xercesc/util/XMLException.hpp>
#include <xalanc/Include/XalanAutoPtr.hpp>
#include <xalanc/XercesParserLiaison/FormatterToXercesDOM.hpp>
#include <xalanc/XalanTransformer/XalanTransformer.hpp>
#include <xsd/cxx/tree/exceptions.hxx>

namespace
{
   // Starts and stops the XML libraries, also when something is thrown
   struct XmlLibraries
   {
      XmlLibraries()
      {
         xercesc::XMLPlatformUtils::Initialize();
         xalanc::XalanTransformer::initialize();
      }
      ~XmlLibraries()
      {
         xalanc::XalanTransformer::terminate();
         xercesc::XMLPlatformUtils::Terminate();
      }
      XmlLibraries(const XmlLibraries&) = delete;
      XmlLibraries& operator=(const XmlLibraries&) = delete;
   };

   [[noreturn]] void ThrowInvalidFile(const std::wstring& detail)
   {
      WBFL::System::XStructuredLoad e(WBFL::System::XStructuredLoad::Reason::InvalidFileFormat, _T(__FILE__), __LINE__);
      e.SetExtendedMessage(detail.c_str());
      throw e;
   }

   std::wstring ToText(const char* text)
   {
      return text ? std::wstring(CA2W(text)) : std::wstring();
   }

   // Throws if the file can't be read or isn't XML. XalanTransformer finds that too, but it leaks memory and
   // writes to the console when it does.
   void CheckIsXML(LPCTSTR lpszFilePath)
   {
      try
      {
         xercesc::HandlerBase errorHandler; // throws the errors
         xercesc::SAXParser parser;
         parser.setErrorHandler(&errorHandler);
         parser.parse(reinterpret_cast<const XMLCh*>(lpszFilePath));
      }
      catch (const xercesc::SAXParseException& e)
      {
         ThrowInvalidFile(L"Line " + std::to_wstring(e.getLineNumber()) + L", column " + std::to_wstring(e.getColumnNumber()) + L": " + reinterpret_cast<const wchar_t*>(e.getMessage()));
      }
   }

   void Read(LPCTSTR lpszFilePath, int xsltResource, const std::function<void(const xercesc::DOMDocument&)>& read)
   {
      const XmlLibraries libraries;
      CheckIsXML(lpszFilePath);

      xalanc::XalanTransformer transformer;

      // XMLCh is char16_t (xerces-c 3.2+) and TCHAR is wchar_t, which are the same on Windows
      const xalanc::XalanParsedSource* pSource = nullptr;
      if (transformer.parseSource(reinterpret_cast<const XMLCh*>(lpszFilePath), pSource) != 0)
         ThrowInvalidFile(L"Can't parse the file: " + ToText(transformer.getLastError()));

      DWORD size = 0;
      const char* pXSLT = nullptr;
      const bool bLoaded = LoadXMLResource(xsltResource, XSLTFILE, size, pXSLT);
      CHECK(bLoaded); // it is part of this library
      std::istringstream xslt(std::string(pXSLT, size));

      const xalanc::XalanCompiledStylesheet* pStylesheet = nullptr;
      const int compiled = transformer.compileStylesheet(xslt, pStylesheet);
      CHECK(compiled == 0);

      const xalanc::XalanAutoPtr<xercesc::DOMDocument> document(xercesc::DOMImplementation::getImplementation()->createDocument());
      xalanc::FormatterToXercesDOM formatter(document.get(), 0);
      if (transformer.transform(*pSource, pStylesheet, formatter) != 0)
         ThrowInvalidFile(L"Can't bring the file to the current version: " + ToText(transformer.getLastError()));

      if (document->getDocumentElement() == nullptr)
         ThrowInvalidFile(L"The file has no data");

      read(*document);
   }
}

void ReadXMLFile(LPCTSTR lpszFilePath, int xsltResource, const std::function<void(const xercesc::DOMDocument&)>& read)
{
   PRECONDITION_NOT_NULL(lpszFilePath);
   try
   {
      Read(lpszFilePath, xsltResource, read);
   }
   catch (const xsd::cxx::tree::exception<wchar_t>& e) // the data isn't as in the schema
   {
      std::wostringstream text;
      text << e;
      ThrowInvalidFile(text.str());
   }
   catch (const xercesc::XMLException& e)
   {
      ThrowInvalidFile(reinterpret_cast<const wchar_t*>(e.getMessage()));
   }
   catch (const xercesc::DOMException& e)
   {
      ThrowInvalidFile(reinterpret_cast<const wchar_t*>(e.getMessage()));
   }
}

void WriteXMLFile(LPCTSTR lpszFilePath, const std::function<void(std::ostream&)>& write)
{
   PRECONDITION_NOT_NULL(lpszFilePath);
   std::wstring detail;
   try
   {
      std::ofstream file(lpszFilePath);
      if (file)
      {
         write(file);
         file.close(); // writes what is left; a full disk shows up here
         if (file)
            return;
      }
   }
   catch (const xsd::cxx::tree::exception<wchar_t>& e)
   {
      std::wostringstream text;
      text << e;
      detail = text.str();
   }

   WBFL::System::XStructuredSave error(WBFL::System::XStructuredSave::Reason::BadWrite, _T(__FILE__), __LINE__);
   error.AddContext(_T("detail"), detail);
   throw error;
}

namespace
{
   bool IsNumber(const std::wstring& text)
   {
      Float64 value;
      return WBFL::System::Tokenizer::ParseDouble(text.c_str(), &value);
   }

   bool IsCount(const std::wstring& text)
   {
      long value;
      return WBFL::System::Tokenizer::ParseLong(text.c_str(), &value) && 0 <= value;
   }

   void CheckText(const xercesc::DOMElement& element, std::initializer_list<LPCWSTR> names, bool (*pIsRight)(const std::wstring&))
   {
      const std::wstring name(reinterpret_cast<const wchar_t*>(element.getNodeName()));
      if (std::ranges::any_of(names, [&name](LPCWSTR other) { return name == other; }))
      {
         std::wstring text(reinterpret_cast<const wchar_t*>(element.getTextContent()));
         std::ranges::replace_if(text, [](wchar_t c) { return c == L'\r' || c == L'\n'; }, L' ');
         if (!pIsRight(text))
            ThrowInvalidFile(L"\"" + text + L"\" isn't a right value for " + name);
      }

      for (auto* pChild = element.getFirstElementChild(); pChild; pChild = pChild->getNextElementSibling())
         CheckText(*pChild, names, pIsRight);
   }
}

void CheckNumbers(const xercesc::DOMDocument& document, std::initializer_list<LPCWSTR> names)
{
   CheckText(*document.getDocumentElement(), names, IsNumber);
}

void CheckCounts(const xercesc::DOMDocument& document, std::initializer_list<LPCWSTR> names)
{
   CheckText(*document.getDocumentElement(), names, IsCount);
}
