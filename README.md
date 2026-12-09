<h1 align="center">Market Schedule for Sierra Chart</h1>

<p align="center">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="License: MIT"></a>
  <img src="https://img.shields.io/badge/C%2B%2B-17-00599C.svg" alt="C++17">
  <img src="https://img.shields.io/badge/Sierra%20Chart-ACSIL-1F4E79.svg" alt="Sierra Chart ACSIL">
</p>

## Overview

Market Schedule is a custom study for [Sierra Chart](https://www.sierrachart.com). It draws
the Sydney, Tokyo, London and New York sessions as colored ribbons under the price chart,
marks the CME end-of-day windows above them, and counts down to whatever comes next. One
glance tells you which markets are open, how long they have left and when the next one
starts.

<p align="center">
  <img src="docs/images/screenshot.png" alt="Market Schedule under an ES futures chart: session ribbons, CME windows and the live header" width="900">
</p>

## Features

- **Session ribbons:** Sydney, Tokyo, London and New York as stacked bands across every loaded bar, including sessions that run past midnight
- **CME windows:** Day Close, Post-Close and the daily Maintenance break in their own lanes. The break is marked even though no bars print during it
- **Live header:** A clock, every active session with time left, the next session with time until it opens, and a countdown to the bar close
- **Lane labels:** Each lane is named at the left edge with its own countdown
- **Replay aware:** In bar replay the clock and countdowns follow replay time
- **Configurable:** Every start, end and color is an input, and each session can be turned off

## Getting started

Sierra Chart runs on Windows and needs version 2497 or later for this study. Its Remote
Build compiles the study with GCC on Sierra Chart's servers, so no local toolchain is needed.

1. Copy `CS-Market-Schedule.cpp` into the `ACS_Source` folder of your Sierra Chart install,
   usually `C:\SierraChart\ACS_Source`.
2. In Sierra Chart, open **Analysis >> Build Custom Studies DLL**, pick the file with
   **File >> Select Files** and run **Build >> Remote Build**.
3. Open an intraday chart, choose **Analysis >> Studies**, press **Add Custom Study** and add
   **Market Schedule**.

## Usage

The study opens in its own region below the price graph. The top lanes hold the CME windows,
the lower lanes hold the four sessions, and the region name becomes a live status line:

```text
Market Schedule | 10:42:07 ET (10:42:07 AM) | Active: London 03:00 - 12:00 (1:17:53 left), New York 08:00 - 17:00 (6:17:53 left) | Next: Day Close 16:15 - 16:30 (in 5:32:53) | Bar: 2:53
```

During bar replay the line starts with `Market Schedule [REPLAY]`.

Times are read in the chart's time zone. The defaults are US Eastern Time, so if your chart
uses another zone, shift each time by the difference and set **Clock Timezone Label** to
match.

## Settings

| Input | Default |
| --- | --- |
| Show Session Labels | Yes |
| Enable Clock Display | Yes |
| Clock Timezone Label | ET |
| Enable Bar Countdown | Yes |
| New York Start, New York End | 08:00, 17:00 |
| London Start, London End | 03:00, 12:00 |
| Tokyo Start, Tokyo End | 19:00, 04:00 |
| Sydney Start, Sydney End | 17:00, 02:00 |
| Day Close Start | 16:15 |
| Day Close End / Post-Close Start | 16:30 |
| Post-Close End / Maintenance Start | 17:00 |
| Maintenance End | 18:00 |

Each session has an on/off switch and a color. The CME schedule has one switch and a color
for each of its three windows.

## How it works

- **Bands:** Each lane is a pair of fill-rectangle subgraphs on a fixed 0 to 10 scale. A bar inside a window gets a full-height band, and a bar outside it gets a zero-height one
- **Window test:** A bar belongs to a window when its time of day is at or after the start and before the end. When the start is later than the end, the window wraps past midnight. A window whose start equals its end never opens
- **Closed market:** No bars print during the Maintenance break, so the study also marks the last bar before it when that bar ends within 15 minutes of the break. It compares full dates, so a break that starts at midnight is still found
- **Clock:** Bar times are in the chart's time zone, so "now" is the system clock converted from UTC to that zone, or the replay time during bar replay
- **Header and labels:** On the newest bar the study rebuilds the region name and redraws the lane labels at the first visible bar. `UpdateAlways` keeps them ticking between trades

## Limitations

- **Fixed clock times:** Sessions are set in one time zone and do not follow other countries' clock changes. London and New York agree except for a few weeks each spring and autumn. Tokyo moves an hour against Eastern Time at each US clock change, and Sydney up to two hours over a year
- **No calendar:** Weekends and exchange holidays are not known, so the header keeps counting on days the market is closed
- **Day Close:** The default window is 3:15 to 3:30 PM CT, just after the conventional equity index day session. CME halted trading there until June 2021, and trading now runs through it
- **Intraday charts:** On daily and longer bars every bar sits at midnight, falls inside the overnight sessions and is marked for the Maintenance break
- **Tick, volume and range bars:** The bar countdown is hidden. Any bar followed by a gap over the Maintenance break is marked, and a live bar waits for the next bar to print
- **Long bars:** Bands follow each bar's start time, so a bar longer than a window can skip it, such as Day Close on 30-minute bars
