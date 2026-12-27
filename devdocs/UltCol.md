UltCol Tool {#BEToolbox_UltCol}
===========
The UltCol tool (`*.UltCol`) computes the interaction diagram of a circular reinforced concrete column. The analysis is in `WBFL::RCSection::CircularColumn`.

| Class | What it does |
|-------|--------------|
| `CUltColModel` | The column, the strain limits, `FindError`, `ComputeInteraction`, and the file format. No MFC. |
| `CUltColSession` | The model, its files and the report, without a window. See \ref BEToolbox_Sessions. |
| `CUltColDoc` | The document of the window. It has a session. `SetModel` changes it and updates the report. |
| `CUltColDlgBar` | The input panel. It refuses a column that can't be analyzed. |
| `CUltColChapterBuilder` | Writes the report and draws the graph. It doesn't calculate. |

The library gives axial forces with tension positive. `UltColPoint`, the report and the graph have compression positive.

A file with a column that can't be analyzed, such as one with too much cover, still opens. The report says what is wrong, so the user can correct it.

File format
-----------
All values are in system units.

| Version | Change |
|---------|--------|
| 1.0 | First version |
| 2.0 | Added `ecl` and `etl`. An older file gets the values of a new document. |

Graphs in reports
-----------------
The graph is drawn into a `CImage`, and `WBFL::Reporter::CreatePngImage` makes a picture for the report from it. There are no picture files. Do the same in any tool that draws a graph in a report.
