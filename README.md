<h1 align="center">Market Sessions for Sierra Chart</h1>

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
- **CME windows:** Settlement, post-close and the daily maintenance pause in their own lane, marked even when the market is closed and no bars print
- **Live header:** A clock, every active session with time left, the next session with time until it opens, and a countdown to the bar close
- **Session labels:** Each lane is named on the left edge with its own countdown
- **Replay aware:** In bar replay the clock and countdowns follow replay time
- **Configurable:** Every start, end and color is an input, and each session can be turned off

## Getting started

Sierra Chart runs on Windows. Its Remote Build compiles the study on Sierra Chart's servers,
so no local toolchain is needed.

1. Copy `CS-Market-Schedule.cpp` into the `ACS_Source` folder of your Sierra Chart install,
   usually `C:\SierraChart\ACS_Source`.
2. In Sierra Chart, open **Analysis >> Build Custom Studies DLL**, pick the file with
   **File >> Select Files** and run **Build >> Remote Build**.
3. Open a chart, go to **Analysis >> Studies >> Add Custom Study** and add **Market Schedule**.

## Usage

The study opens in its own region below the price graph. The top lane holds the CME windows,
the lower lanes hold the four sessions, and the region name becomes a live status line:

```text
Market Schedule | 10:42:07 ET (10:42:07 AM) | Active: London 03:00 - 12:00 (1:17:53 left), New York 08:00 - 17:00 (6:17:53 left) | Next: Settlement 16:15 - 16:30 (in 5:32:53) | Bar: 2:53
```

During bar replay the line starts with `Market Schedule [REPLAY]`.

Times are read in the chart's time zone. The defaults are US Eastern Time, so if your chart
uses another zone, shift each time by the difference and set **Clock Timezone Label** to
match.

## Settings

| Group | Input | Default |
| --- | --- | --- |
| Display | Show Session Labels | Yes |
| Display | Enable Clock Display | Yes |
| Display | Clock Timezone Label | ET |
| Display | Enable Bar Countdown | Yes |
| New York | Start, End | 08:00, 17:00 |
| London | Start, End | 03:00, 12:00 |
| Tokyo | Start, End | 19:00, 04:00 |
| Sydney | Start, End | 17:00, 02:00 |
| CME Schedule | Settlement Start | 16:15 |
| CME Schedule | Settlement End / Post-Close Start | 16:30 |
| CME Schedule | Post-Close End / Overnight Start | 17:00 |
| CME Schedule | Overnight Pause End | 18:00 |

Each session and the CME schedule has an on/off switch and a color.

## How it works

- **Bands:** Each lane is a pair of fill-rectangle subgraphs on a fixed 0 to 10 scale. A bar inside a session gets a full-height band, and a bar outside it gets a zero-height one
- **Session test:** A bar belongs to a session when its time of day is at or after the start and before the end. When the start is later than the end, the session wraps past midnight
- **Closed market:** The CME pause has no bars, so the study also marks the last bar before each window. That keeps the window visible on the chart
- **Header and labels:** On the newest bar the study rebuilds the region name and redraws the lane labels at the first visible bar. `UpdateAlways` keeps them ticking between trades

## Limitations

- **Fixed clock times:** Sessions are set in one time zone. When the US, UK, Japan and Australia change clocks on different dates, a foreign session can be an hour off until you adjust it
- **No calendar:** Weekends and exchange holidays are not known, so the header keeps counting on days the market is closed
- **Settlement window:** CME ended the 3:15 to 3:30 PM CT halt for equity index futures in June 2021. The band now marks that window for reference, and you can turn it off
- **Bar countdown:** Shown only on time-based bars, not on tick, volume or range bars
