#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
gcc -std=c11 -O2 -Wall -Wextra -pthread -o target/isochron-agent target/agent.c
exec python3 host/server.py
