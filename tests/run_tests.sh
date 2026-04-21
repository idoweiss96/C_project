#!/bin/bash
# run_tests.sh - run all assembler tests and report pass/fail
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
ASSEMBLER="$SCRIPT_DIR/../assembler"
cd "$SCRIPT_DIR"
PASS=0
FAIL=0

run_valid() {
    local f="$1"
    if "$ASSEMBLER" "$f" > /dev/null 2>&1; then
        echo "PASS: $f"
        PASS=$((PASS+1))
    else
        echo "FAIL: $f (expected success)"
        "$ASSEMBLER" "$f" 2>&1 | sed 's/^/     /'
        FAIL=$((FAIL+1))
    fi
}

run_invalid() {
    local f="$1"
    if ! "$ASSEMBLER" "$f" > /dev/null 2>&1; then
        echo "PASS: $f (correctly rejected)"
        PASS=$((PASS+1))
    else
        echo "FAIL: $f (should have been rejected)"
        FAIL=$((FAIL+1))
    fi
}

echo "=== Valid programs (should assemble) ==="
run_valid t1_stop
run_valid t2_regs
run_valid t3_data
run_valid t4_labels
run_valid t5_macros
run_valid t6_relative
run_valid t11_full
run_valid t12_extern_used
run_valid t13_entry_forward
run_valid t14_standalone_label
run_valid t18_data_boundary

echo ""
echo "=== Invalid programs (should be rejected) ==="
run_invalid t7_err_bad_label
run_invalid t8_err_dup_label
run_invalid t9_err_undef_entry
run_invalid t10_err_extra_operand
run_invalid t15_err_imm_range
run_invalid t16_err_lea_imm
run_invalid t17_err_macro_reserved

echo ""
echo "=== Results: $PASS passed, $FAIL failed ==="
[ "$FAIL" -eq 0 ] && exit 0 || exit 1
