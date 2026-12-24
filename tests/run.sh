#!/bin/bash
# ok_* programs must pass the type check, bad_* programs must fail it.
cd "$(dirname "$0")/.." || exit 1
fail=0
for f in tests/ok_*.alang tests/bad_*.alang examples/*.alang; do
    ./build/autolangparser "$f" -t > /tmp/autolang_out 2>&1
    code=$?
    case "$f" in
        tests/bad_*) want=1 ;;
        *) want=0 ;;
    esac
    if [ "$code" -eq "$want" ]; then
        echo "pass  $f"
    else
        echo "FAIL  $f (exit $code, wanted $want)"
        cat /tmp/autolang_out
        fail=1
    fi
done
exit $fail
