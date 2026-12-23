#!/usr/bin/env python3
"""Writes scripts/core/classic/classic_net.gd from the GLSL file of an ArtCNN C4F16 network (MIT, github.com/Artoriuz/ArtCNN).

Usage: make_net.py ArtCNN_C4F16_DN.glsl
"""
import base64, re, sys
from pathlib import Path
import numpy as np

parts = Path(sys.argv[1]).read_text(encoding="utf-8").split("//!DESC")[1:]
data = []  # per layer, per output group: bias (4), then for 9 places and every input group 4 x 4 (or 4 for the first layer)
for p in parts[:-1]:
    out = {int(m[1]): (np.array(m[2].split(","), np.float32), {}) for m in re.finditer(r"V4 result(\d+) = V4\(([^)]*)\);", p)}
    for m in re.finditer(r"result(\d+) \+= (V4|M4)\(([^)]*)\) \* inp_(\d+)_(\d+)_(\d+);", p):
        out[int(m[1])][1][int(m[6]) * 3 + int(m[5]), int(m[4])] = np.array(m[3].split(","), np.float32)
    for o in range(len(out)):
        bias, w = out[o]
        data.append(bias)
        groups = max(g for _, g in w) + 1
        for place in range(9):
            for g in range(groups):
                data.append(w[place, g])
flat = np.concatenate(data).astype(np.float16)
text = base64.b64encode(flat.tobytes()).decode()
head = '''class_name ClassicNet
## Weights of the small neural network for the Redrawn look: ArtCNN C4F16 DN, 16 bit numbers. Written by tools/classic/make_net.py.
##
## ArtCNN, MIT licence, Copyright (c) 2024 Joao Chrisostomo, Kacper Michajlow (github.com/Artoriuz/ArtCNN).
## Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
## documentation files (the "Software"), to deal in the Software without restriction, including without limitation the
## rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to
## permit persons to whom the Software is furnished to do so, subject to the following conditions:
## The above copyright notice and this permission notice shall be included in all copies or substantial portions of
## the Software.
## THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO
## THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
## AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
## TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
## SOFTWARE.

const COUNT := %d
''' % flat.size
lines = [text[i:i + 4000] for i in range(0, len(text), 4000)]
body = "const TEXT: Array[String] = [\n" + "".join('\t"%s",\n' % l for l in lines) + "]\n"
tail = '''

## 32 bit numbers, ready for a storage buffer.
static func weights() -> PackedByteArray:
	var half := Marshalls.base64_to_raw("".join(TEXT))
	var out := PackedFloat32Array()
	out.resize(COUNT)
	for i in COUNT: out[i] = half.decode_half(i * 2)
	return out.to_byte_array()
'''
(Path(__file__).resolve().parents[2] / "scripts/core/classic/classic_net.gd").write_text(head + body + tail, encoding="utf-8", newline="\n")
print(flat.size, "weights")
