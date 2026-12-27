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

/// \file PGStableProjectCriteria.h
/// Puts values from the PGSuper library into the model. The program, unit tests and other users of the model all use
/// these functions, so the same library entry always gives the same input.

#include "PGStableModel.h"

struct LiftingCriteria;
struct HaulingCriteria;

/// Uses the project criteria for lifting, hauling and one end seated. One end seated doesn't have its own project
/// criteria. It is the girder on the truck with one end lifted off, so it uses the criteria for hauling at the normal
/// crown slope, without impact. Returns true if the model changed.
bool BETCLASS ApplyProjectCriteria(CPGStableModel& model, const LiftingCriteria& lifting, const HaulingCriteria& hauling);

/// The values of a haul truck in the library
struct PGStableHaulTruck
{
   Float64 GirderBottomHeight = 0; ///< above the roadway
   Float64 RollCenterHeight = 0; ///< above the roadway
   Float64 AxleWidth = 0;
   Float64 RollStiffness = 0;
   Float64 MaxDistanceBetweenBunkPoints = 0;
   Float64 MaxLeadingOverhang = 0;
   Float64 MaxGirderWeight = 0;
};

/// Uses a haul truck for hauling. Returns true if the model changed.
bool BETCLASS ApplyHaulingTruck(CPGStableModel& model, const PGStableHaulTruck& truck);

/// Uses a haul truck for one end seated. The limits for bunk points, overhang and weight aren't checked for this case.
/// Returns true if the model changed.
bool BETCLASS ApplyOneEndSeatedTruck(CPGStableModel& model, const PGStableHaulTruck& truck);
