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

#include <functional>
#include <initializer_list>
#include <iosfwd>
#include <xercesc/dom/DOMDocument.hpp>

/// Reads an XML file, brings it to the current version with a style sheet from the resources, and gives the
/// result to a reader. The document is gone when this function returns.
///
/// Throws WBFL::System::XStructuredLoad if the file isn't right, whatever the XML libraries or the reader throw.
/// It never shows a message.
void ReadXMLFile(LPCTSTR lpszFilePath, int xsltResource, const std::function<void(const xercesc::DOMDocument&)>& read);

/// Creates a file and gives it to a writer. Throws WBFL::System::XStructuredSave if the file can't be written.
/// It never shows a message.
void WriteXMLFile(LPCTSTR lpszFilePath, const std::function<void(std::ostream&)>& write);

/// Checks the text of every element with one of the names. The generated reader gives zero for text that isn't a number.
/// Throws WBFL::System::XStructuredLoad if there is one.
void CheckNumbers(const xercesc::DOMDocument& document, std::initializer_list<LPCWSTR> names);

/// The same for whole numbers that can't be less than zero
void CheckCounts(const xercesc::DOMDocument& document, std::initializer_list<LPCWSTR> names);
