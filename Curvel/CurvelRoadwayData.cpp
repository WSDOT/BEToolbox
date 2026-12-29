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

#include <WBFLTypes.h>
#include "CurvelRoadwayData.h"
#include <MathEx.h>

void SetVerticalCurve(CurvelModel& model, const ProfileData2& profile, IndexType curveIdx)
{
   // Before the first curve
   model.EntryGrade = profile.Grade;
   model.ExitGrade = profile.Grade;
   model.Length = 0.0;
   model.PVIStation = profile.Station;
   model.PVIElevation = profile.Elevation;
   if (profile.VertCurves.empty())
      return; // a curve of zero length

   // Go from PVI to PVI, as PGSuper does when it creates the profile. The exit grade of a curve is the entry grade of the next one,
   // so the entry grade and the PVI elevation of a curve depend on all the curves before it.
   PRECONDITION_INDEX(curveIdx, profile.VertCurves.size());
   for (IndexType i = 0; i <= curveIdx; i++)
   {
      const auto& curve = profile.VertCurves[i];
      model.EntryGrade = model.ExitGrade;
      model.PVIElevation += model.EntryGrade * (curve.PVIStation - model.PVIStation);
      model.PVIStation = curve.PVIStation;
      model.ExitGrade = curve.ExitGrade;
      model.Length = curve.L1 + curve.L2;
   }
}

ProfileData2 CreateProfileData(const CurvelModel& model)
{
   ProfileData2 profile;
   profile.Station = model.PVIStation;
   profile.Elevation = model.PVIElevation;
   profile.Grade = model.EntryGrade;

   VertCurveData curve;
   curve.PVIStation = model.PVIStation;
   curve.ExitGrade = model.ExitGrade;
   curve.L1 = model.Length; // the full length, because L2 is zero
   curve.L2 = 0;
   profile.VertCurves.push_back(curve);
   return profile;
}

RoadwaySectionData CreateRoadwaySectionData(const CurvelModel& model)
{
   // Curvel's offset is from the crown point to the profile grade line (PGL), and more than zero if the PGL is right of the crown.
   // PGSuper numbers the points between the segments from left to right, starting at 1.
   //
   //    offset > 0:  left slope, 1 = crown, right slope, 2 = PGL, right slope
   //    offset < 0:  left slope, 1 = PGL, left slope, 2 = crown, right slope
   //
   // Curvel's section data doesn't say where the alignment is. It is put at the PGL.
   const Float64 offset = model.ProfileGradeOffset;
   const bool bOffset = !IsZero(offset);
   const bool bRight = bOffset && 0 < offset;

   RoadwaySectionData section;
   section.slopeMeasure = RoadwaySectionData::RelativeToAlignmentPoint;
   section.NumberOfSegmentsPerSection = bOffset ? 3 : 2;
   section.ProfileGradePointIdx = bRight ? 2 : 1;
   section.AlignmentPointIdx = section.ProfileGradePointIdx;

   for (const auto& point : model.Superelevation)
   {
      RoadwaySectionTemplate sectionTemplate;
      sectionTemplate.Station = point.Station;
      sectionTemplate.LeftSlope = point.LeftSlope;
      sectionTemplate.RightSlope = point.RightSlope;

      if (bOffset)
      {
         // The segment between the crown and the PGL. Curvel measures its slope going away from the crown.
         // PGSuper measures it going away from the alignment point, which is toward the crown, so the sign changes.
         RoadwaySegmentData segment;
         segment.Length = fabs(offset);
         segment.Slope = -(bRight ? point.RightSlope : point.LeftSlope);
         sectionTemplate.SegmentDataVec.push_back(segment);
      }

      section.RoadwaySectionTemplates.push_back(sectionTemplate);
   }

   return section;
}
