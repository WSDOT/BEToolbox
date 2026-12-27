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

/// \file PGStableNumbers.h
/// Exchanges the numbers in PGStable's windows with the data

#include "PGStableGridText.h"
#include <MfcTools\CustomDDX.h>
#include <System\Tokenizer.h>
#include <MathEx.h>
#include <cmath>
#include <map>

/// Shows and reads the numbers of one window.
///
/// A control shows fewer digits than a value has, so reading a number that the user didn't change would round it, and the
/// document would look changed. This class remembers the values, and only reads the texts that the user changed. A control
/// that is hidden keeps its value too, because the user couldn't correct it.
///
/// If a text isn't right, reading stops as it does in MFC's DDX functions: UpdateData returns FALSE. The user is told, unless
/// the window is read while the user is still typing (see CQuiet).
class CPGStableNumbers
{
public:
   using Limit = PGStableGridText::Limit;

   /// The user isn't told about texts that aren't right during the life of this object
   class CQuiet
   {
   public:
      explicit CQuiet(CPGStableNumbers& numbers) : m_Numbers(numbers), m_bOld(numbers.m_bQuiet) { m_Numbers.m_bQuiet = true; }
      ~CQuiet() { m_Numbers.m_bQuiet = m_bOld; }
      CQuiet(const CQuiet&) = delete;
      CQuiet& operator=(const CQuiet&) = delete;

   private:
      CPGStableNumbers& m_Numbers;
      bool m_bOld;
   };

   bool IsQuiet() const { return m_bQuiet; }

   template <class U>
   void UnitValue(CDataExchange* pDX, int nIDC, Float64& value, const U& measure, Limit limit = Limit::Any)
   {
      const std::_tstring unit = measure.UnitOfMeasure.UnitTag();
      if (pDX->m_bSaveAndValidate)
      {
         Read(pDX, nIDC, unit, limit, value, [&measure](Float64 number) { return WBFL::Units::ConvertToSysUnits(number, measure.UnitOfMeasure); });
      }
      else
      {
         DDX_UnitValue(pDX, nIDC, value, measure);
         Remember(pDX, nIDC, unit, value);
      }
   }

   /// Also shows the unit of measure
   template <class U>
   void UnitValue(CDataExchange* pDX, int nIDC, int nIDCTag, Float64& value, const U& measure, Limit limit = Limit::Any)
   {
      UnitValue(pDX, nIDC, value, measure, limit);
      DDX_Tag(pDX, nIDCTag, measure);
   }

   /// A number without a unit of measure
   void Number(CDataExchange* pDX, int nIDC, Float64& value, Limit limit = Limit::Any)
   {
      if (pDX->m_bSaveAndValidate)
      {
         Read(pDX, nIDC, _T(""), limit, value, [](Float64 number) { return number; });
      }
      else
      {
         DDX_Text(pDX, nIDC, value);
         Remember(pDX, nIDC, _T(""), value);
      }
   }

   /// A fraction that is shown as a percentage
   void Percentage(CDataExchange* pDX, int nIDC, Float64& value)
   {
      if (pDX->m_bSaveAndValidate)
      {
         Read(pDX, nIDC, _T("%"), Limit::Any, value, [](Float64 number) { return number / 100; });
      }
      else
      {
         DDX_Percentage(pDX, nIDC, value);
         Remember(pDX, nIDC, _T("%"), value);
      }
   }

