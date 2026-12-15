Rubato Directory Layout
=======================

Mac Branch: (Rubato 2.0 Version)
================================

Program: 
--------
Contains Rubato.app Version 2.0 for Mac OS X (tested on 10.1.3). Simply install somewhere in the Applications path (/Applications or $HOME/Applications) and double click to start. Installing in the standard places allows you to send F-Script expressions to Rubato
from any Text View (e.g. TextEdit). 

This is a new feature for advanced users and potentially dangerous. You do this by selecting a textual expression in the editor and choose Rubato/ExecuteSelection from the Services menu. This way you can evaluate e.g.:
((NSDocumentController sharedDocumentController) documents objectAtIndex:0) predicateList.
((NSApplication sharedApplication) windows at:1) orderFront:nil.

Examples: 
---------
* "Bunt sind schon die Waelder" contains 
  * the dead pan midi file Bunt_sind_schon.midi
  * a Weight produced and saved by the MetroRubette
  * a Stemma produced and saved by the PerformanceRubette
  * the performed midi file Bunt_sind_schon_metro.midi (changed Tempo to 60 bps)
  * the Rubato document. Choose "Load Rubette">"Metro" from the Document window to view the saved state of the Metro-Rubette.
    (saving state is currently not available for the Performance Rubette).

Source: 
-------
Contains everything needed to build Rubato 2.0 Version. 
* ForeignSources: contains foreign Libraries for the use in Rubato
* Rubato: contains all Rubato sources and the top level Rubato.pbproj Project Builder project used to build Rubato.app. 
* INSTALL.txt: Install and compile instructions.

Note: Rubato now is an OpenSource project. The sources are changing constantly, so please see http://www.rubato.org to find out,
where the Project is hosted, how to get a more recent version and how to get support/how to contribute to this project.

Documentation: 
--------------
Sorry, no Documentation yet.
For documentation of Rubato 1.0 source code see nextrubato branch on this CD.

Tip for Mac users:
==================
Some items in the Finder are shown as files, but are in fact Directories, that build a logical unit. 
To inspect the contents of these bundles, Ctrl-SingleClick the File. When the context menu opens, choose "Show Package Contents".
Example Bundle types: .project .app .rubette .operator .bundle .nib.
