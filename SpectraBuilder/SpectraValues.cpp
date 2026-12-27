///////////////////////////////////////////////////////////////////////
// SpectraBuilder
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

#include "SpectraValues.h"
#include <GeomModel/GeomOp2d.h>
#include <GeomModel/Primitives.h>
#include <GeomModel/Primitives3d.h>
#include <GeomModel/Plane3d.h>
#include <algorithm>

void GetSpectralValueIndies(Float64 lat,Float64 lng,long* i1,long* i2,long* i3,long* i4)
{
   long k = (long)floor((MAX_LATITUDE - lat)/INC_LATITUDE);
   long l = (long)floor((lng - MIN_LONGITUDE)/INC_LONGITUDE);

   // There is no box after the last row and column. Without this, a point on the south edge of the map uses values
   // after the end of the data, and one on the east edge uses values from the west end of the next row.
   k = std::clamp(k,0L,(long)RANGE_LATITUDE-2);
   l = std::clamp(l,0L,(long)RANGE_LONGITUDE-2);

   *i1 = k*RANGE_LONGITUDE + l;
   *i2 = k*RANGE_LONGITUDE + l+1;
   *i3 = (k+1)*RANGE_LONGITUDE + l;
   *i4 = (k+1)*RANGE_LONGITUDE + l+1;
}

void GetSpectralValues(Float64 lat,Float64 lng,const SpectralValues* pValues,Float64* pS1,Float64* pSs,Float64* pPGA)
{
   long i1,i2,i3,i4;
   GetSpectralValueIndies(lat,lng,&i1,&i2,&i3,&i4);

   // Don't assume that all four points are co-planar
   // Assume we have two triangles and we need to determine
   // which triangle forms the plane we want to evaluate
   //
   //  1          2
   //   +--------+ 
   //   |       /|
   //   |      / |
   //   |     /  |
   //   |    /   |
   //   |   /    |
   //   |  /     |
   //   | /      |
   //   |/       |
   //   +--------+
   //  3          4
   //

   WBFL::Geometry::Point2d pnt(lng, lat);
   
   WBFL::Geometry::Point2d pnt1(pValues[i1].lng,pValues[i1].lat);
   WBFL::Geometry::Point2d pnt2(pValues[i2].lng,pValues[i2].lat);
   WBFL::Geometry::Point2d pnt3(pValues[i3].lng,pValues[i3].lat);
   WBFL::Geometry::Point2d pnt4(pValues[i4].lng,pValues[i4].lat);

   bool bPntInTriangle = WBFL::Geometry::GeometricOperations::IsPointInTriangle(pnt, pnt1, pnt2, pnt3);

   WBFL::Geometry::Point3d pntA, pntB, pntC;

   if ( bPntInTriangle )
   {
      pntA.Move(pValues[i1].lng,pValues[i1].lat,pValues[i1].v1hz);
      pntB.Move(pValues[i2].lng,pValues[i2].lat,pValues[i2].v1hz);
      pntC.Move(pValues[i3].lng,pValues[i3].lat,pValues[i3].v1hz);
   }
   else
   {
      pntA.Move(pValues[i2].lng,pValues[i2].lat,pValues[i2].v1hz);
      pntB.Move(pValues[i3].lng,pValues[i3].lat,pValues[i3].v1hz);
      pntC.Move(pValues[i4].lng,pValues[i4].lat,pValues[i4].v1hz);
   }

   WBFL::Geometry::Plane3d plane;
   plane.ThroughPoints(pntA,pntB,pntC);
   *pS1 = plane.GetZ(lng,lat);

   if ( bPntInTriangle )
   {
      pntA.Move(pValues[i1].lng,pValues[i1].lat,pValues[i1].v5hz);
      pntB.Move(pValues[i2].lng,pValues[i2].lat,pValues[i2].v5hz);
      pntC.Move(pValues[i3].lng,pValues[i3].lat,pValues[i3].v5hz);
   }
   else
   {
      pntA.Move(pValues[i2].lng,pValues[i2].lat,pValues[i2].v5hz);
      pntB.Move(pValues[i3].lng,pValues[i3].lat,pValues[i3].v5hz);
      pntC.Move(pValues[i4].lng,pValues[i4].lat,pValues[i4].v5hz);
   }
   plane.ThroughPoints(pntA,pntB,pntC);
   *pSs = plane.GetZ(lng,lat);

   if ( bPntInTriangle )
   {
      pntA.Move(pValues[i1].lng,pValues[i1].lat,pValues[i1].vpga);
      pntB.Move(pValues[i2].lng,pValues[i2].lat,pValues[i2].vpga);
      pntC.Move(pValues[i3].lng,pValues[i3].lat,pValues[i3].vpga);
   }
   else
   {
      pntA.Move(pValues[i2].lng,pValues[i2].lat,pValues[i2].vpga);
      pntB.Move(pValues[i3].lng,pValues[i3].lat,pValues[i3].vpga);
      pntC.Move(pValues[i4].lng,pValues[i4].lat,pValues[i4].vpga);
   }
   plane.ThroughPoints(pntA,pntB,pntC);
   *pPGA = plane.GetZ(lng,lat);
}
