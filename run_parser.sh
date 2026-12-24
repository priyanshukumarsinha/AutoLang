#!/bin/bash
# Builds AutoLang and runs it, for example: ./run_parser.sh examples/brake.alang -r speed=80 brakePressed=true
cd "$(dirname "$0")" || exit 1
make --silent || exit 1
./build/autolang "$@"
