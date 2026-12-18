#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Soft Wax: fits DICE's loudness model and writes app/dice_level.h. Builds tests/dice_level_data.c (app_host.py),
# which rolls the synth and plays a stab of each on the PC with the firmware's own code, then fits the stab's level
# (dB) to the firmware's own model inputs by least squares. A quarter of the rolls are kept back to report how well it
# predicts sounds it wasn't fitted to. Needs gcc, numpy. About a minute.  python3 tools/fit_dice_level.py [N]
import subprocess, sys
from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parent.parent
n = int(sys.argv[1]) if len(sys.argv) > 1 else 1500
(ROOT / "build").mkdir(exist_ok=True)
subprocess.run([sys.executable, "tests/app_host.py", "tests/dice_level_data.c", "build/dice_level_data"], cwd=ROOT, check=True)
out = subprocess.run(["./build/dice_level_data", str(n)], cwd=ROOT, check=True, capture_output=True, text=True).stdout.split("\n")
target = float(out[0].split()[1])
rows = np.array([[float(x) for x in l.split()] for l in out[1:] if l.strip()])
X, y = rows[:, :-1], rows[:, -1]
rng = np.random.default_rng(1)
idx = rng.permutation(len(y)); k = len(y) * 3 // 4
w, *_ = np.linalg.lstsq(X[idx[:k]], y[idx[:k]], rcond=None)
r = y[idx[k:]] - X[idx[k:]] @ w
print(f"rolls {len(y)}: level {y.min():.1f} .. {y.max():.1f} dB (spread {y.std():.2f}); target {target:.2f} dB")
print(f"held back {len(r)}: error {r.std():.2f} dB, 95 % within {np.percentile(abs(r), 95):.2f}, worst {abs(r).max():.2f}")
w, *_ = np.linalg.lstsq(X, y, rcond=None)              # (then on all of them)
vals = ",\n    ".join(", ".join(f"{v:.6g}f" for v in w[i:i + 6]) for i in range(0, len(w), 6))
(ROOT / "app/dice_level.h").write_text(f"""/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: DICE's loudness model (dice.c): a stab's level in dB = DC_W . dc_features(); the trim brings it to
 * DC_TARGET, the power-on sound's. Made by tools/fit_dice_level.py from {len(y)} rolls ({len(r)} held back: error
 * {r.std():.1f} dB, 95 % within {np.percentile(abs(r), 95):.1f} dB): don't edit by hand. */
#define DC_NF {X.shape[1]}
#define DC_TARGET {target:.3f}f
static const float DC_W[DC_NF] = {{
    {vals}}};
""")
print("app/dice_level.h written")
