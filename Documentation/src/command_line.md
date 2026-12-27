Command Line {#command_line}
============
BEToolboxCmd.exe works with the files of the BEToolbox tools without opening a window. Use it from a command prompt, or in scripts that do the same work for many files. It is in the folder where BridgeLink is installed.

Command | What it does
--------|-------------
`BEToolboxCmd check <file>` | Tells if the results can be computed with the input in a file, and if not, what is wrong
`BEToolboxCmd report <file> --out <report file>` | Writes the report to an HTML or PDF file
`BEToolboxCmd tools` | Lists the tools, their files and their versions
`BEToolboxCmd help` | Shows all commands and options. Add the name of a command or a tool for its help.
`BEToolboxCmd --version` | Shows the version of the program and the tools

Put quotes around a file name that has spaces. The extension of the file tells which tool it is for. If your file has another extension, add `--tool` and the name of the tool.

The program reads your input files and never changes them. To change the input, open the file in BridgeLink.

Options for reports
------------
Option | What it does
-------|-------------
`--out <file>` | The file to write. The report is a PDF file if the name ends with .pdf, and a web page if it ends with .html or .htm. A file with that name is replaced.
`--units US` or `--units SI` | The units of the report. Without this option, they are the units saved in the file, or US if the file has none.
`--report <name>` | The report, for a tool that has more than one. `BEToolboxCmd help <tool>` lists them.

Examples
------------
    BEToolboxCmd check "Pier 2.UltCol"
    BEToolboxCmd report "Pier 2.UltCol" --out "Pier 2.pdf"
    BEToolboxCmd report "Pier 2.UltCol" --out "Pier 2.html" --units SI
    BEToolboxCmd help PGStable

If the results can't be computed, the report is still written and says what is wrong, as in BridgeLink.

PDF and HTML files
------------
PDF files need the Microsoft Edge WebView2 Runtime. BridgeLink's installer adds it if the computer doesn't have it. HTML files don't need it. The pictures are inside the HTML file, so you can move it or send it by itself.

Extension tools
------------
Tools from extensions work the same way if their developer has made them ready for the command line. The list from `BEToolboxCmd tools` says "Only in BridgeLink" for a tool that isn't.

Scripts
------------
The program returns a number that tells a script how it went.

Number | Meaning
-------|--------
0 | The command was done
1 | The results can't be computed with the input in the file
2 | A file can't be read or written
3 | The command isn't right
4 | A fault in the program

If something goes wrong in the program, the log has more information. Logs are in `%APPDATA%\BridgeLink\Logs\CommandLine`, and their names start with BEToolboxCmd.
