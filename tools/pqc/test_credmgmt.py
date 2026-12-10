# SPDX-License-Identifier: AGPL-3.0-only
# SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
import os, sys
sys.path.insert(0, os.path.dirname(__file__))
from emu_client import open_ctap2
from fido2.ctap2.pin import ClientPin
from fido2.ctap2 import CredentialManagement
from dilithium_py.ml_dsa import ML_DSA_65
c = open_ctap2()
cp = ClientPin(c)
cp.set_pin("123456")
tok = cp.get_pin_token("123456", ClientPin.PERMISSION.MAKE_CREDENTIAL | ClientPin.PERMISSION.GET_ASSERTION)
cdh = os.urandom(32)
r = c.make_credential(cdh, {"id": "pqcm.example", "name": "pq"}, {"id": b"u65", "name": "u"},
                      [{"type": "public-key", "alg": -49}], options={"rk": True},
                      pin_uv_param=cp.protocol.authenticate(tok, cdh), pin_uv_protocol=cp.protocol.VERSION)
pub = dict(r.auth_data.credential_data.public_key)[-1]
tok = cp.get_pin_token("123456", ClientPin.PERMISSION.CREDENTIAL_MGMT)
cm = CredentialManagement(c, cp.protocol, tok)
rps = cm.enumerate_rps()
print("rps:", [rp[3]["id"] for rp in rps])
rp_hash = next(rp[4] for rp in rps if rp[3]["id"] == "pqcm.example")
creds = cm.enumerate_creds(rp_hash)
k = dict(creds[0][CredentialManagement.RESULT.PUBLIC_KEY])
print("credMgmt key kty/alg:", k[1], k[3], "same key:", k[-1] == pub)
assert k[1] == 7 and k[3] == -49 and k[-1] == pub
open("/tmp/pq_pub.bin","wb").write(pub)
