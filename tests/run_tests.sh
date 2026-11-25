#!/usr/bin/env bash
# run_tests.sh - end-to-end tests of the IFJ26 compiler (scanner -> parser ->
# semantics -> codegen -> IFJcode26 interpreter).
#
# Usage (from the project root):
#   ./tests/run_tests.sh                    # tests ./ifj26
#   ./tests/run_tests.sh ./ifj26 run_for    # only cases whose name contains "run_for"
#   IFJ_VM="python3 ic26.py" ./tests/run_tests.sh   # use a different interpreter
#
# Every case is tests/cases/NAME.ifj plus optional files:
#   NAME.rc    expected compiler exit code (default 0)
#   NAME.in    stdin of the interpreted program
#   NAME.out   expected stdout of the interpreted program (compiled code is
#              executed only when this file exists)
#   NAME.vmrc  expected exit code of the interpreter (default 0)

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
COMPILER="${1:-$HERE/../ifj26}"
FILTER="${2:-}"
VM_PYTHON="python3"
VM_SCRIPT="$HERE/ifjvm.py"

if [ ! -x "$COMPILER" ]; then
    echo "Compiler '$COMPILER' not found. Run 'make' first." >&2
    exit 2
fi

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

pass=0
fail=0
failed=()

for src in "$HERE"/cases/*.ifj; do
    name="$(basename "$src" .ifj)"
    base="${src%.ifj}"
    if [ -n "$FILTER" ] && [[ "$name" != *"$FILTER"* ]]; then
        continue
    fi

    exp_rc=0;   [ -f "$base.rc" ]   && exp_rc="$(tr -d '[:space:]' < "$base.rc")"
    exp_vmrc=0; [ -f "$base.vmrc" ] && exp_vmrc="$(tr -d '[:space:]' < "$base.vmrc")"

    problems=""
    timeout 20 "$COMPILER" < "$src" > "$TMP/code" 2> "$TMP/err"
    rc=$?

    if grep -qE 'AddressSanitizer|LeakSanitizer|runtime error:' "$TMP/err"; then
        problems+="sanitizer report; "
    fi

    if [ "$rc" -ne "$exp_rc" ]; then
        problems+="compiler exit code $rc, expected $exp_rc; "
    elif [ "$exp_rc" -ne 0 ]; then
        if [ -s "$TMP/code" ]; then
            problems+="code was generated although the compilation failed; "
        fi
    elif [ -f "$base.out" ]; then
        in_file="$base.in"
        [ -f "$in_file" ] || in_file=/dev/null
        "$VM_PYTHON" "$VM_SCRIPT" "$TMP/code" < "$in_file" > "$TMP/prog_out" 2> "$TMP/vm_err"
        vmrc=$?
        if [ "$vmrc" -ne "$exp_vmrc" ]; then
            problems+="interpreter exit code $vmrc, expected $exp_vmrc; "
        fi
        if ! cmp -s "$TMP/prog_out" "$base.out"; then
            got="$(head -c 120 "$TMP/prog_out" | tr '\n' ' ')"
            want="$(head -c 120 "$base.out" | tr '\n' ' ')"
            problems+="output '$got' expected '$want'; "
        fi
    fi

    if [ -z "$problems" ]; then
        pass=$((pass + 1))
        echo "PASS  $name"
    else
        fail=$((fail + 1))
        failed+=("$name")
        echo "FAIL  $name: $problems"
        first_err="$(head -n 1 "$TMP/err")"
        [ -n "$first_err" ] && echo "        compiler said: $first_err"
    fi
done

echo
echo "passed: $pass, failed: $fail"
if [ "$fail" -ne 0 ]; then
    printf 'failed cases: %s\n' "${failed[*]}"
    exit 1
fi
