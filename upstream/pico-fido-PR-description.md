This adds post-quantum ML-DSA (FIPS 204) passkeys to makeCredential and
getAssertion, using the mldsa-native library that pico-keys-sdk already
fetches with ENABLE_PQC. Nothing changes unless the firmware is built with
-DENABLE_PQC=1.

### What it does
- COSE algorithms -48 (ML-DSA-44) and -49 (ML-DSA-65) as in RFC 9964, with
  the AKP key type (kty 7, public key in label -1).
- Keys are derived from the credential like the EC keys (same key path and
  derive_key material, then an HMAC with a per-level label for the 32-byte
  ML-DSA seed). Nothing extra is stored.
- Pure ML-DSA signatures with an empty context over
  authenticatorData || clientDataHash, hedged with the device RNG.
- Self attestation signs with the new ML-DSA key; batch and enterprise
  attestation still use the ES256 attestation key.
- getInfo lists -49 and -48 after the EC algorithms; the site's order still
  decides which algorithm is used.
- Resident ML-DSA credentials keep their public key in the resident
  container, so credential management returns it.
- With ENABLE_PQC: USB_BUFFER_SIZE 8192 (an ML-DSA-65 makeCredential
  response is about 5.5 KB) and MLD_CONFIG_REDUCE_RAM.
- ESP32: adds the mldsa44/65/87 component folders, which pico-keys-sdk
  requires but does not add to EXTRA_COMPONENT_DIRS.

### Testing
- Emulation build on Linux with python-fido2: register and sign in with -48
  and -49, resident and non-resident, credential management, and after a
  restart. Every signature was checked with a separate ML-DSA implementation
  (dilithium-py), and a changed signature is rejected.
- Builds with and without ENABLE_PQC.
- Not yet tried on RP2350 or ESP32-S3 hardware. Measured with
  -fstack-usage, ML-DSA-65 key generation or signing needs about 18 KB of
  stack on top of the getAssertion frame (about 12 KB).

Not covered yet: ML-DSA-87, Vault export of ML-DSA credentials, and
credential import.

A companion pull request to pico-keys-sdk lets the emulation keep the larger
USB buffer and gives the ESP32 tasks more stack when ENABLE_PQC is on.

This came out of ImageKey (https://github.com/MindFarter/ImageKey), an
open-source key with a screen built on Pico FIDO. Thank you for Pico FIDO.
