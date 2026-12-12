"""Offline SVG checks. All prices and five-minute timestamps are synthetic."""

import datetime as dt
from pathlib import Path
import subprocess
import sys
import xml.etree.ElementTree as ET


BUILD = Path(sys.argv[1])


def render(name, end, mode):
    bars = Path(BUILD, name + ".csv")
    svg = bars.with_suffix(".svg")
    last = int(dt.datetime.fromisoformat(end).timestamp())
    with bars.open("w") as output:
        print("utc,open,high,low,close,volume", file=output)
        for stamp in range(last - 192 * 300, last + 1, 300):
            print(f"{stamp},100,102,99,101,1", file=output)
    subprocess.run([BUILD / "render", bars, svg, mode], check=True)
    return ET.parse(svg).getroot()


tray = render("tray", "2026-12-09T15:00:00+00:00", "--tray")
replay = render("replay", "2028-01-05T15:00:00+00:00", "--replay-tray")

# Compare the source-rendered illustration, allowing subpixel differences
# between C++ standard libraries. No fonts or rasterizer required in CI.
def snapshot(root):
    for element in root.iter():
        for key in ("x", "y", "width", "height"):
            if key in element.attrib:
                element.set(key, str(round(float(element.get(key)), 1)))
    return ET.tostring(root)


expected = ET.parse("../../docs/images/tray.svg").getroot()
if snapshot(tray) != snapshot(expected):
    raise SystemExit("Tray changed. Review build/tray.svg against docs/images/tray.svg.")

labels = [node.text for node in replay.findall("{*}text")]
if not any(label.startswith("Market Sessions [REPLAY] | Partial holidays: HK + India | 10:02:53 ET")
           and label.endswith(" | Bar: 2:07") for label in labels):
    raise SystemExit("Missing replay warning or incorrect clock in replay.svg")
print("Tray snapshot and replay warning passed")
