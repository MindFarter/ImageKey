# ML-DSA tests (tools/pqc)

These test the ML-DSA passkeys and "pick the strongest offered" on Pico FIDO's
emulation build: Pico FIDO compiled as a Linux program that acts as a key over a
local network port. No board is needed.

Every ML-DSA signature is checked with dilithium-py, a separate ML-DSA
implementation, so the key's own code is not checking itself.

## What you need

    sudo apt install cmake build-essential libtss2-dev
    pip install fido2 dilithium-py

## Build the emulation

    git clone https://github.com/polhenarejos/pico-fido
    cd pico-fido
    git checkout b97372c307cecc9136927cdd7cae133ee8702908
    git submodule update --init --recursive
    git apply /path/to/ImageKey/patches/pico-fido-mldsa.patch
    git apply /path/to/ImageKey/patches/pico-fido.patch
    git -C pico-keys-sdk apply /path/to/ImageKey/upstream/pico-keys-sdk-0001-Make-room-for-ML-DSA.patch
    mkdir build-emu
    cd build-emu
    cmake .. -DENABLE_EMULATION=1 -DENABLE_PQC=1 -DCMAKE_C_FLAGS=-DPREFER_STRONGEST_ALG
    make

The pico-keys-sdk patch from upstream/ is the one needed here: it lets the
emulation use the bigger USB buffer.

Without a TPM the emulation prints TPM errors when it starts. They do not stop
the tests.

## Run

In one terminal, from an empty folder (the emulation keeps its flash in
memory.flash there):

    /path/to/pico-fido/build-emu/pico_fido

In another:

    python3 test_mldsa.py        # ML-DSA-44 and -65, resident and not, sign in, tampering
    python3 test_strongest.py    # which algorithm is picked for each site list
    python3 test_credmgmt.py     # sets PIN 123456, lists the credential's key
    python3 test_restart.py      # stop and restart pico_fido first, then run this

test_credmgmt.py sets a PIN, so start from an empty folder (delete memory.flash)
before running test_mldsa.py again.
