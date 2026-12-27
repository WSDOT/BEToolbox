BoxGdr Tool {#BEToolbox_BoxGdr}
===========
The BoxGdr tool (`*.BoxGdr`) computes the section properties of box girders. The girders are entered in a grid, one in each row.

| Class | What it does |
|-------|--------------|
| `BoxGirderDimensions` | One girder: its dimensions, `FindError` and `ComputeProperties`. No MFC. |
| `BoxGirderGrid` | The grid's list of columns, and the text in its cells. No MFC. |
| `CBoxGirderModel` | The girders in a document and the file format. No MFC. |
| `CBoxGdrDimensionGrid` | The grid window. |
| `CBoxGdrSession` | The model, its files and the report, without a window. See \ref BEToolbox_Sessions. |
| `CBoxGdrDoc` | The document of the window. It has a session. `SetGirders` changes it and updates the report. |
| `CBoxGdrChapterBuilder` | Writes the report. |

The grid
--------
`BoxGirderGrid::Columns` is the only place that says which column has which dimension, its units, and whether it can be zero. The headings, the cells' text and the checks all use it. Don't use column numbers anywhere else.

Rules for a grid in any tool:
- Finish the edit in the current cell (`TransferCurrentCell`) before reading the grid, and stop if it returns `FALSE`.
- Check every cell when the grid is read. `OnValidateCell` is only called for cells the user typed in, not for pasted ones.
- Never read a row that isn't there. Row 0 has the headings, and an empty grid has no other row.
- When the grid is filled again, for example in other units, cancel the edit in progress and empty the undo list. An undo would bring back values in the old units.
- Change the document through one function that marks it as modified and updates the report.

Sections that can't be built
----------------------------
A section can have good numbers and still not be possible, for example webs that are wider than the box. `FindError` says for the user what is wrong. The report shows that text in place of the properties. Such a file still opens, so the user can correct it.

File format
-----------
There is one version, 1.0. All values are in system units. A file is rejected if a value is missing or isn't a number, or if the number of webs isn't from 1 to 1000.
