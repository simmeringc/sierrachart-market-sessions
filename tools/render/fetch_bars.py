#!/usr/bin/env python3
"""Download 5-minute futures bars for the screenshot renderer.

Bars come from the public Yahoo Finance chart endpoint, which keeps about 60
days of 5-minute history. They are saved under data/ and never committed.

    python3 fetch_bars.py ES=F 2026-12-07T15:00 2026-12-09T06:55 data/es-5m.csv

Times are New York wall clock. The output is CSV: unix_utc,open,high,low,close,volume.
"""

import csv
import json
import os
import sys
import urllib.request
from datetime import datetime
from zoneinfo import ZoneInfo

NEW_YORK = ZoneInfo("America/New_York")


def main():
    if len(sys.argv) != 5:
        sys.exit(__doc__)

    symbol, start, end, path = sys.argv[1:]
    first = int(datetime.fromisoformat(start).replace(tzinfo=NEW_YORK).timestamp())
    last = int(datetime.fromisoformat(end).replace(tzinfo=NEW_YORK).timestamp())

    url = (
        f"https://query1.finance.yahoo.com/v8/finance/chart/{symbol}"
        f"?interval=5m&period1={first}&period2={last + 300}&includePrePost=true"
    )
    request = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0"})
    with urllib.request.urlopen(request, timeout=30) as response:
        result = json.load(response)["chart"]["result"][0]

    quote = result["indicators"]["quote"][0]
    rows = []
    for index, stamp in enumerate(result["timestamp"]):
        values = [quote[key][index] for key in ("open", "high", "low", "close", "volume")]
        # Yahoo stamps the forming bar with the current time, not its start
        if None in values or stamp % 300 != 0 or not first <= stamp <= last:
            continue
        rows.append([stamp, *values])

    os.makedirs(os.path.dirname(path) or ".", exist_ok=True)
    with open(path, "w", newline="") as handle:
        writer = csv.writer(handle)
        writer.writerow(["unix_utc", "open", "high", "low", "close", "volume"])
        writer.writerows(rows)

    print(f"{len(rows)} bars written to {path}")


if __name__ == "__main__":
    main()
