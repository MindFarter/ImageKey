# SPDX-License-Identifier: AGPL-3.0-only
# SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
# ML-DSA passkeys on Pico FIDO's emulation build, checked with an independent
# ML-DSA implementation (dilithium-py, FIPS 204).
import os, sys, hashlib
sys.path.insert(0, os.path.dirname(__file__))
from emu_client import open_ctap2
from fido2 import cbor
from dilithium_py.ml_dsa import ML_DSA_44, ML_DSA_65
from cryptography.hazmat.primitives.asymmetric import ec
from cryptography.hazmat.primitives import hashes

ALGS = {-48: (ML_DSA_44, 1312, 2420), -49: (ML_DSA_65, 1952, 3309)}
c = open_ctap2()
info = c.get_info()
algs = [a["alg"] for a in info.algorithms]
print("getInfo algorithms:", algs)
assert -48 in algs and -49 in algs

def check(alg, rk, params):
    cdh = os.urandom(32)
    rp = {"id": "pq.example", "name": "pq"}
    user = {"id": os.urandom(8), "name": "u"}
    r = c.make_credential(cdh, rp, user, params, options={"rk": rk})
    pk = r.auth_data.credential_data.public_key
    raw_pk = dict(pk)
    assert raw_pk[1] == 7 and raw_pk[3] == alg, raw_pk.keys()
    impl, pklen, siglen = ALGS[alg]
    pub = raw_pk[-1]
    assert len(pub) == pklen
    assert r.att_stmt["alg"] == alg and len(r.att_stmt["sig"]) == siglen
    assert impl.verify(pub, bytes(r.auth_data) + cdh, r.att_stmt["sig"]), "attestation sig"
    # sign in
    cdh2 = os.urandom(32)
    allow = None if rk else [{"type": "public-key", "id": r.auth_data.credential_data.credential_id}]
    a = c.get_assertion("pq.example", cdh2, allow)
    assert impl.verify(pub, bytes(a.auth_data) + cdh2, a.signature), "assertion sig"
    tampered = bytearray(a.signature); tampered[10] ^= 1
    assert not impl.verify(pub, bytes(a.auth_data) + cdh2, bytes(tampered))
    print(f"alg {alg} rk={rk}: register + sign-in OK, sig {len(a.signature)} bytes")

for alg in (-48, -49):
    for rk in (False, True):
        check(alg, rk, [{"type": "public-key", "alg": alg}])

# Site lists ES256 first: Pico FIDO keeps the site's order (first supported wins)
r = c.make_credential(os.urandom(32), {"id": "order.example", "name": "o"}, {"id": b"o1", "name": "o"},
                      [{"type": "public-key", "alg": -7}, {"type": "public-key", "alg": -49}])
print("site order [-7, -49] ->", r.att_stmt["alg"])
# Classic keys still work
r = c.make_credential(os.urandom(32), {"id": "ec.example", "name": "e"}, {"id": b"e1", "name": "e"}, [{"type": "public-key", "alg": -35}])
print("ES384 still works:", r.att_stmt["alg"] == -35)
print("ALL ML-DSA TESTS PASSED")
