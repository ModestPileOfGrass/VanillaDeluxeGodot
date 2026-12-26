#!/usr/bin/env python3
"""Runs the boot test. pip install wasmtime, then in a folder holding the module and your ROM:
    python3 wasm_run.py core.asyncified.wasm rom.nds [frames]"""
import os, sys, wasmtime as w

if len(sys.argv) < 3: sys.exit(__doc__)
engine = w.Engine()
store = w.Store(engine)
wasi = w.WasiConfig()
wasi.inherit_stdout()
wasi.inherit_stderr()
wasi.argv = sys.argv[1:]
wasi.preopen_dir(os.getcwd(), ".")
store.set_wasi(wasi)
linker = w.Linker(engine)
linker.define_wasi()
instance = linker.instantiate(store, w.Module.from_file(engine, sys.argv[1]))
try:
    instance.exports(store)["_start"](store)
except w.ExitTrap as e:
    sys.exit(e.code)
