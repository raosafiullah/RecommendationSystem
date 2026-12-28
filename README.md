# AI Recommendation System (Qt / C++)

A desktop GUI app that suggests activities based on your interests. It uses rule-based weighted scoring to imitate AI behaviour (no machine learning).

**Author:** Muhammad Safi Ullah (26-SE-055), Software Engineering, UET Taxila

## Features
- 5 domains: Gaming, Movies, Learning, Fitness, Productivity
- Rate each selected domain from 1 to 5
- Progress bar animation with chat-style messages
- Color-coded results and a top-3 ranking
- Session history table, with save to `.txt`
- Light and dark themes

## How it works
`score = rating x 10 + random number (0-9)`

The highest score wins. If the top two ratings differ by 1 or less, a combined suggestion is shown.

## Requirements
- Qt 6 with Qt Widgets
- A C++17 compiler (for example MinGW 64-bit on Windows)

## Run in Qt Creator
1. Clone or download this repository.
2. Open `CP_Project.pro` in Qt Creator.
3. Select a Qt 6 kit and click **Configure Project**.
4. Press **Run** (Ctrl+R).

## Project structure
| File | Purpose |
|---|---|
| `CP_Project.pro` | qmake project file |
| `main.cpp` | Entry point |
| `mainwindow.h` / `.cpp` | App logic |
| `mainwindow.ui` | Window layout |
