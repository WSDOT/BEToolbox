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

// This file doesn't use the precompiled header (stdafx.h), because the unit test project compiles it too

#include "BoxGirder.h"
#include <GeomModel\CompositeShape.h>
#include <GeomModel\Polygon.h>
#include <GeomModel\ShapeProperties.h>
#include <System\CheckedRead.h>
#include <System\Checks.h>
#include <System\Tokenizer.h>
#include <Units\Convert.h>
#include <algorithm>

using namespace WBFL::System;

BoxGirderDimensions::BoxGirderDimensions()
{
   D = WBFL::Units::ConvertToSysUnits(8.0, WBFL::Units::Measure::Feet);
   T = WBFL::Units::ConvertToSysUnits(12.0, WBFL::Units::Measure::Inch);
   N = 3;
   W = WBFL::Units::ConvertToSysUnits(24.0, WBFL::Units::Measure::Feet);
   ST = WBFL::Units::ConvertToSysUnits(7.5, WBFL::Units::Measure::Inch);
   SB = WBFL::Units::ConvertToSysUnits(7.0, WBFL::Units::Measure::Inch);
   FT = WBFL::Units::ConvertToSysUnits(6.0, WBFL::Units::Measure::Inch);
   FB = WBFL::Units::ConvertToSysUnits(6.0, WBFL::Units::Measure::Inch);
   EL = WBFL::Units::ConvertToSysUnits(5.0, WBFL::Units::Measure::Feet);
   CL = WBFL::Units::ConvertToSysUnits(8.5, WBFL::Units::Measure::Inch);
   BL = WBFL::Units::ConvertToSysUnits(1.21, WBFL::Units::Measure::Feet);
   ER = WBFL::Units::ConvertToSysUnits(5.0, WBFL::Units::Measure::Feet);
   CR = WBFL::Units::ConvertToSysUnits(8.5, WBFL::Units::Measure::Inch);
   BR = WBFL::Units::ConvertToSysUnits(1.21, WBFL::Units::Measure::Feet);

}

std::optional<std::_tstring> BoxGirderDimensions::FindError() const
{
   // Values that just fit can be off by a rounding error after a change of units
   constexpr Float64 tolerance = 1.0e-6; // [m]

   for (auto value : { D, T, W, ST, SB, FT, FB, EL, CL, BL, ER, CR, BR })
   {
      if (!(0 <= value && value <= MaxDimension)) // true for NaN
         return _T("The dimensions must be zero or more, and not more than 1000 m (3280 ft).");
   }

   if (N < 1 || MaxWebs < N)
      return _T("The number of webs must be from 1 to ") + std::to_tstring(MaxWebs) + _T(".");

   if (D <= 0 || W <= 0 || T <= 0)
      return _T("D, W and T must be greater than zero.");

   if (D + tolerance < (std::max)({ CL, BL, CR, BR }))
      return _T("CL, BL, CR and BR can't be more than D.");

   if (1 < N) // with one web there are no voids
   {
      const Float64 voidHeight = D - ST - SB;
      const Float64 voidWidth = (W - N * T) / (N - 1);
      if (voidHeight <= tolerance)
         return _T("The slabs, ST and SB, leave no room for the voids.");

      if (voidWidth <= tolerance)
         return _T("The webs are wider than the box, W.");

      if (voidHeight + tolerance < FT + FB || voidWidth / 2 + tolerance < (std::max)(FT, FB))
         return _T("The fillets, FT and FB, don't fit in the voids.");
   }

   return std::nullopt;
}

BoxGirderProperties BoxGirderDimensions::ComputeProperties() const
{
   PRECONDITION(!FindError().has_value());

   WBFL::Geometry::CompositeShape compositeShape;

   WBFL::Geometry::Polygon mainShape;

   mainShape.AddPoint(0,0);
   mainShape.AddPoint(W/2,0);
   mainShape.AddPoint(W/2,D-BR);
   mainShape.AddPoint(W/2+ER,D-CR);
   mainShape.AddPoint(W/2+ER,D);
   mainShape.AddPoint(-(W/2+EL),D);
   mainShape.AddPoint(-(W/2+EL),D-CL);
   mainShape.AddPoint(-W/2,D-BL);
   mainShape.AddPoint(-W/2,0);
   mainShape.AddPoint(0,0);

   compositeShape.AddShape(mainShape, WBFL::Geometry::CompositeShape::ShapeType::Solid);

   Float64 H = D - ST - SB; // void height
   const IndexType nVoids = N-1;
   Float64 V = (0 < nVoids ? (W - N*T)/nVoids : 0.0); // void width
   Float64 S = V + T; // void spacing
   Float64 xOffset = (0 < nVoids ? -S*(nVoids-1)/2 : 0.0);
   Float64 yOffset = SB;

   for (IndexType voidIdx = 0; voidIdx < nVoids; voidIdx++ )
   {
      WBFL::Geometry::Polygon voidShape;

      Float64 x1,x2,x3,x4,x5;
      Float64 y1,y2,y3,y4,y5;
      x1 = 0;                   y1 = 0;
      x2 = V/2 - FB; y2 = 0;
      x3 = V/2;                 y3 = FB;
      x4 = V/2;                 y4 = H - FT;
      x5 = V/2 - FT; y5 = H;

      voidShape.AddPoint(x1,y1);
      voidShape.AddPoint(x2,y2);
      voidShape.AddPoint(x3,y3);
      voidShape.AddPoint(x4,y4);
      voidShape.AddPoint(x5,y5);
      voidShape.AddPoint(-x5,y5);
      voidShape.AddPoint(-x4,y4);
      voidShape.AddPoint(-x3,y3);
      voidShape.AddPoint(-x2,y2);
      voidShape.AddPoint(-x1,y1);

      voidShape.Offset(xOffset, yOffset);
      compositeShape.AddShape(voidShape, WBFL::Geometry::CompositeShape::ShapeType::Void);

      xOffset += S;
   }

   const auto shape = compositeShape.GetProperties();

   BoxGirderProperties properties;
   properties.Area = shape.GetArea();
   properties.I = shape.GetIxx();
   properties.Yt = shape.GetYtop();
   properties.Yb = shape.GetYbottom();
   properties.Zt = properties.I / properties.Yt;
   properties.Zb = properties.I / properties.Yb;
   properties.Weight = properties.Area * WBFL::Units::ConvertToSysUnits(160.0, WBFL::Units::Measure::PCF);
   return properties;
}

