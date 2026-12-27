Bearing Tool {#BEToolbox_Bearing}
============
The Bearing tool (BrgCalc, `*.brgcalc`) checks an elastomeric bearing by AASHTO LRFD Method A or Method B. The checks themselves are in WBFL's `EngTools` library.

| Class | What it does |
|-------|--------------|
| `CBearingModel` | The bearing, its loads and the criteria; the check; the file format. No MFC. |
| `CBearingSession` | The model, its files and the report, without a window. See \ref BEToolbox_Sessions. |
| `CBearingDoc` | The document of the window. It has a session. `SetModel` changes it and updates the report. |
| `CBearingDialogBar` | The input panel. Checks what the user enters. |
| `CBearingChildFrame` | Handles the panel's buttons: update, method, specification and units. |
| `CBearingChapterBuilder` | Writes the report from the result of `CBearingModel::Check`. |

The criteria keep their own copy of the bearing
-----------------------------------------------
`WBFL::EngTools::BearingDesignCriteria` computes the allowable values from its own copy of the bearing and loads. If that copy isn't updated, the bearing is checked against the allowable values of another bearing, and nothing fails. Before `CBearingModel` that happened when a file was opened, until the user pressed Update.

`CBearingModel::Set` is the only way to change a bearing, and it changes all three together. `Check_AllowableValuesAreForThisBearing` tests it, including after a file is opened.

File format
-----------
| Version | Change |
|---------|--------|
| 1.0 | First version |
| 1.1 | Added `Use_External_Plates` |
| 1.2 | Added `Specification`. `Analysis_Method_A` became `Analysis_Method`, with the same values: 0 is Method A, 1 is Method B |

All values are in system units. The display units are saved too, and the program changes to them only after the whole bearing was read.

What an older file doesn't have is as in a new document. Rejected files: a newer version, a missing or unreadable value, a size, modulus or thickness that isn't greater than zero, no layers, or an edition the tool doesn't offer. A maximum shear modulus less than the minimum is accepted, because Method B doesn't use the maximum; the input panel checks it for Method A.

Tests
-----
`BEToolboxUnitTests` has the tests for BEToolbox's own tools. `BEToolbox.dll` doesn't export the tools' classes, so the test project compiles them. For that they can't use MFC or the precompiled header.
