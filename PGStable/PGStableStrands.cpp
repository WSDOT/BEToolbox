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

#include "PGStableStrands.h"
#include "PGStablePersistence.h"
#include <Units\Convert.h>
#include <System\Checks.h>
#include <utility>

using namespace PGStablePersistence;

namespace
{
   // Version 3: lateral locations of detailed strands
   // Version 4: the transfer length is also saved for detailed strands
   constexpr Float64 CurrentVersion = 4.0;

   /// A harp point and its names in the file
   struct HarpPoint
   {
      LPCTSTR XName, XMeasureName, YName, YMeasureName;
      Float64 CPGStableStrands::* X;
      int CPGStableStrands::* XMeasure;
      Float64 CPGStableStrands::* Y;
      int CPGStableStrands::* YMeasure;
   };

#define HARP_POINT(n) { _T("Xh" #n), _T("Xh" #n "Measure"), _T("Yh" #n), _T("Yh" #n "Measure"), &CPGStableStrands::Xh##n, &CPGStableStrands::Xh##n##Measure, &CPGStableStrands::Yh##n, &CPGStableStrands::Yh##n##Measure }
   const HarpPoint HarpPoints[] = { HARP_POINT(1), HARP_POINT(2), HARP_POINT(3), HARP_POINT(4) };
#undef HARP_POINT

   /// The values for one type of strand at a section, and their names in the file
   struct SectionStrand
   {
      LPCTSTR FpeName, XpsName, YpsName, YpsMeasureName;
      Float64 CPGStableFpe::* Fpe;
      Float64 CPGStableFpe::* Xps;
      Float64 CPGStableFpe::* Yps;
      int CPGStableFpe::* YpsMeasure;
   };

#define SECTION_STRAND(type) { _T("Fpe" #type), _T("Xps" #type), _T("Yps" #type), _T("Yps" #type "Measure"), &CPGStableFpe::Fpe##type, &CPGStableFpe::Xps##type, &CPGStableFpe::Yps##type, &CPGStableFpe::Yps##type##Measure }
   const SectionStrand SectionStrands[] = { SECTION_STRAND(Straight), SECTION_STRAND(Harped), SECTION_STRAND(Temp) };
#undef SECTION_STRAND
}

CPGStableFpe::CPGStableFpe(Float64 X,Float64 FpeStraight,Float64 XpsStraight,Float64 YpsStraight,int YpsStraightMeasure,Float64 FpeHarped,Float64 XpsHarped,Float64 YpsHarped,int YpsHarpedMeasure,Float64 FpeTemp,Float64 XpsTemp,Float64 YpsTemp,int YpsTempMeasure) :
X(X),FpeStraight(FpeStraight),XpsStraight(XpsStraight),YpsStraight(YpsStraight),YpsStraightMeasure(YpsStraightMeasure),FpeHarped(FpeHarped),XpsHarped(XpsHarped),YpsHarped(YpsHarped),YpsHarpedMeasure(YpsHarpedMeasure),FpeTemp(FpeTemp),XpsTemp(XpsTemp),YpsTemp(YpsTemp),YpsTempMeasure(YpsTempMeasure)
{
}

CPGStableStrands::CPGStableStrands()
{
   auto inches = [](Float64 value) { return WBFL::Units::ConvertToSysUnits(value, WBFL::Units::Measure::Inch); };
   XferLength = inches(36.0);
   Ys = inches(3.0);
   Yt = inches(2.0);
   Yh1 = inches(4.0);
   Yh2 = inches(5.0);
   Yh3 = inches(5.0);
   Yh4 = inches(4.0);
}

bool CPGStableStrands::operator==(const CPGStableStrands& other) const
{
   if (strandMethod != other.strandMethod || ex != other.ex || XferLength != other.XferLength)
      return false;

   if (strandMethod == Detailed)
      return m_vFpe == other.m_vFpe;

   for (const auto& hp : HarpPoints)
   {
      if (this->*hp.X != other.*hp.X || this->*hp.XMeasure != other.*hp.XMeasure || this->*hp.Y != other.*hp.Y || this->*hp.YMeasure != other.*hp.YMeasure)
         return false;
   }

   return Ys == other.Ys && YsMeasure == other.YsMeasure
      && Yt == other.Yt && YtMeasure == other.YtMeasure
      && FpeStraight == other.FpeStraight && FpeHarped == other.FpeHarped && FpeTemp == other.FpeTemp;
}

void CPGStableStrands::CopyLayout(const CPGStableStrands& other)
{
   CPGStableStrands strands(other);
   strands.m_vFpe = m_vFpe;
   strands.FpeStraight = FpeStraight;
   strands.FpeHarped = FpeHarped;
   strands.FpeTemp = FpeTemp;
   *this = std::move(strands);
}

