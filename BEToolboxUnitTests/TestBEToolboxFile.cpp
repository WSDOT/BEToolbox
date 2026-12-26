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

#include "pch.h"
#include <CppUnitTest.h>
#include "..\BEToolboxFile.h"
#include <sstream>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace BEToolboxUnitTests
{
   bool IsXml(const std::string& file)
   {
      std::istringstream stream(file);
      return IsXmlFile(stream);
   }

   TEST_CLASS(TestBEToolboxFile)
   {
   public:
      TEST_METHOD(IsXmlFile_Xml)
      {
         Assert::IsTrue(IsXml("<?xml version=\"1.0\"?>\r\n<BEToolbox version=\"1.0\"/>"));
         Assert::IsTrue(IsXml("<?xml"));
         Assert::IsTrue(IsXml("\xEF\xBB\xBF<?xml version=\"1.0\"?>"));           // UTF-8 with a byte order mark
         Assert::IsTrue(IsXml(std::string("\xFF\xFE<\0?\0x\0", 8)));              // UTF-16
         Assert::IsTrue(IsXml(std::string("\xFE\xFF\0<\0?\0x", 8)));              // UTF-16, big endian
      }

      TEST_METHOD(IsXmlFile_OldFormat)
      {
         Assert::IsFalse(IsXml("  12.0   3.5\r\n"));
         Assert::IsFalse(IsXml("Example <?xml"));
      }

      // The first line of an old file can be shorter than the text looked for
      TEST_METHOD(IsXmlFile_ShortFiles)
      {
         Assert::IsFalse(IsXml(""));
         Assert::IsFalse(IsXml("\r\n"));
         Assert::IsFalse(IsXml("<"));
         Assert::IsFalse(IsXml("<?xm"));
         Assert::IsFalse(IsXml("\xEF\xBB\xBF"));
         Assert::IsFalse(IsXml("\xFF\xFE"));
      }
   };
}
