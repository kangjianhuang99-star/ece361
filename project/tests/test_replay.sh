#!/bin/sh
set -u

program=${1:-./vending}
work=$(mktemp -d) || exit 1
trap 'rm -rf "$work"' EXIT HUP INT TERM
passed=0
failed=0

check_result()
{
    if [ "$1" -eq 0 ]; then
        echo "PASS $2"
        passed=$((passed + 1))
    else
        echo "FAIL $2"
        failed=$((failed + 1))
    fi
}

for name in normal thresholds temperature_lockout midnight growth unexpected; do
    result=0
    if TZ=UTC+11 "$program" "scenarios/$name.txt" > "$work/trace" 2> "$work/error"; then
        diff -u "scenarios/$name.expected" "$work/trace" || result=1
    else
        result=1
    fi
    if [ -f "scenarios/$name.history.expected" ]; then
        diff -u "scenarios/$name.history.expected" "$work/error" || result=1
    elif [ -s "$work/error" ]; then
        cat "$work/error"
        result=1
    fi
    check_result "$result" "$name scenario"
done

printf 'start 1791273600\n0 5.0 60 0x0\n59 5.0 60 0x0\n' > "$work/clock.txt"
result=0
if TZ=UTC+11 "$program" "$work/clock.txt" > "$work/trace" 2> "$work/error"; then
    [ "$(head -n 1 "$work/trace")" = '2026-10-06 08:00:00 state=IDLE temp=5.0 rh=60.0 leds=0x0 status=0x00000000' ] || result=1
    [ "$(tail -n 1 "$work/trace")" = '2026-10-06 08:00:59 state=IDLE temp=5.0 rh=60.0 leds=0x0 status=0x00000000' ] || result=1
    [ "$(wc -l < "$work/trace")" -eq 60 ] || result=1
else
    result=1
fi
if [ -s "$work/error" ]; then cat "$work/error"; result=1; fi
check_result "$result" "UTC start and 59 seconds"

printf 'start 1803859199\n0 5.0 60 0x0\n1 5.0 60 0x0\n' > "$work/calendar.txt"
result=0
if TZ=UTC+11 "$program" "$work/calendar.txt" > "$work/trace" 2> "$work/error"; then
    [ "$(head -n 1 "$work/trace")" = '2027-02-28 23:59:59 state=IDLE temp=5.0 rh=60.0 leds=0x0 status=0x00000000' ] || result=1
    [ "$(tail -n 1 "$work/trace")" = '2027-03-01 00:00:00 state=IDLE temp=5.0 rh=60.0 leds=0x0 status=0x00000000' ] || result=1
else
    result=1
fi
if [ -s "$work/error" ]; then cat "$work/error"; result=1; fi
check_result "$result" "February to March"

result=0
if "$program" tests/scenario_invalid/missing_field.txt > "$work/trace" 2> "$work/error"; then
    result=1
fi
[ ! -s "$work/trace" ] || result=1
grep -q 'Invalid scenario at line 2' "$work/error" || result=1
check_result "$result" "invalid scenario exit and diagnostic"

for name in report growth; do
    result=0
    if TZ=UTC+11 "$program" "scenarios/$name.txt" --report > "$work/trace" 2> "$work/error"; then
        diff -u "scenarios/$name.report.expected" "$work/trace" || result=1
    else
        result=1
    fi
    if [ -s "$work/error" ]; then cat "$work/error"; result=1; fi
    check_result "$result" "$name state time report"
done

result=0
if "$program" scenarios/normal.txt --unknown > "$work/trace" 2> "$work/error"; then
    result=1
fi
[ ! -s "$work/trace" ] || result=1
grep -q 'Usage:' "$work/error" || result=1
check_result "$result" "unknown option rejected"

echo "$passed passed, $failed failed"
[ "$failed" -eq 0 ]
