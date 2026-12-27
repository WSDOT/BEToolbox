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

#include "PGStableGrid.h"

/// The rows of longitudinal reinforcement in the top of a prismatic girder
class CPGStableLongRebarGrid : public CPGStableValueGrid<std::vector<CPGStableLongitudinalRebarData::RebarRow>>
{
public:
   CPGStableLongRebarGrid();

   /// The bars that the user can choose depend on the material
   void SetMaterial(WBFL::Materials::Rebar::Type type, WBFL::Materials::Rebar::Grade grade);

   /// Inserts a row above the selected row or the current cell, or at the end if there isn't one. If a cell isn't right, the
   /// user is told and nothing is inserted.
   void InsertRebarRow();

protected:
   virtual PGStableGridText::Rows GetDefaultItem() const override;
   virtual std::optional<PGStableGridText::RowError> FindError(const PGStableGridText::Rows& rows) const override;
   virtual std::_tstring GetChoices(IndexType column) const override;
   virtual void FromRows(const PGStableGridText::Rows& rows, std::vector<CPGStableLongitudinalRebarData::RebarRow>& values) const override;

private:
   WBFL::Materials::Rebar::Type m_Type = WBFL::Materials::Rebar::Type::A615;
   WBFL::Materials::Rebar::Grade m_Grade = WBFL::Materials::Rebar::Grade::Grade60;
};
