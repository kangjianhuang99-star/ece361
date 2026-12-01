#!/bin/sh
set -u

work=$(mktemp -d) || exit 1
trap 'rm -rf "$work"' EXIT HUP INT TERM
passed=0
failed=0

run_test()
{
    result=0
    "$@" > "$work/log" 2>&1 || result=1
    cat "$work/log"
    set -- $(awk '/^[0-9]+ passed, [0-9]+ failed$/ {p=$1; f=$3; found=1}
                   END {if (found) print p, f; else print 0, 1}' "$work/log")
    passed=$((passed + $1))
    failed=$((failed + $2))
    if [ "$result" -ne 0 ] && [ "$2" -eq 0 ]; then
        failed=$((failed + 1))
    fi
}

for program in tests/test_sensor tests/test_store tests/test_status tests/test_fsm tests/test_scenario tests/test_aux tests/test_report; do
    run_test "./$program"
done
run_test sh tests/test_replay.sh ./tests/vending_sanitized
echo "$passed passed, $failed failed"
[ "$failed" -eq 0 ]
