#!/usr/bin/env python3
"""Generates the README mockup screenshots in docs/screenshots/.

These are rendered illustrations built from the exact coordinates/colors
used in src/ui.cpp (not camera captures of the real device). Requires
Google Chrome/Chromium on PATH for the headless screenshot step.

Usage: python3 tools/gen_mockups.py
"""
import base64
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT_DIR = ROOT / "docs" / "screenshots"
ICON_B64 = base64.b64encode((ROOT / "images" / "zs6jgp.jpeg").read_bytes()).decode()

# Colors converted from the actual TFT_eSPI RGB565 macros used in ui.cpp
NAVY = "#00007B"
BLACK = "#000000"
WHITE = "#FFFFFF"
SILVER = "#C0C0C0"
DARKGREY = "#808080"
DARKGREEN = "#007D00"
MAROON = "#7B0000"
BLUE = "#0000FF"
GREEN = "#00FF00"
RED = "#FF0000"

FONT = "'DejaVu Sans', Verdana, sans-serif"

BASE_CSS = f"""
* {{ margin:0; padding:0; box-sizing:border-box; }}
body {{ background:{BLACK}; }}
.screen {{
  position:relative; width:320px; height:240px; background:{BLACK};
  font-family:{FONT}; overflow:hidden;
}}
.header {{
  position:absolute; top:0; left:0; width:320px; height:36px; background:{NAVY};
}}
.header img {{ position:absolute; left:3px; top:3px; width:30px; height:30px; border-radius:3px; }}
.header .title {{
  position:absolute; left:0; top:0; width:320px; height:36px; line-height:36px;
  text-align:center; color:{WHITE}; font-size:17px; font-weight:bold;
}}
.header .callsign {{
  position:absolute; right:6px; top:0; height:36px; line-height:36px;
  color:{SILVER}; font-size:12px;
}}
.btn {{
  position:absolute; border:1px solid {WHITE}; border-radius:8px;
  color:{WHITE}; font-size:13px; font-weight:bold;
  display:flex; align-items:center; justify-content:center; text-align:center;
}}
.row-left {{ position:absolute; left:6px; color:{WHITE}; font-size:13px; }}
.row-right {{ position:absolute; right:10px; color:{SILVER}; font-size:12px; }}
"""


def header(title, callsign="ZS6JGP"):
    return f"""
    <div class="header">
      <img src="data:image/jpeg;base64,{ICON_B64}">
      <div class="title">{title}</div>
      <div class="callsign">{callsign}</div>
    </div>
    """


def btn(x, y, w, h, label, color):
    return (f'<div class="btn" style="left:{x}px;top:{y}px;width:{w}px;height:{h}px;'
            f'background:{color};">{label}</div>')


