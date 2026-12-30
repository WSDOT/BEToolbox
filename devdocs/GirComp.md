GirComp Tool {#BEToolbox_GirComp}
============
The GirComp tool (`*.GirComp`) computes the section properties of steel girders with a concrete slab. The girders are entered in a grid, one in each row. A girder is a rolled section, a general section, or built up from plates.

| Class | What it does |
|-------|--------------|
| `CompositeGirder` | One girder: its dimensions, `FindError`, `ComputeGirderProperties` and `ComputeCompositeProperties`. No MFC. |
| `RolledSection` | One AISC W-shape. `GetRolledSections` has them all. No MFC. |
| `GirCompGrid` | The grid's list of columns, and the text in its cells. No MFC. |
| `CGirCompModel` | The girders in a document and the file format. No MFC. |
| `CGirCompDimensionGrid` | The grid window. |
| `CGirCompSession` | The model, its files and the report, without a window. See \ref BEToolbox_Sessions. |
| `CGirCompDoc` | The document of the window. It has a session. `SetGirders` changes it and updates the report. |
| `CGirCompChapterBuilder` | Writes the report. |

What the results mean
---------------------
The modular ratio N is Egirder/Eslab. The calculation uses N for the girder's modulus and 1 for the slab's.
`CompositeGirderProperties` has the composite I, St and Sb twice: `Steel` is transformed to the **girder's** modulus and `Concrete` to the **slab's**, which is N times larger. M/S is the stress in that material. `SSlab`, for the top of the slab, is only for concrete. Q is for steel, so the shear flow is VQ/I with `Steel.I`. `ExplainStresses` writes this in the report.

Older versions only reported I, St and Sb for concrete, without saying so. The unit tests `Composite_HandCalculation` and `Composite_UserGuideExample` check the results.

The grid
--------
The rules for a grid in any tool are in \ref BEToolbox_BoxGdr. This grid also has columns that depend on the type of girder:
- `GirCompGrid::Columns` says for each type if a column is hidden, shown (from the rolled section), or entered. The cells' style, the reading and `FindError` all use it.
- Only the entered cells are read. A hidden cell is often empty or has an old value.
- A cell's style must not change in `OnModifyCell`: the grid could destroy the edit control while Windows is still using it. `CGirCompDimensionGrid` posts a message to itself, and changes the row's cells after that.
- The type or shape can change without `OnModifyCell`, by paste or undo. `UpdateCells` is called again when the grid is read.
- Rows 0 and 1 are headings. Row 1 can be selected, so check the selection before removing rows.

File format
-----------
There is one version, 1.0. All values are in system units. Every value is in the file for every type of girder. Those that the type doesn't use are zero, and earlier versions wrote left over numbers, so they are ignored. A rolled section's properties come from the program's list, not the file. A file is rejected if a value is missing or isn't a number, or if the type or the rolled section isn't one that the program knows.
