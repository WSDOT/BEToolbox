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

// GirCompDimensionGrid.h : header file
//
#include "GirCompDoc.h"

/////////////////////////////////////////////////////////////////////////////
// CGirCompDimensionGrid window

class CGirCompDimensionGrid : public CGXGridWnd
{
	//GRID_DECLARE_REGISTER()
// Construction
public:
	CGirCompDimensionGrid();

// Attributes
public:

// Operations
public:
   void DoDataExchange(CDataExchange* pDX);

   void OnUnitsModeChanged();

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CGirCompDimensionGrid)
	//}}AFX_VIRTUAL

// Implementation
public:
	virtual ~CGirCompDimensionGrid();

	// Generated message map functions
protected:
	//{{AFX_MSG(CGirCompDimensionGrid)
		// NOTE - the ClassWizard will add and remove member functions here.
	//}}AFX_MSG
   afx_msg LRESULT OnSectionChanged(WPARAM wParam,LPARAM lParam);
	DECLARE_MESSAGE_MAP()

   void InsertRow(const CompositeGirder& girder);
   void SetRowNumber(ROWCOL nRow);

   /// Fills the grid from the document, in the current display units
   void Fill();

   /// Reads every row, including a cell that is being edited. If a cell isn't right, tells the user which one,
   /// makes it the current cell, and returns false.
   bool ReadGirders(std::vector<CompositeGirder>& girders);

   /// Gets the rows of the selected problems. Returns false if none are selected.
   bool GetSelectedProblems(ROWCOL& top, ROWCOL& bottom);

   // virtual overrides for grid
   virtual BOOL OnValidateCell(ROWCOL nRow, ROWCOL nCol) override;
   virtual void OnModifyCell(ROWCOL nRow,ROWCOL nCol) override;
   virtual BOOL OnEndEditing(ROWCOL nRow,ROWCOL nCol) override;

   void UpdateColumnHeaders();

   /// Hides, shows or enables a row's cells for its type of girder, and shows its rolled section's properties
   void UpdateCells(ROWCOL nRow);
   void EnableCell(ROWCOL nRow, ROWCOL nCol, GirCompGrid::Use use);
   void ResizeColumns();

public:
   // custom stuff for grid
   void CustomInit();
   void AddProblem();

   void RemoveSelectedProblems();
   BOOL AreProblemsSelected();

   // get a cell value whether is is selected or not
   CString GetCellValue(ROWCOL nRow, ROWCOL nCol);


#if defined _DEBUG
   void AssertValid() const;
#endif
};

/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Developer Studio will insert additional declarations immediately before the previous line.