void CPGStableStrands::Save(WBFL::System::IStructuredSave* pSave) const
{
   PRECONDITION_NOT_NULL(pSave);
   auto choice = [pSave](LPCTSTR name, int value) { pSave->Property(name, static_cast<Int32>(value)); };

   pSave->BeginUnit(_T("Strands"), CurrentVersion);
   choice(_T("DefinitionMethod"), strandMethod);

   pSave->Property(_T("XferLength"), XferLength); // in versions 1 to 3 only for simplified strands

   if (strandMethod == Simplified)
   {
      pSave->Property(_T("ex"), ex); // in version 2 it was before XferLength, and also saved for detailed strands

      // Straight Strands
      pSave->Property(_T("FpeStraight"), FpeStraight);
      pSave->Property(_T("Ys"), Ys);
      choice(_T("YsMeasure"), YsMeasure);

      // Harped Strands
      pSave->Property(_T("FpeHarped"), FpeHarped);
      for (const auto& hp : HarpPoints)
      {
         pSave->Property(hp.XName, this->*hp.X);
         choice(hp.XMeasureName, this->*hp.XMeasure);
         pSave->Property(hp.YName, this->*hp.Y);
         choice(hp.YMeasureName, this->*hp.YMeasure);
      }

      // Temporary Strands
      pSave->Property(_T("FpeTemp"), FpeTemp);
      pSave->Property(_T("Yt"), Yt);
      choice(_T("YtMeasure"), YtMeasure);
   }
   else
   {
      for (const auto& fpe : m_vFpe)
      {
         pSave->BeginUnit(_T("Fpe"), 1.0);
         pSave->Property(_T("X"), fpe.X);
         for (const auto& strand : SectionStrands)
         {
            pSave->Property(strand.FpeName, fpe.*strand.Fpe);
            pSave->Property(strand.XpsName, fpe.*strand.Xps); // added in version 3 of Strands
            pSave->Property(strand.YpsName, fpe.*strand.Yps);
            choice(strand.YpsMeasureName, fpe.*strand.YpsMeasure);
         }
         pSave->EndUnit(); // Fpe
      }
   }

   pSave->EndUnit(); // Strands
}

void CPGStableStrands::Load(WBFL::System::IStructuredLoad* pLoad)
{
   PRECONDITION_NOT_NULL(pLoad);

   CPGStableStrands strands(*this);
   const auto version = BeginUnit(pLoad, _T("Strands"), CurrentVersion);
   strands.strandMethod = static_cast<StrandMethod>(ReadChoice(pLoad, _T("DefinitionMethod")));

   if (version == 2.0)
      strands.ex = ReadNumber(pLoad, _T("ex"));

   // Detailed strands have the transfer length since version 4. In older files it stays the default of 36 in, which was used before too.
   if (strands.strandMethod == Simplified || 3 < version)
      strands.XferLength = ReadNumber(pLoad, _T("XferLength"));

   if (strands.strandMethod == Simplified)
   {
      if (2 < version)
         strands.ex = ReadNumber(pLoad, _T("ex"));

      // Straight Strands
      strands.FpeStraight = ReadNumber(pLoad, _T("FpeStraight"));
      strands.Ys = ReadNumber(pLoad, _T("Ys"));
      strands.YsMeasure = ReadChoice(pLoad, _T("YsMeasure"));

      // Harped Strands
      strands.FpeHarped = ReadNumber(pLoad, _T("FpeHarped"));
      for (const auto& hp : HarpPoints)
      {
         strands.*hp.X = ReadNumber(pLoad, hp.XName);
         strands.*hp.XMeasure = ReadChoice(pLoad, hp.XMeasureName);
         strands.*hp.Y = ReadNumber(pLoad, hp.YName);
         strands.*hp.YMeasure = ReadChoice(pLoad, hp.YMeasureName);
      }

      // Temporary Strands
      strands.FpeTemp = ReadNumber(pLoad, _T("FpeTemp"));
      strands.Yt = ReadNumber(pLoad, _T("Yt"));
      strands.YtMeasure = ReadChoice(pLoad, _T("YtMeasure"));
   }
   else
   {
      strands.m_vFpe.clear();
      while (pLoad->BeginUnit(_T("Fpe")))
      {
         CPGStableFpe fpe;
         fpe.X = ReadNumber(pLoad, _T("X"));
         for (const auto& strand : SectionStrands)
         {
            fpe.*strand.Fpe = ReadNumber(pLoad, strand.FpeName);
            if (2 < version)
               fpe.*strand.Xps = ReadNumber(pLoad, strand.XpsName);
            fpe.*strand.Yps = ReadNumber(pLoad, strand.YpsName);
            fpe.*strand.YpsMeasure = ReadChoice(pLoad, strand.YpsMeasureName);
         }
         strands.m_vFpe.insert(fpe);
         EndUnit(pLoad); // Fpe
      }
   }

   EndUnit(pLoad); // Strands
   *this = std::move(strands);
}