   /// A sweep tolerance is mm/m in SI units, and the x of 1/x inch in 10 feet in US units
   void SweepTolerance(CDataExchange* pDX, int nIDC, Float64& value, bool bSI)
   {
      const LPCTSTR unit = bSI ? _T("mm/m") : _T("in/10 ft");
      if (pDX->m_bSaveAndValidate)
      {
         if (bSI)
            Read(pDX, nIDC, unit, Limit::ZeroOrMore, value, [](Float64 number) { return number / 1000; });
         else
            Read(pDX, nIDC, unit, Limit::Positive, value, [](Float64 number) { return 1.0 / (number * 120.0); }, true);
      }
      else
      {
         if (bSI)
         {
            Float64 tolerance = 1000 * value;
            DDX_Text(pDX, nIDC, tolerance);
         }
         else
         {
            // 0 stands for no sweep. The user can't enter it, but a file can have it.
            CString strText;
            strText.Format(_T("%.0f"), 0 < value ? ::RoundOff(1.0 / (value * 120.0), 1.0) : 0.0);
            pDX->m_pDlgWnd->SetDlgItemText(nIDC, strText);
         }
         Remember(pDX, nIDC, unit, value);
      }
   }

   /// Stops if value isn't in the range. Call it after the value was read.
   void CheckRange(CDataExchange* pDX, int nIDC, Float64 value, Float64 min, Float64 max, LPCTSTR lpszMessage) const
   {
      if (pDX->m_bSaveAndValidate && IsVisible(pDX, nIDC) && (value < min || max < value))
         Fail(pDX, nIDC, lpszMessage);
   }

   /// Stops reading the window
   [[noreturn]] void Fail(CDataExchange* pDX, int nIDC, LPCTSTR lpszMessage) const
   {
      if (!m_bQuiet)
      {
         pDX->PrepareEditCtrl(nIDC);
         AfxMessageBox(lpszMessage, MB_OK | MB_ICONEXCLAMATION);
         pDX->Fail(); // throws
      }
      AfxThrowUserException();
   }

private:
   struct Shown
   {
      CString Text;
      std::_tstring Unit;
      Float64 Value;
   };
   std::map<int, Shown> m_Shown; // key is the control's ID
   bool m_bQuiet = false;

   static bool IsVisible(CDataExchange* pDX, int nIDC)
   {
      // the style, not IsWindowVisible, because the whole window can be on a tab that isn't shown
      return (pDX->m_pDlgWnd->GetDlgItem(nIDC)->GetStyle() & WS_VISIBLE) != 0;
   }

   void Remember(CDataExchange* pDX, int nIDC, const std::_tstring& unit, Float64 value)
   {
      auto& shown = m_Shown[nIDC];
      pDX->m_pDlgWnd->GetDlgItem(nIDC)->GetWindowText(shown.Text);
      shown.Unit = unit;
      shown.Value = value;
   }

   template <class Convert>
   void Read(CDataExchange* pDX, int nIDC, const std::_tstring& unit, Limit limit, Float64& value, Convert convert, bool bWholeNumber = false) const
   {
      CString strText;
      pDX->m_pDlgWnd->GetDlgItem(nIDC)->GetWindowText(strText);

      const auto shown = m_Shown.find(nIDC);
      if (!IsVisible(pDX, nIDC))
      {
         if (shown != m_Shown.end())
            value = shown->second.Value;
         return;
      }

      // The text has a different meaning when the unit changed, for example from wind speed to wind pressure
      if (shown != m_Shown.end() && shown->second.Text == strText && shown->second.Unit == unit)
      {
         // a file can have a value that the user can't enter
         const auto old = shown->second.Value;
         if (limit == Limit::Any || 0 < old || (old == 0 && (limit == Limit::ZeroOrMore || bWholeNumber)))
         {
            value = old;
            return;
         }
      }

      strText.Trim();
      Float64 number;
      const bool bNumber = WBFL::System::Tokenizer::ParseDouble(strText, &number) && std::isfinite(number) && (!bWholeNumber || number == std::floor(number));
      if (!bNumber || (limit == Limit::Positive && number <= 0) || (limit == Limit::ZeroOrMore && number < 0))
      {
         Fail(pDX, nIDC, bWholeNumber ? _T("Enter a whole number that is more than zero.") :
            limit == Limit::Positive ? _T("Enter a number that is more than zero.") :
            limit == Limit::ZeroOrMore ? _T("Enter a number that is zero or more.") : _T("Enter a number."));
      }
      value = convert(number);
   }
};
