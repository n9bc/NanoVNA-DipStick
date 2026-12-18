#!/usr/bin/env bash
# Builds doc/DipStick-Lite-User-Manual.pdf from manual.html, with the screen pictures
# drawn fresh by the Lite simulator from the firmware's own screen code, so they always
# match the build. Needs: a C compiler, Python 3 with Pillow (to scale the pictures), and
# Google Chrome or Chromium (to print the PDF). Run from anywhere: doc/lite-manual/build.sh
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../.." && pwd)"
pics="$root/doc/dt-lite"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

# 1. Every Lite screen, from the Smith build's code (the simulator writes them to out_lite/)
cd "$root/tools/sim"
rm -rf out_lite && mkdir out_lite
cc -O1 -w -DDT_LITE_SMITH -o "$work/dtl_sim" dtl_sim.c -lm
"$work/dtl_sim" > "$work/sim.log" || { tail -20 "$work/sim.log"; exit 1; }

# 2. The screens the manual and the README show, at twice the screen's size
#    (picture name = simulator screen, without its number)
py=""
for c in "${PYTHON:-}" python3 /usr/bin/python3; do
  if [ -n "$c" ] && "$c" -c "import PIL" 2> /dev/null; then py="$c"; break; fi
done
[ -n "$py" ] || { echo "Python 3 with Pillow is needed to scale the pictures (or set PYTHON)"; exit 1; }
"$py" - "$root/tools/sim/out_lite" "$pics" <<'PY'
import sys, glob, os
from PIL import Image
src, dst = sys.argv[1], sys.argv[2]
pick = {
    "menu": "menu", "calibrate": "cal_setup", "calibrate-step": "cal_open",
    "antenna-check": "check_20m", "trim-length": "check_trim_dipole", "trim-efhw": "check_trim_efhw",
    "bands-11m": "bands_11m", "tune": "tune", "tune-nocal": "tune_nocal", "swr-chart": "chart",
    "chart-zoom": "chart_zoom_x3", "smith-chart": "smith", "hf-overview": "hf_overview",
    "cable-check": "cable_open", "coax-test": "coax_result", "stub-tuner": "stub_cut",
    "choke-join": "choke_join", "choke-test": "choke_1500", "settings": "menu_scrolled",
}
for name, screen in pick.items():
    found = [f for f in glob.glob(os.path.join(src, "*.ppm")) if os.path.basename(f).split("_", 1)[1] == screen + ".ppm"]
    if len(found) != 1:
        sys.exit("screen %s: found %d" % (screen, len(found)))
    im = Image.open(found[0])
    im.resize((im.width * 2, im.height * 2), Image.NEAREST).save(os.path.join(dst, name + ".png"), optimize=True)
PY

# 3. The PDF
chrome=""
for c in "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome" google-chrome chromium chromium-browser; do
  if command -v "$c" > /dev/null 2>&1 || [ -x "$c" ]; then chrome="$c"; break; fi
done
[ -n "$chrome" ] || { echo "Chrome or Chromium is needed to print the PDF"; exit 1; }
"$chrome" --headless --disable-gpu --no-first-run --user-data-dir="$work/profile" \
  --no-pdf-header-footer --print-to-pdf="$root/doc/DipStick-Lite-User-Manual.pdf" \
  "file://$here/manual.html" 2> /dev/null
echo "wrote doc/DipStick-Lite-User-Manual.pdf"
