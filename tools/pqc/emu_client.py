# SPDX-License-Identifier: AGPL-3.0-only
# SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
# Talks CTAP2 to Pico FIDO's emulation build over its TCP "HID" socket (port 35962).
import socket, struct, sys
from fido2.hid import CtapHidDevice, CtapHidConnection, HidDescriptor
from fido2.ctap2 import Ctap2

class TcpConn(CtapHidConnection):
    def __init__(self, port=35962):
        self.s = socket.create_connection(("127.0.0.1", port))
    def close(self): self.s.close()
    def write_packet(self, data):
        data = bytes(data).ljust(64, b"\0")
        self.s.sendall(struct.pack(">H", len(data)) + data)
    def _recv(self, n):
        b = b""
        while len(b) < n:
            c = self.s.recv(n - len(b))
            if not c: raise IOError("closed")
            b += c
        return b
    def read_packet(self):
        n = struct.unpack(">H", self._recv(2))[0]
        return self._recv(n)

def open_ctap2(port=35962):
    desc = HidDescriptor("emu", 0x2E8A, 0x10FE, 64, 64, "emu", "0")
    return Ctap2(CtapHidDevice(desc, TcpConn(port)))