def build_pages(out_dir: Path):
    def page(name, body):
        html = f"""<!doctype html><html><head><meta charset="utf-8">
        <style>{BASE_CSS}</style></head>
        <body><div class="screen">{body}</div></body></html>"""
        (out_dir / f"{name}.html").write_text(html)

    # ---------------- Home ----------------
    page("home", header("WiFi Tester") +
         btn(20, 44, 280, 50, "Scan Networks", DARKGREEN) +
         btn(20, 106, 280, 50, "Springridge", BLUE) +
         btn(20, 168, 280, 50, "Colossus Minions", BLUE))

    # ---------------- Scan Results ----------------
    networks = [
        ("Springridge", "-52 dBm  ch6   WPA2"),
        ("HomeNet_5G", "-61 dBm  ch44  WPA2"),
        ("Colossus Minions", "-68 dBm  ch11  WPA2"),
        ("NETGEAR23", "-74 dBm  ch1   WPA"),
        ("TP-Link_Guest", "-79 dBm  ch6   OPEN"),
        ("xfinitywifi", "-83 dBm  ch1   OPEN"),
    ]
    rows, y = "", 42
    for ssid, info in networks:
        rows += f'<div class="row-left" style="top:{y}px;">{ssid}</div>'
        rows += f'<div class="row-right" style="top:{y}px;">{info}</div>'
        y += 21
    page("scan_results", header("Networks") + rows +
         btn(8, 204, 68, 28, "Back", MAROON) +
         btn(160, 204, 68, 28, "Next &gt;", DARKGREY) +
         btn(236, 204, 76, 28, "Refresh", DARKGREEN))

    # ---------------- Network Detail ----------------
    detail_body = header("Network Detail") + f"""
      <div style="position:absolute; left:10px; top:46px; color:{WHITE}; font-size:20px; font-weight:bold;">Springridge</div>
      <div style="position:absolute; left:10px; top:78px; color:{SILVER}; font-size:13px;">BSSID: AA:BB:CC:11:22:33</div>
      <div style="position:absolute; left:10px; top:98px; color:{SILVER}; font-size:13px;">Channel: 6&nbsp;&nbsp;&nbsp;Security: WPA2</div>
      <div style="position:absolute; left:0; top:140px; width:320px; text-align:center; color:{GREEN}; font-size:34px; font-weight:bold;">-52 dBm</div>
      <div style="position:absolute; left:0; top:180px; width:320px; text-align:center; color:{DARKGREY}; font-size:11px;">Live signal, updates every 3s</div>
    """ + btn(8, 204, 68, 28, "Back", MAROON)
    page("network_detail", detail_body)

    # ---------------- Test Results ----------------
    tests = [
        ("Ping gateway (192.168.1.1)", "OK", "18 ms avg"),
        ("Ping 8.8.8.8", "OK", "34 ms avg"),
        ("DNS resolve google.com", "OK", "142.250.98.94 (21 ms)"),
        ("HTTP GET http://example.com/", "OK", "HTTP 200 (187 ms)"),
    ]
    test_rows, y = "", 116
    for name, status, detail in tests:
        color = GREEN if status == "OK" else RED
        test_rows += f'<div class="row-left" style="top:{y}px; font-size:11px;">{name}</div>'
        test_rows += (f'<div style="position:absolute; left:220px; top:{y}px; color:{color}; '
                       f'font-size:11px; font-weight:bold;">{status}</div>')
        test_rows += (f'<div style="position:absolute; left:250px; top:{y}px; color:{SILVER}; '
                       f'font-size:11px; white-space:nowrap;">{detail}</div>')
        y += 14

    results_body = header("Connected") + f"""
      <div class="row-left" style="top:40px;">SSID: Springridge</div>
      <div class="row-left" style="top:58px;">RSSI: -52 dBm</div>
      <div class="row-left" style="top:76px;">IP: 192.168.1.147&nbsp;&nbsp;GW: 192.168.1.1</div>
      <div class="row-left" style="top:94px;">DNS: 192.168.1.1</div>
    """ + test_rows + btn(8, 204, 68, 28, "Back", MAROON) + btn(84, 204, 100, 28, "Retest", BLUE)
    page("test_results", results_body)


def find_chrome():
    for name in ("google-chrome", "chromium", "chromium-browser"):
        path = shutil.which(name)
        if path:
            return path
    sys.exit("No Chrome/Chromium binary found on PATH.")


def main():
    chrome = find_chrome()
    OUT_DIR.mkdir(parents=True, exist_ok=True)

    with tempfile.TemporaryDirectory() as tmp:
        tmp_dir = Path(tmp)
        build_pages(tmp_dir)
        for name in ("home", "scan_results", "network_detail", "test_results"):
            subprocess.run([
                chrome, "--headless", "--disable-gpu", "--no-sandbox",
                "--window-size=320,240", "--force-device-scale-factor=3",
                f"--screenshot={OUT_DIR / (name + '.png')}",
                f"file://{tmp_dir / (name + '.html')}",
            ], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            print(f"wrote {OUT_DIR / (name + '.png')}")


if __name__ == "__main__":
    main()
