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

// GenCompDiaphramGrid.cpp : implementation file
//

#include "stdafx.h"
#include "GenCompDimensionGrid.h"
#include <EAF\EAFUtilities.h>
#include <EAF\EAFApp.h>

//GRID_IMPLEMENT_REGISTER(CGenCompDimensionGrid, CS_DBLCLKS, 0, 0, 0);

/////////////////////////////////////////////////////////////////////////////
// CGenCompDimensionGrid

CGenCompDimensionGrid::CGenCompDimensionGrid()
{
//   RegisterClass();
}

CGenCompDimensionGrid::~CGenCompDimensionGrid()
{
}

BEGIN_MESSAGE_MAP(CGenCompDimensionGrid, CGXGridWnd)
	//{{AFX_MSG_MAP(CGenCompDimensionGrid)
		// NOTE - the ClassWizard will add and remove mapping macros here.
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

void CGenCompDimensionGrid::Fill(const std::vector<GenCompPoint>& points)
{
   // The rows are replaced, so an edit that isn't finished and the undo list no longer have a meaning.
   // An undo would bring back values in the old units.
   TransferCurrentCell(FALSE);
   GetParam()->EnableUndo(FALSE);

   if (0 < GetRowCount())
      RemoveRows(1, GetRowCount());

   UpdateColumnHeaders();

   for (const auto& point : points)
      InsertRow(point);

   GetParam()->EmptyUndoList();
   GetParam()->EnableUndo(TRUE);
}

bool CGenCompDimensionGrid::ReadPoints(std::vector<GenCompPoint>& points)
{
   // Finish the edit in the current cell. If its value isn't right, OnValidateCell has said why and the grid shows it.
   if (!TransferCurrentCell())
      return false;

   const auto& unit = EAFGetApp()->GetDisplayUnits()->ComponentDim.UnitOfMeasure;

   // Check every cell. Cells that were pasted don't go through OnValidateCell.
   points.clear();
   for (ROWCOL row = 1; row <= GetRowCount(); row++)
   {
      GenCompPoint point;
      for (ROWCOL col = 1; col <= 2; col++)
      {
         if (!GenCompGrid::ParseText(GetCellValue(row, col), unit, col == 1 ? point.X : point.Y))
         {
            CString strMsg;
            strMsg.Format(_T("%s, point %d: %s must be a number"), m_strName.GetString(), (int)row, col == 1 ? _T("X") : _T("Y"));
            AfxMessageBox(strMsg, MB_OK | MB_ICONEXCLAMATION);
            SetCurrentCell(row, col, GX_SCROLLINVIEW | GX_DISPLAYEDITWND);
            return false;
         }
      }
      points.push_back(point);
   }
   return true;
}

/////////////////////////////////////////////////////////////////////////////
// CGenCompDimensionGrid message handlers

void CGenCompDimensionGrid::CustomInit(LPCTSTR lpszName)
{
   m_strName = lpszName;

   // Initialize the grid. For CWnd based grids this call is // 
   // essential. For view based grids this initialization is done 
   // in OnInitialUpdate.
	Initialize( );

	GetParam( )->EnableUndo(FALSE);

   const ROWCOL num_rows = 0;
   const ROWCOL num_cols = 2;

	SetRowCount(num_rows);
	SetColCount(num_cols);

		// Turn off selecting whole columns when clicking on a column header
	GetParam()->EnableSelection((WORD) (GX_SELFULL & ~GX_SELCOL & ~GX_SELTABLE));

   // disable left side
	SetStyleRange(CGXRange(0,0,num_rows,0), CGXStyle()
			.SetControl(GX_IDS_CTRL_HEADER)
			.SetEnabled(FALSE)          // disables usage as current cell
		);

   UpdateColumnHeaders();

   // make it so that text fits correctly in header row
	ResizeRowHeightsToFit(CGXRange(0,0,0,num_cols));

   // don't allow users to resize grids
   GetParam( )->EnableTrackColWidth(0); 
   GetParam( )->EnableTrackRowHeight(0); 

	SetFocus();

	GetParam( )->EnableUndo(TRUE);

//   EnableIntelliMouse();
}

void CGenCompDimensionGrid::AddPoint(const GenCompPoint& point)
{
   const BOOL bUndo = GetParam()->IsEnableUndo();
   GetParam()->EnableUndo(FALSE);
   InsertRow(point);
   GetParam()->EnableUndo(bUndo);
}

