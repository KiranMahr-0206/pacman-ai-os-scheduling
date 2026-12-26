#!/usr/bin/env bash
set -e

cd "$(dirname "$0")"
make clean
make
make test

if [ -d "venv" ]; then
  source venv/bin/activate
fi

python3 frontend/main.py
