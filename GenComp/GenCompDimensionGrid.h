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

// GenCompDimensionGrid.h : header file
//
#include "GenCompModel.h"

/////////////////////////////////////////////////////////////////////////////
// CGenCompDimensionGrid window

class CGenCompDimensionGrid : public CGXGridWnd
{
	//GRID_DECLARE_REGISTER()
// Construction
public:
	CGenCompDimensionGrid();

// Attributes
public:

// Operations
public:
   /// Fills the grid, in the current display units
   void Fill(const std::vector<GenCompPoint>& points);

   /// Reads every row, including a cell that is being edited. If a cell isn't right, tells the user which one,
   /// makes it the current cell, and returns false.
   bool ReadPoints(std::vector<GenCompPoint>& points);

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CGenCompDimensionGrid)
	//}}AFX_VIRTUAL

// Implementation
public:
	virtual ~CGenCompDimensionGrid();

	// Generated message map functions
protected:
	//{{AFX_MSG(CGenCompDimensionGrid)
		// NOTE - the ClassWizard will add and remove member functions here.
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

   void InsertRow(const GenCompPoint& point);

   // virtual overrides for grid
   virtual BOOL OnValidateCell(ROWCOL nRow, ROWCOL nCol) override;

   void UpdateColumnHeaders();

   CString m_strName; ///< name of the shape, for messages

public:
   // custom stuff for grid
   void CustomInit(LPCTSTR lpszName);
   
   /// Adds a row at the end
   void AddPoint(const GenCompPoint& point);
   BOOL ArePointsSelected();
   void RemoveSelectedPoints();

   // get a cell value whether is is selected or not
   CString GetCellValue(ROWCOL nRow, ROWCOL nCol);


#if defined _DEBUG
   void AssertValid() const;
#endif
};

/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Developer Studio will insert additional declarations immediately before the previous line.