BOOL CGenCompDimensionGrid::ArePointsSelected()
{
	if (GetParam() == nullptr)
	{
      return FALSE;
	}

	CGXRangeList* pSelList = GetParam()->GetRangeList();
   return (pSelList->IsAnyCellFromCol(0) && pSelList->GetCount() == 1) ? TRUE : FALSE;
}

void CGenCompDimensionGrid::RemoveSelectedPoints()
{
   if (!ArePointsSelected())
      return;

   CGXRange range = GetParam()->GetRangeList()->GetHead();
   range.ExpandRange(1, 0, GetRowCount(), 0);

   // an edit in a row that is removed is lost with the row, right or wrong
   ROWCOL row, col;
   if (GetCurrentCell(row, col) && range.top <= row && row <= range.bottom)
      TransferCurrentCell(FALSE);

   RemoveRows(range.top, range.bottom);
}

void CGenCompDimensionGrid::InsertRow(const GenCompPoint& point)
{
   const auto& unit = EAFGetApp()->GetDisplayUnits()->ComponentDim.UnitOfMeasure;

   const ROWCOL nRow = GetRowCount() + 1;
   InsertRows(nRow, 1);

   SetStyleRange(CGXRange(nRow, 1), CGXStyle().SetValue(GenCompGrid::GetText(point.X, unit).c_str()).SetValueType(GX_VT_NUMERIC));
   SetStyleRange(CGXRange(nRow, 2), CGXStyle().SetValue(GenCompGrid::GetText(point.Y, unit).c_str()).SetValueType(GX_VT_NUMERIC));

   SetCurrentCell(nRow, GetLeftCol(), GX_SCROLLINVIEW | GX_DISPLAYEDITWND);
   Invalidate();
}

CString CGenCompDimensionGrid::GetCellValue(ROWCOL nRow, ROWCOL nCol)
{
    if (IsCurrentCell(nRow, nCol) && IsActiveCurrentCell())
    {
        CString s;
        CGXControl* pControl = GetControl(nRow, nCol);
        pControl->GetValue(s);
        return s;
  }
    else
        return GetValueRowCol(nRow, nCol);
}

// validate input
BOOL CGenCompDimensionGrid::OnValidateCell(ROWCOL nRow, ROWCOL nCol)
{
   CString s;
   GetControl(nRow, nCol)->GetCurrentText(s);

   Float64 value;
   if (0 < nCol && !GenCompGrid::ParseText(s, EAFGetApp()->GetDisplayUnits()->ComponentDim.UnitOfMeasure, value))
   {
      SetWarningText(_T("The value must be a number"));
      return FALSE;
   }

	return CGXGridWnd::OnValidateCell(nRow, nCol);
}

void CGenCompDimensionGrid::UpdateColumnHeaders()
{
   CEAFApp* pApp = EAFGetApp();
   const WBFL::Units::IndirectMeasure* pDispUnits = pApp->GetDisplayUnits();

   // set text along top row
   ROWCOL col = 0;
	SetStyleRange(CGXRange(0,col++), CGXStyle()
         .SetWrapText(TRUE)
         .SetHorizontalAlignment(DT_CENTER)
         .SetVerticalAlignment(DT_VCENTER)
			.SetEnabled(FALSE)          // disables usage as current cell
			.SetValue(_T(""))
		);

   CString strDimension;
   strDimension.Format(_T("X (%s)"),pDispUnits->ComponentDim.UnitOfMeasure.UnitTag().c_str());
	SetStyleRange(CGXRange(0,col++), CGXStyle()
         .SetWrapText(TRUE)
			.SetEnabled(FALSE)          // disables usage as current cell
         .SetHorizontalAlignment(DT_CENTER)
         .SetVerticalAlignment(DT_VCENTER)
			.SetValue(strDimension)
		);

   strDimension.Format(_T("Y (%s)"),pDispUnits->ComponentDim.UnitOfMeasure.UnitTag().c_str());
	SetStyleRange(CGXRange(0,col++), CGXStyle()
         .SetWrapText(TRUE)
			.SetEnabled(FALSE)          // disables usage as current cell
         .SetHorizontalAlignment(DT_CENTER)
         .SetVerticalAlignment(DT_VCENTER)
			.SetValue(strDimension)
         );
}

#if defined _DEBUG
void CGenCompDimensionGrid::AssertValid() const
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   CGXGridWnd::AssertValid();
}
#endif
