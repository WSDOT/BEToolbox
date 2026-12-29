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

/// \file CurvelRoadwayData.h
/// Converts a Curvel model to the roadway data of PGSuper and PGSplice, and back. No MFC.

#include "CurvelModel.h"
#include <IFace\RoadwayData.h>

/// Sets the vertical curve of the model to one of the curves of a PGSuper profile. The curve must be symmetric.
/// If the profile doesn't have vertical curves, the model gets a curve of zero length and curveIdx isn't used.
void SetVerticalCurve(CurvelModel& model, const ProfileData2& profile, IndexType curveIdx);

/// Creates a PGSuper profile with the vertical curve of the model
ProfileData2 CreateProfileData(const CurvelModel& model);

/// Creates the PGSuper roadway sections with the superelevation of the model. The alignment is at the profile grade line,
/// because Curvel's section data doesn't say where it is.
RoadwaySectionData CreateRoadwaySectionData(const CurvelModel& model);
