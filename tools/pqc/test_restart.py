# SPDX-License-Identifier: AGPL-3.0-only
# SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
import os, sys
sys.path.insert(0, os.path.dirname(__file__))
from emu_client import open_ctap2
from fido2.ctap2.pin import ClientPin
from dilithium_py.ml_dsa import ML_DSA_65
c = open_ctap2(); cp = ClientPin(c)
tok = cp.get_pin_token("123456", ClientPin.PERMISSION.GET_ASSERTION, "pqcm.example")
cdh = os.urandom(32)
a = c.get_assertion("pqcm.example", cdh, pin_uv_param=cp.protocol.authenticate(tok, cdh), pin_uv_protocol=cp.protocol.VERSION)
pub = open("/tmp/pq_pub.bin","rb").read()
print("after restart, signature verifies:", ML_DSA_65.verify(pub, bytes(a.auth_data)+cdh, a.signature))