namespace BoxGirderGrid
{
   // in the order of the grid's columns
   const std::array<Column, 14> Columns
   {
      Column{ _T("D"), &BoxGirderDimensions::D, Unit::SpanLength, false },
      Column{ _T("T"), &BoxGirderDimensions::T, Unit::ComponentDim, false },
      Column{ _T("No."), nullptr, Unit::None, false },
      Column{ _T("W"), &BoxGirderDimensions::W, Unit::SpanLength, false },
      Column{ _T("ST"), &BoxGirderDimensions::ST, Unit::ComponentDim, true },
      Column{ _T("SB"), &BoxGirderDimensions::SB, Unit::ComponentDim, true },
      Column{ _T("FT"), &BoxGirderDimensions::FT, Unit::ComponentDim, true },
      Column{ _T("FB"), &BoxGirderDimensions::FB, Unit::ComponentDim, true },
      Column{ _T("EL"), &BoxGirderDimensions::EL, Unit::SpanLength, true },
      Column{ _T("CL"), &BoxGirderDimensions::CL, Unit::ComponentDim, true },
      Column{ _T("BL"), &BoxGirderDimensions::BL, Unit::SpanLength, true },
      Column{ _T("ER"), &BoxGirderDimensions::ER, Unit::SpanLength, true },
      Column{ _T("CR"), &BoxGirderDimensions::CR, Unit::ComponentDim, true },
      Column{ _T("BR"), &BoxGirderDimensions::BR, Unit::SpanLength, true },
   };

   static const WBFL::Units::Length& GetUnit(Unit unit, const WBFL::Units::IndirectMeasure& units)
   {
      return unit == Unit::SpanLength ? units.SpanLength.UnitOfMeasure : units.ComponentDim.UnitOfMeasure;
   }

   std::_tstring GetHeading(std::size_t column, const WBFL::Units::IndirectMeasure& units)
   {
      const auto& col = Columns.at(column);
      std::_tstring heading(col.Name);
      if (col.pValue)
         heading += _T(" (") + GetUnit(col.Units, units).UnitTag() + _T(")");
      return heading;
   }

   std::_tstring GetText(const BoxGirderDimensions& girder, std::size_t column, const WBFL::Units::IndirectMeasure& units)
   {
      const auto& col = Columns.at(column);
      if (col.pValue == nullptr)
         return std::to_tstring(girder.N);

      // 13 digits, so the value doesn't change when it is read back
      TCHAR text[64];
      _stprintf_s(text, _T("%.13g"), WBFL::Units::ConvertFromSysUnits(girder.*col.pValue, GetUnit(col.Units, units)));
      return text;
   }

   bool SetText(BoxGirderDimensions& girder, std::size_t column, LPCTSTR text, const WBFL::Units::IndirectMeasure& units, std::_tstring* pError)
   {
      PRECONDITION_NOT_NULL(text);
      PRECONDITION_NOT_NULL(pError);
      const auto& col = Columns.at(column);

      if (col.pValue == nullptr)
      {
         long nWebs;
         if (!Tokenizer::ParseLong(text, &nWebs) || nWebs < 1 || static_cast<long>(BoxGirderDimensions::MaxWebs) < nWebs)
         {
            *pError = _T("The number of webs must be a whole number from 1 to ") + std::to_tstring(BoxGirderDimensions::MaxWebs);
            return false;
         }
         girder.N = nWebs;
         return true;
      }

      Float64 value;
      if (!Tokenizer::ParseDouble(text, &value) || value < 0 || (value == 0 && !col.bCanBeZero))
      {
         *pError = std::_tstring(col.Name) + (col.bCanBeZero ? _T(" must be a number that is zero or more") : _T(" must be a number greater than zero"));
         return false;
      }
      value = WBFL::Units::ConvertToSysUnits(value, GetUnit(col.Units, units));
      if (BoxGirderDimensions::MaxDimension < value)
      {
         *pError = std::_tstring(col.Name) + _T(" can't be more than 1000 m (3280 ft)");
         return false;
      }
      girder.*col.pValue = value;
      return true;
   }
}

