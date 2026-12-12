<h1 align="center">Sierra Chart Market Sessions</h1>

<p align="center">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="License: MIT"></a>
  <img src="https://img.shields.io/badge/C%2B%2B-17-00599C.svg" alt="C++17">
  <img src="https://img.shields.io/badge/Sierra%20Chart-ACSIL-1F4E79.svg" alt="Sierra Chart ACSIL">
  <a href="https://github.com/simmeringc/sierrachart-market-sessions/actions/workflows/ci.yml"><img src="https://github.com/simmeringc/sierrachart-market-sessions/actions/workflows/ci.yml/badge.svg" alt="CI"></a>
</p>

<p align="center">See which markets are open, when they close and what opens next.</p>

This [Sierra Chart](https://www.sierrachart.com) study adds a session tray below the price chart.
Its three rows track stock exchanges, forex desks and CME Globex. Each market follows its own
local clock and holiday calendar, with a countdown to the next open, close or break.

<a href="https://raw.githubusercontent.com/simmeringc/sierrachart-market-sessions/main/docs/images/tray.svg"><img src="docs/images/tray.svg" alt="Session tray at 10:02:53 ET. London and New York are open, Sydney opens next and CME Globex is trading."></a>

In this example, London and New York are both open. Compare **LDN** and **FX LDN**.
The London Stock Exchange closes in **1:27:07**, but the London forex desk stays open
another **30 minutes**.

[Open the tray at full size](https://raw.githubusercontent.com/simmeringc/sierrachart-market-sessions/main/docs/images/tray.svg) · [See the full chart](#usage)

## Contents

1. [Features](#features)
2. [Getting started](#getting-started)
3. [Usage](#usage)
4. [Settings](#settings)
5. [How it works](#how-it-works)
6. [Testing](#testing)
7. [Limitations](#limitations)

## Features

**Three rows, eleven lanes:** Six stock exchanges, four forex desks and CME Globex, each in its own lane. US pre and post market and the Tokyo and Hong Kong lunch breaks get their own quieter shades.

**Local clocks:** Hours are entered in each market's own time. London, New York and Sydney change their clocks on different dates, and every band moves with its city, whatever time zone the chart uses.

**Holidays and early closes:** Exchange holidays and half days for each market, the forex desks' Christmas and New Year, and CME holiday hours. Holiday bands carry the holiday's name.

**Weekends and the Globex break:** The daily maintenance break and the weekend close are marked even though no bars print during them.

**Live status line:** The region name shows the clock, which exchanges are open and for how long, what opens next, the active forex desks, Globex, and a countdown to the bar close.

**Lane labels:** Each countdown names its next event, such as `TKY  lunch in 0:01`, `LDN  closes in 1:27:07` or `CME  break in 6:57:07`. The `FX` prefix distinguishes a forex desk from its local stock exchange.

**Session boxes:** Each exchange's high and low, or open and close, boxed on the price graph, with an optional midline. The box for a session still in progress is labeled `live`.

**Alerts:** An optional sound and alert as each exchange opens, as the London and New York forex desks start to overlap, and as Globex reopens.

**Replay aware:** In bar replay the clock and every countdown follow replay time.

## Getting started

Sierra Chart runs on Windows. Its Remote Build compiles the study with GCC on Sierra Chart's servers, so no local toolchain is needed. The study was built against the version 2784 headers, and older versions may lack some of the functions it calls.

1. Copy [CS-Market-Sessions.cpp](CS-Market-Sessions.cpp) into the `ACS_Source` folder of your Sierra Chart install, usually `C:\SierraChart\ACS_Source`.
2. In Sierra Chart, open **Analysis >> Build Custom Studies DLL**, pick the file with **File >> Select Files** and run **Build >> Remote Build**.
3. Open an intraday chart, choose **Analysis >> Studies**, press **Add Custom Study** and add **Sierra Chart Market Sessions**.

## Usage

The session tray sits below the price chart. The optional boxes above it mark each exchange’s price range.

<a href="https://raw.githubusercontent.com/simmeringc/sierrachart-market-sessions/main/docs/images/screenshot.png"><img src="docs/images/screenshot.png" alt="Session ranges over five-minute ES candles, with the stock, forex and CME rows below the chart."></a>

[Open the full chart](https://raw.githubusercontent.com/simmeringc/sierrachart-market-sessions/main/docs/images/screenshot.png) · Rendered from real five-minute ES bars with [tools/render](tools/render).

The tray’s status line summarizes the active sessions and counts down to the next events.

```text
Market Sessions | 06:47:53 ET (6:47:53 AM) | Open: LDN closes in 4:42:07 | Next: NY in 2:42:07 | FX: LDN | CME: open, break in 10:12:07 | Bar: 2:07
```

Turn on **Compact Status Line** to keep the 24-hour clock, open markets, next opening, forex desks, CME state and bar timer. Individual close and break countdowns stay in the lanes.

The tray close-up at the top of this page uses synthetic five-minute bars for December 9, 2026,
with **Compact Status Line** and **Colorblind-Friendly Palette** turned on. The renderer places labels
in a separate column for readability.

**Holiday.** At 14:00 ET on December 24, 2026, the CME lane reads `CME  Christmas Eve, early close, opens in 3d 4:00:00`. The countdown includes the weekend.

**Replay.** Replay January 5, 2028 with the default lanes and the line starts with `Market Sessions [REPLAY] | Partial holidays: HK + India`. The warning and countdowns follow replay time. [Holiday coverage](#limitations) depends on each exchange’s local year.

The clock shows chart time. **Clock Time Zone Label** set to `Auto` names the chart's zone when it is a common one, such as ET, CT, UTC or JST. Type any other label to show it instead.

Band colors are the study's subgraph colors, so they can be changed in **Subgraphs** like any other study. **Colorblind-Friendly Palette** changes default bands and their session boxes and uses brighter text. Custom subgraph colors take priority. Switching it off restores the standard display. Turn on **Session Open Alert** by picking a sound for it.

## Settings

| Input | Default |
| --- | --- |
| Show Stocks Row, Show Forex Row, Show CME Row | Yes |
| Show Lane Labels, Show Band Labels | Yes |
| Show Clock, Show Bar Countdown | Yes |
| Clock Time Zone Label | Auto |
| Compact Status Line | No |
| Colorblind-Friendly Palette | No |
| Show Weekends, Show Holidays and Early Closes | Yes |
| Show US Pre and Post Market, Show Tokyo and Hong Kong Lunch | Yes |
| Show Session Boxes on Price Graph | Yes |
| Session Boxes: Days of History | 5 |
| Session Boxes: Range | High to Low |
| Session Boxes: Show Labels | Yes |
| Session Boxes: Show Midline | No |
| Session Boxes: Fill Transparency | 88 |
| Session Open Alert | Off |

Every lane and every box can be turned off on its own. The hours, each in its market's own time:

| Market | Hours |
| --- | --- |
| Sydney (ASX) | 10:00 to 16:00 |
| Tokyo (TSE) | 09:00 to 15:30, lunch 11:30 to 12:30 |
| Hong Kong (HKEX) | 09:30 to 16:00, lunch 12:00 to 13:00 |
| India (NSE) | 09:15 to 15:30 |
| London (LSE) | 08:00 to 16:30 |
| New York (NYSE) | 09:30 to 16:00, pre market from 04:00, post market to 20:00 |
| Forex Sydney, Tokyo, London, New York | 08:00 to 17:00, 09:00 to 18:00, 08:00 to 17:00, 08:00 to 17:00 |
| CME break | 17:00 to 18:00 New York time |

## How it works

**Clocks:** Sierra Chart converts each bar's time to New York, London, Sydney, Tokyo, Hong Kong and India time. The study caches each city's offset per chart day and pins down the moment a clock changes, so a long chart still loads quickly.

**Bands:** Each bar is classified at its midpoint, lane by lane, and stored in the subgraphs' extra arrays. Each state is drawn by a pair of fill-rectangle subgraphs, so its color is a normal subgraph setting.

**Closures:** No bars print during the Globex break, a weekend or a holiday, so the bar before a gap is marked with the closure that the gap covers. On the newest bar, the closure is marked as soon as the bar's end reaches it.

**Countdowns:** From "now", the system clock in the chart's zone or the replay time, the study walks forward in 5-minute steps for up to eight days and settles each change to the minute.

**One file:** Sierra Chart's Remote Build takes a single source file, so the schedule logic and the study live together in `CS-Market-Sessions.cpp`. The logic sits in its own namespace with no Sierra Chart types, which lets the tests compile it on its own.

## Testing

The study builds from one C++17 file. The [offline tests and SVG renderer](tools/render) use the same
session logic to check calendars, clock changes, holidays, closure marks and countdowns without
Sierra Chart or a data feed. CI runs the tests on every push.

```sh
make -C tools/render test
```

The test target also uses Python 3 (standard library only) to generate synthetic bars in the ignored `tools/render/build/` folder. It compares SVG geometry, colors and text against `docs/images/tray.svg` and checks the replay warning in `build/replay.svg`. Review `build/tray.svg` before updating the reference after an intentional change. These checks run offline and omit the Sierra Chart interface and native drawing calls.

The same folder holds the renderer behind the full chart above. It draws the tray, labels, status line and session boxes the study would produce over real bars:

```sh
cd tools/render
python3 fetch_bars.py ES=F 2026-12-07T15:00 2026-12-09T06:55 data/es-5m.csv
make screenshot
```

Bars come from Yahoo Finance, which keeps about 60 days of 5-minute history, and are not stored in the repository. The renderer needs `rsvg-convert`.

## Limitations

**Holiday tables:** US, UK, Australian and Japanese holidays follow their usual rules in any year, though one-off closures such as a national day of mourning are not known.

Hong Kong and India have year-specific tables for **2026 and 2027 only**. Earlier and later years use fixed-date and Easter rules. Other closures and early closes can be missing, so an opening countdown may be wrong. With holidays enabled, both status modes flag each affected visible exchange at its local New Year. The warning checks the current live or replay instant, so it does not certify every historical bar or a countdown crossing into another year.

**Hours in local time:** The defaults are regular cash session hours. Exchanges change their hours from time to time, and each window can be edited to match.

**Intraday charts:** Session boxes are hidden on bars of 4 hours and longer. On daily bars each bar sits at midnight, so the bands show the state at that moment.

**Tick, volume and range bars:** The bar countdown is hidden, and closures are marked from the gaps between bars.

**Long bars:** A bar is classified at its midpoint, so a window shorter than a bar, such as a lunch break on 2-hour bars, can be skipped. The Globex break is still found on bars longer than 30 minutes.
