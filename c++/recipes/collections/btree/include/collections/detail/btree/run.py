#!/usr/bin/env python3

from subprocess import run
from pathlib import Path

for entry in Path.cwd().iterdir():
    run(f"git add {entry.name} && git commit -m \"Add {entry.name}\" && git push", shell=True)
