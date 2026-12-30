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
#include "..\BEToolboxLib.h"
#include <WBFLTypes.h>
#include <System\IStructuredLoad.h>
#include <System\IStructuredSave.h>
#include <set>

#define TOP_STRANDS 0
#define BOTTOM_STRANDS 1

#define DISTANCE 0
#define FRACTION 1

/// The effective prestress and the location of the strands at one section
class BETCLASS CPGStableFpe
{
public:
   CPGStableFpe() = default;
   CPGStableFpe(Float64 X,Float64 FpeStraight,Float64 XpsStraight,Float64 YpsStraight,int YpsStraightMeasure,Float64 FpeHarped,Float64 XpsHarped,Float64 YpsHarped,int YpsHarpedMeasure,Float64 FpeTemp,Float64 XpsTemp,Float64 YpsTemp,int YpsTempMeasure);

   /// Sections are ordered by their location
   bool operator<(const CPGStableFpe& other) const { return X < other.X; }
   bool operator==(const CPGStableFpe& other) const = default;

   Float64 X = 0;
   Float64 FpeStraight = 0;
   Float64 XpsStraight = 0;
   Float64 YpsStraight = 0;
   int     YpsStraightMeasure = TOP_STRANDS;

   Float64 FpeHarped = 0;
   Float64 XpsHarped = 0;
   Float64 YpsHarped = 0;
   int     YpsHarpedMeasure = TOP_STRANDS;

   Float64 FpeTemp = 0;
   Float64 XpsTemp = 0;
   Float64 YpsTemp = 0;
   int     YpsTempMeasure = TOP_STRANDS;
};

class BETCLASS CPGStableStrands
{
public:
   typedef enum StrandMethod
   {
      Simplified, // location of strands are defined using the simplified dimensions below
      Detailed // the exact location of the prestress force is given in the Fpe definition
   } StrandMethod;

   CPGStableStrands();

   /// Compares only the values that the strand method uses
   bool operator==(const CPGStableStrands& other) const;

   /// Copies how and where the strands are defined, and the transfer length. The effective prestress stays, and so do the sections of
   /// detailed strands, because they have the effective prestress too.
   void CopyLayout(const CPGStableStrands& other);

   void Save(WBFL::System::IStructuredSave* pSave) const;

   /// Throws WBFL::System::XStructuredLoad if the data isn't right. The strands are then unchanged.
   void Load(WBFL::System::IStructuredLoad* pLoad);

   StrandMethod strandMethod = Simplified;

   /// Used if strandMethod == Detailed, otherwise all the parameters below are used. There is one entry for each location.
   std::set<CPGStableFpe> m_vFpe;

   Float64 XferLength; // prestress transfer length. With detailed strands it is only the location of an analysis point.

   // Parameters for simplified strand definition

   Float64 ex = 0; // lateral eccentricity of the prestressing with respect to the vertical centroidal axis (< 0 is the left of the CG in girder section coordinates)

   Float64 Ys;
   int YsMeasure = BOTTOM_STRANDS;

   Float64 Yt;
   int YtMeasure = TOP_STRANDS;

   Float64 Xh1 = 0.0,Yh1;
   int Xh1Measure = FRACTION,Yh1Measure = TOP_STRANDS;

   Float64 Xh2 = 0.4,Yh2;
   int Xh2Measure = FRACTION,Yh2Measure = BOTTOM_STRANDS;

   Float64 Xh3 = 0.6,Yh3;
   int Xh3Measure = FRACTION,Yh3Measure = BOTTOM_STRANDS;

   Float64 Xh4 = 1.0,Yh4;
   int Xh4Measure = FRACTION,Yh4Measure = TOP_STRANDS;

   Float64 FpeStraight = 0, FpeHarped = 0, FpeTemp = 0;
};
