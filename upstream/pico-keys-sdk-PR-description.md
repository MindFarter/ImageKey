Companion to the Pico FIDO pull request that adds ML-DSA-44 and ML-DSA-65
passkeys.

- emulation.h: keep a USB_BUFFER_SIZE given by the build. Pico FIDO's ML-DSA
  support sets 8192; 4096 is too small for an ML-DSA-65 makeCredential
  response.
- ESP32: with ENABLE_PQC, the core0 and core1 tasks get 24 KB more stack
  (PICOKEYS_TASK_EXTRA_STACK, which can be overridden). ML-DSA-65 key
  generation and signing need about 18 KB of stack on top of the
  getAssertion frame, measured with -fstack-usage.

The emulation part was tested with the ML-DSA tests; the ESP32 stack part
has not been run on hardware yet.
