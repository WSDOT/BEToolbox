Adding a tool to BEToolbox {#BEToolbox_NewTool}
===========================
A BEToolbox tool is a plug-in object that BridgeLink finds when it starts. Tools implement the IBEToolboxTool interface; the CToolImpl template does most of that work.

A tool can be:
- **in its own DLL, called an extension.** Use this unless you maintain BEToolbox. You don't change or rebuild BEToolbox.
- **in BEToolbox.dll**, with the tools WSDOT maintains.

The code is the same for both. Only the registration is different.

The example
-----------
The `BEToolboxToolExample` project is a small, complete extension. It analyzes a simple span beam with a uniform load. Start by reading it, then copy it.

| File | What it shows |
|------|---------------|
| `CLSID.h` | The tool's unique identifier |
| `dllmain.cpp` | The object map: which tools are in the DLL |
| `ExampleTool/ExampleTool.h` | The tool class. It names the document, window, view and template classes |
| `ExampleTool/SimpleBeam.h`, `.cpp` | The data, the rules for the input, the calculation and the file format, without MFC |
| `ExampleTool/ExampleToolSession` | The tool without its windows: the beam, its file, its units and its report |
| `ExampleTool/ExampleToolDoc` | The document. It has a session, and only adds what windows need |
| `ExampleTool/ExampleToolChildFrame`, `ExampleToolDlgBar` | The window and its input panel, with checked input and US/SI units |
| `ExampleTool/ExampleToolChapterBuilder` | The report. It shows results and calculates nothing |
| `ExampleTool/ExampleToolView` | The view that shows the report |
| `ExampleTool/ExampleToolDocTemplate` | How the tool appears in the New Project window |
| `ExampleToolUnitTests` | The unit tests |

Making your own tool from the example
-------------------------------------
1. Copy the `BEToolboxToolExample` folder and rename the projects, files and classes.
2. **Make new GUIDs** with Create GUID on the Visual Studio Tools menu: one for the tool in `CLSID.h`, and one for each project file. Never reuse the GUID of another tool.
3. In the resource file, change the `IDR_EXAMPLE` string to your tool's name and file extension. Pick an extension no other tool uses. Replace the icon and the toolbar bitmap.
4. Replace `CSimpleBeam` with your own engineering class, and write its tests.
5. Change the session, the input panel, the report and the documentation addresses in the document class.
6. Change the name, description and file extension in `ExampleTool.h`. The command line shows them.
7. Register the tool (see below).

Registering the tool
--------------------
Nothing is written to the Windows registry. When BEToolbox starts, it reads every file whose name ends with `.Manifest.BEToolbox` in the folders BridgeLink searches for plug-ins, including the folder with BridgeLink.exe. The files are JSON.

### An extension
Put a file such as `MyTool.Manifest.BEToolbox` next to your DLL:

~~~~~~~~~~
{
    "Component": {
        "Name": "My Tool",
        "CLSID": "{your tool's GUID}",
        "dll": "MyTool.dll",
        "Categories": {
            "CATID": "{4EB3C9C6-69ED-4A2D-B16A-D8AD4C1CDB53}"
        }
    }
}
~~~~~~~~~~

The CATID is `CATID_BEToolboxTool`. It is the same for all tools and tells BEToolbox that this object is a tool. The CLSID must match the one in `CLSID.h`.

List the tool in the object map in `dllmain.cpp`:

~~~~~~~~~~
EAF_BEGIN_OBJECT_MAP(ObjectMap)
   EAF_OBJECT_ENTRY(CLSID_ExampleTool, CExampleTool)
EAF_END_OBJECT_MAP()
~~~~~~~~~~

### A tool in BEToolbox.dll
1. Define the tool's CLSID in `BEToolboxCLSID.h` and the tool class in `Tools.h`.
2. Add an `EAF_OBJECT_ENTRY` to the object map in BEToolbox's `dllmain.cpp`.
3. Add a `RegisterComponent` line to `BEToolboxTools()` in BridgeLink's `BridgeLinkManifestBuilder` project and run it. It writes `Application.Manifest.BEToolbox`.

Practices to follow
-------------------
**Keep the engineering out of the window code.** Put the data, calculations and file format in classes that don't use MFC, such as `CSimpleBeam`. The document, window and report use them. This is what makes unit tests possible.

**Reports only report.** Calculate in the engineering class, and give the results to the report.

**Make the tool work without its windows.** Files, units, reports and checks belong in the session. The windows, the command line and the tests then do the same. \ref BEToolbox_Sessions has the rules.

**Use system units inside the program** (kg, m, s). Convert only for display and input, with `DDX_UnitValueAndTag` and the report's unit value objects.

**Write each input rule once.** The input panel, the setters and the file loader of the example all use the same limits. The three handle a bad value differently:

| Where the value comes from | What happens |
|----------------------------|--------------|
| The user types it | The input panel says what is wrong. Always check the result of `UpdateData(TRUE)`: when it is FALSE, some values weren't read |
| A file | The file is rejected with `XStructuredLoad` |
| Your own code | A failed `PRECONDITION`, because it is a programming error |

**Check everything in a file.** Users edit files, and files get damaged. Use the checked reads in `System/CheckedRead.h`, and set `WBFLCheckedReads` to `true` in the project so the compiler warns about reads that aren't checked. Load into a new object and assign it at the end, so a rejected file changes nothing. Don't catch `XStructuredLoad`: the framework logs it and tells the user.

**Give the file format a version.** When you change what is saved, raise the version and keep reading the old ones. The example reads versions 1.0 and 2.0.

**Switch the module state.** Code in a DLL that uses the DLL's resources (dialogs, icons, menus) and is called by the framework starts with `AFX_MANAGE_STATE(AfxGetStaticModuleState())`.

**Tell users about problems outside a dialog** with `EAFGetApp()->GetNotificationService().Notify(...)`, not a message box. **Log** with `WBFL_LOG` and a category of your own, such as `BEToolbox.ExampleTool`.

See Error Handling, Logging and Testing in the WBFL developer documentation for the complete standards.

Testing the tool
----------------
Write the unit tests with the engineering class, before the windows. The example's tests show:
- results compared with a hand calculation
- the limits of each input
- saving and loading, and loading an older version
- damaged files: each one loads or is rejected, and nothing else may happen
- the session: a file saved and opened, and a report in both units
- a memory leak report in Debug builds

Then start BridgeLink. The tool is under BEToolbox in the New Project window. If it isn't there, check that the DLL and the manifest are in the same folder as BridgeLink.exe, that both GUIDs match, and that the tool is turned on in File > Manage > BEToolbox Tools. BridgeLink's log says which manifests it read.

Try the command line too: `BEToolboxCmd tools` must list the tool with the extension of its files, and `BEToolboxCmd report` must write its report.
