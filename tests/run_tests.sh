#!/usr/bin/env bash
# Projekt: Implementace překladače imperativního jazyka IFJ26
# Autor: Jan Blaška (xblaskj00)

COMPILER="${COMPILER:-./ifj26}"
INTERPRETER="${IC26INT:-./ic26int}"
TEST_DIR="${1:-tests}"

GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
RESET='\033[0m'

if [ ! -x "$COMPILER" ]; then
    echo -e "${RED}Chyba:${RESET} Spustitelný soubor překladače '$COMPILER' nebyl nalezen. Spusť nejprve 'make'."
    exit 1
fi

TMP_CODE=$(mktemp /tmp/ifj26_test_XXXXXX.ifjcode)
TMP_OUT=$(mktemp /tmp/ifj26_test_XXXXXX.out)
TMP_ERR=$(mktemp /tmp/ifj26_test_XXXXXX.err)

# Automatický úklid dočasných souborů při ukončení skriptu
trap 'rm -f "$TMP_CODE" "$TMP_OUT" "$TMP_ERR"' EXIT

passed=0
failed=0
failed_tests=()

# TODO Nalezení všech testovacích souborů *.ifj26

if [ "${#test_files[@]}" -eq 0 ]; then
    echo -e "${YELLOW}Upozornění:${RESET} Ve složce '$TEST_DIR' nebyly nalezeny žádné soubory *.ifj."
    exit 0
fi

for ifj_file in "${test_files[@]}"; do
    base="${ifj_file%.ifj26}"
    rc_file="${base}.rc"
    in_file="${base}.in"
    out_file="${base}.out"
    test_name=$(basename "$ifj_file")

    # Očekávaný návratový kód (výchozí je 0)
    if [ -f "$rc_file" ]; then
        expected_rc=$(tr -d '[:space:]' < "$rc_file")
    else
        expected_rc=0
    fi

    # 1. FÁZE: Překlad programu naším překladačem
    "$COMPILER" < "$ifj_file" > "$TMP_CODE" 2> "$TMP_ERR"
    comp_rc=$?

    # Kontrola, zda jde o očekávanou chybu překladu (kódy 1-7, 10, 99)
    case "$expected_rc" in
        1|2|3|4|5|6|7|10|99)
            if [ "$comp_rc" -eq "$expected_rc" ]; then
                echo -e "${GREEN}[PASS]${RESET} $test_name (očekávaná chyba překladu $expected_rc)"
                ((passed++))
            else
                echo -e "${RED}[FAIL]${RESET} $test_name: Překladač vrátil $comp_rc, očekáváno $expected_rc"
                [ -s "$TMP_ERR" ] && sed 's/^/  stderr: /' "$TMP_ERR"
                ((failed++))
                failed_tests+=("$test_name")
            fi
            continue
            ;;
    esac

    # Pokud měl překlad projít (očekáváme 0 nebo běhovou chybu 40), ale překladač selhal
    if [ "$comp_rc" -ne 0 ]; then
        echo -e "${RED}[FAIL]${RESET} $test_name: Překlad selhal s kódem $comp_rc (očekáván úspěšný překlad 0)"
        [ -s "$TMP_ERR" ] && sed 's/^/  stderr: /' "$TMP_ERR"
        ((failed++))
        failed_tests+=("$test_name")
        continue
    fi

    # 2. FÁZE: Spuštění vygenerovaného kódu v interpretu ic26int
    if [ ! -x "$INTERPRETER" ]; then
        echo -e "${YELLOW}[SKIP]${RESET} $test_name: Překlad OK (0), ale interpret '$INTERPRETER' nebyl nalezen."
        ((passed++))
        continue
    fi

    if [ -f "$in_file" ]; then
        "$INTERPRETER" "$TMP_CODE" < "$in_file" > "$TMP_OUT" 2> "$TMP_ERR"
    else
        "$INTERPRETER" "$TMP_CODE" < /dev/null > "$TMP_OUT" 2> "$TMP_ERR"
    fi
    int_rc=$?

    # Kontrola návratového kódu interpretu (např. 0 nebo běhová chyba 40)
    if [ "$int_rc" -ne "$expected_rc" ]; then
        echo -e "${RED}[FAIL]${RESET} $test_name: Interpret vrátil $int_rc, očekáváno $expected_rc"
        [ -s "$TMP_ERR" ] && sed 's/^/  ic26int stderr: /' "$TMP_ERR"
        ((failed++))
        failed_tests+=("$test_name")
        continue
    fi

    # Pokud jsme testovali běhovou chybu (např. 40) a návratový kód sedí, test prošel
    if [ "$expected_rc" -ne 0 ]; then
        echo -e "${GREEN}[PASS]${RESET} $test_name (očekávaná běhová chyba $expected_rc)"
        ((passed++))
        continue
    fi

    # 3. FÁZE: Porovnání standardního výstupu přes diff
    if [ -f "$out_file" ]; then
        if ! diff -u "$out_file" "$TMP_OUT" > "$TMP_ERR"; then
            echo -e "${RED}[FAIL]${RESET} $test_name: Výstup na stdout nesedí (diff):"
            sed 's/^/  /' "$TMP_ERR"
            ((failed++))
            failed_tests+=("$test_name")
            continue
        fi
    fi

    echo -e "${GREEN}[PASS]${RESET} $test_name"
    ((passed++))
done

total=$((passed + failed))
echo "--------------------------------------------------"
echo "Výsledek: $passed/$total testů prošlo, $failed selhalo."

if [ "$failed" -gt 0 ]; then
    echo "Selhané testy: ${failed_tests[*]}"
    exit 1
fi

exit 0