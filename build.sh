#!/bin/sh
# Builds the three games and OverDrive -> overdrive/build/overdrive.j64. JAGTOOLS: Budfolk's Jaguar tools, else sdk/jaguar-tools here.
set -e
cd "$(dirname "$0")"
export JAGTOOLS="${JAGTOOLS:-$PWD/sdk/jaguar-tools}"
(cd jagmahjongg && python3 build.py cart)
(cd fourwinds && python3 build.py)
(cd jagswarm && python3 build.py)
(cd overdrive && python3 build.py)
