#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""The C port (app/dsp/shr.c) against the plugin's engine (../Source/ShruthiEngine.cpp): the same notes on 11
programs x 8 filter boards, sample for sample. Run from ShruthiFM1/: tests/compare.py (after building ./ref, ./port)."""
import array, subprocess, sys
worst = 0.0
for prog in [0, 1, 2, 3, 10, 40, 77, 120, 200, 300, 355]:
    for brd in range(8):
        a = array.array("f", subprocess.run(["./ref", str(prog), str(brd)], capture_output=True, check=True).stdout)
        b = array.array("f", subprocess.run(["./port", str(prog), str(brd)], capture_output=True, check=True).stdout)
        assert len(a) == len(b) > 0
        d = max(abs(x - y) for x, y in zip(a, b))
        worst = max(worst, d)
        if d > 1e-5:
            print(f"program {prog + 1} board {brd}: differs by {d}")
print(f"port check: largest difference {worst}")
sys.exit(1 if worst > 1e-5 else 0)
