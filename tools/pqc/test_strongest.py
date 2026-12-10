# SPDX-License-Identifier: AGPL-3.0-only
# SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
import os, sys
sys.path.insert(0, os.path.dirname(__file__))
from emu_client import open_ctap2
c = open_ctap2()
def pick(algs):
    r = c.make_credential(os.urandom(32), {"id": "s.example", "name": "s"}, {"id": os.urandom(4), "name": "s"},
                          [{"type": "public-key", "alg": a} for a in algs])
    return r.att_stmt["alg"]
cases = [([-7, -257], -7), ([-7, -35, -36], -36), ([-7, -35], -35), ([-7, -48, -49], -49), ([-7, -48], -48),
         ([-257, -8, -7], -7), ([-47, -7], -7), ([-257], None)]
for algs, want in cases:
    try:
        got = pick(algs)
    except Exception as e:
        got = None
    print(algs, "->", got, "OK" if got == want else "UNEXPECTED (want %s)" % want)
