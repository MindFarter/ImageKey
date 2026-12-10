# Sending the ML-DSA change to Pico FIDO

This folder holds the ML-DSA (post-quantum passkey) change as two pull request
files, ready to send to Pol Henarejos:

| File                                                        | For the repository                       |
|-------------------------------------------------------------|------------------------------------------|
| pico-fido-0001-Add-ML-DSA-44-and-ML-DSA-65-passkeys.patch   | github.com/polhenarejos/pico-fido        |
| pico-keys-sdk-0001-Make-room-for-ML-DSA.patch               | github.com/polhenarejos/pico-keys-sdk    |

Each file is a complete git commit: the code change plus its title and
description. On GitHub, a pull request is a request to the owner of a
repository to take a change from your own copy (a "fork") of it. You make the
fork, put the commit in it, and then ask for it to be pulled in.

Send the pico-fido one first; it is the main change. The pico-keys-sdk one is
small: it is needed for ML-DSA-65 on the emulation build and gives the ESP32
tasks enough stack. Say so in each pull request so Pol can see they belong
together.

Neither file contains anything from ImageKey (no screen, pictures or secure chip
code). They only add ML-DSA to Pico FIDO, off unless built with -DENABLE_PQC=1.


## How to send them

docs/GITHUB-SETUP.md, Part 3, goes through it step by step, from forking Pico
FIDO on GitHub to opening the pull requests. The titles and descriptions to
paste are below.


## Titles and descriptions

| Pull request   | Title                                                                         | Description file                    |
|----------------|-------------------------------------------------------------------------------|-------------------------------------|
| pico-fido      | Add ML-DSA-44 and ML-DSA-65 passkeys (COSE -48, -49)                          | pico-fido-PR-description.md         |
| pico-keys-sdk  | Make room for ML-DSA (ENABLE_PQC) in the USB buffer and ESP32 task stacks     | pico-keys-sdk-PR-description.md     |

The guide's commands pass these files to GitHub, so nothing needs copying by
hand. If you use the GitHub website instead, open the file and paste its text
into the description box.