namespace
{
   const TCHAR* const UnitName = _T("BoxGdr");
   constexpr Float64 CurrentVersion = 1.0;
   constexpr IndexType MaxGirders = 10000; // far more than a person enters; a damaged file can say anything

   void BeginUnit(IStructuredLoad* pLoad, LPCTSTR name)
   {
      if (BeginRequiredUnit(pLoad, name) != CurrentVersion) // there is only one version
         THROW_LOAD(BadVersion, pLoad);
   }

   void EndUnit(IStructuredLoad* pLoad)
   {
      if (!pLoad->EndUnit())
         THROW_LOAD(InvalidFileFormat, pLoad);
   }
}

void CBoxGirderModel::Save(IStructuredSave* pSave, WBFL::EAF::UnitMode unitMode) const
{
   PRECONDITION_NOT_NULL(pSave);
   pSave->BeginUnit(UnitName, CurrentVersion);
   pSave->Property(_T("Units"), static_cast<Int32>(unitMode));
   pSave->Property(_T("ProblemCount"), static_cast<Uint64>(Girders.size()));
   pSave->BeginUnit(_T("Problems"), CurrentVersion);
   for (const auto& girder : Girders)
   {
      pSave->BeginUnit(_T("Dimensions"), CurrentVersion);
      pSave->Property(_T("D"), girder.D);
      pSave->Property(_T("T"), girder.T);
      pSave->Property(_T("N"), static_cast<Uint64>(girder.N));
      pSave->Property(_T("W"), girder.W);
      pSave->Property(_T("ST"), girder.ST);
      pSave->Property(_T("SB"), girder.SB);
      pSave->Property(_T("FT"), girder.FT);
      pSave->Property(_T("FB"), girder.FB);
      pSave->Property(_T("EL"), girder.EL);
      pSave->Property(_T("CL"), girder.CL);
      pSave->Property(_T("BL"), girder.BL);
      pSave->Property(_T("ER"), girder.ER);
      pSave->Property(_T("CR"), girder.CR);
      pSave->Property(_T("BR"), girder.BR);
      pSave->EndUnit(); // Dimensions
   }
   pSave->EndUnit(); // Problems
   pSave->EndUnit(); // BoxGdr
}

WBFL::EAF::UnitMode CBoxGirderModel::Load(IStructuredLoad* pLoad)
{
   PRECONDITION_NOT_NULL(pLoad);

   BeginUnit(pLoad, UnitName);
   auto unitMode = ReadEnum(pLoad, _T("Units"), { WBFL::EAF::UnitMode::SI, WBFL::EAF::UnitMode::US });
   auto nGirders = ReadCount(pLoad, _T("ProblemCount"), MaxGirders);

   std::vector<BoxGirderDimensions> girders;
   BeginUnit(pLoad, _T("Problems"));
   for (IndexType i = 0; i < nGirders; i++)
   {
      BoxGirderDimensions girder;
      BeginUnit(pLoad, _T("Dimensions"));
      girder.D = Read<Float64>(pLoad, _T("D"));
      girder.T = Read<Float64>(pLoad, _T("T"));
      girder.N = ReadCount(pLoad, _T("N"), BoxGirderDimensions::MaxWebs);
      if (girder.N == 0)
      {
         std::_tstring text(_T("0"));
         ThrowLoadError(XStructuredLoad::Reason::BadValue, pLoad, _T("N"), &text, _T("one or more webs"), std::source_location::current());
      }
      girder.W = Read<Float64>(pLoad, _T("W"));
      girder.ST = Read<Float64>(pLoad, _T("ST"));
      girder.SB = Read<Float64>(pLoad, _T("SB"));
      girder.FT = Read<Float64>(pLoad, _T("FT"));
      girder.FB = Read<Float64>(pLoad, _T("FB"));
      girder.EL = Read<Float64>(pLoad, _T("EL"));
      girder.CL = Read<Float64>(pLoad, _T("CL"));
      girder.BL = Read<Float64>(pLoad, _T("BL"));
      girder.ER = Read<Float64>(pLoad, _T("ER"));
      girder.CR = Read<Float64>(pLoad, _T("CR"));
      girder.BR = Read<Float64>(pLoad, _T("BR"));
      EndUnit(pLoad); // Dimensions
      girders.push_back(girder);
   }
   EndUnit(pLoad); // Problems
   EndUnit(pLoad); // BoxGdr

   Girders = std::move(girders);
   return unitMode;
}
