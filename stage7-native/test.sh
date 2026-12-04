#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
mkdir -p build
python3 fixtures/make_exec.py
python3 fixtures/make_runtime.py
cc -std=c11 -O2 -Wall -Wextra -Werror native/guest.c native/main.c -o build/guest
cc -std=c11 -O2 -Wall -Wextra -Werror native/guest.c native/selftest.c native/selftest_main.c -o build/selftest
python3 -m unittest discover -s tests -v
./build/guest fixtures/standalone.macho
./build/guest fixtures/hello.macho
./build/selftest fixtures/standalone.macho fixtures/hello.macho
