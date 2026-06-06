# Graph Applications GUI

Coursework project for Data Structures Lab 11.

This project implements graph applications with a C graph engine and a Java Swing GUI. It supports minimum spanning tree, shortest path, articulation point detection, and verification workflows.

## Preview

![Graph Applications GUI preview](assets/preview.png)

## Coursework Note

Built as an academic project to practice graph algorithms, command-line graph processing, GUI integration, and test-case verification.

## Features

- C graph engine for graph algorithms
- Java Swing GUI frontend
- Minimum spanning tree workflow
- Shortest path workflow
- Articulation point detection
- Verification mode for sample graphs
- Included test graph files and screenshots

## Tech Stack

- C
- Java
- Java Swing
- Graph algorithms

## Build And Run

From the `source/` folder:

```bat
gcc GraphEngine.c -o GraphEngine.exe
javac GraphGui.java
java GraphGui
```

Command-line examples:

```bat
GraphEngine.exe mst ..\tests\example2.txt
GraphEngine.exe shortest ..\tests\example2.txt 0 4
GraphEngine.exe articulation ..\tests\articulation_test.txt
GraphEngine.exe verify ..\tests\example2.txt 0 4
```

## Included Materials

- Source code in `source/`
- Test graphs in `tests/`
- Sample screenshots in `screenshots/`
- Original report as `report.pdf`
