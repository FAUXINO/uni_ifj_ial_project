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

# Překladač musí existovat
if [ ! -x "$COMPILER" ]; then
    echo -e "${RED}Chyba:${RESET} Spustitelný soubor překladače '$COMPILER' nebyl nalezen. Spusť nejprve 'make'."
    exit 1
fi

# Interpret: nejdřív zadaná cesta, pak hledání v PATH
if [ ! -x "$INTERPRETER" ]; then
    found=$(command -v ic26int 2>/dev/null)
    if [ -n "$found" ]; then
        INTERPRETER="$found"
    fi
fi

# Dočasné soubory v jedné dočasné složce
TMP_DIR=$(mktemp -d)
TMP_CODE="$TMP_DIR/code.ifjcode"
TMP_OUT="$TMP_DIR/out"
TMP_ERR="$TMP_DIR/err"
trap 'rm -rf "$TMP_DIR"' EXIT

passed=0
failed=0
skipped=0
failed_tests=()

# Zaznamená neúspěšný test
fail() {
    failed=$((failed + 1))
    failed_tests+=("$1")
}

for ifj_file in "$TEST_DIR"/*.ifj26 "$TEST_DIR"/*/*.ifj26; do
    # Pokud složka neobsahuje žádný .ifj26, glob zůstane nerozvinutý
    [ -f "$ifj_file" ] || continue

    base="${ifj_file%.ifj26}"
    rc_file="${base}.rc"
    in_file="${base}.in"
    out_file="${base}.out"
    test_name="${ifj_file#$TEST_DIR/}"

    # Očekávaný návratový kód (výchozí 0)
    if [ -f "$rc_file" ]; then
        expected_rc=$(tr -d '[:space:]' < "$rc_file")
    else
        expected_rc=0
    fi

    # 1. FÁZE: překlad
    "$COMPILER" < "$ifj_file" > "$TMP_CODE" 2> "$TMP_ERR"
    comp_rc=$?

    # Očekávaná chyba překladu
    case "$expected_rc" in
        1|2|3|4|5|6|7|10|99)
            if [ "$comp_rc" -eq "$expected_rc" ]; then
                echo -e "${GREEN}[PASS]${RESET} $test_name (očekávaná chyba překladu $expected_rc)"
                passed=$((passed + 1))
            else
                echo -e "${RED}[FAIL]${RESET} $test_name: překladač vrátil $comp_rc, očekáváno $expected_rc"
                [ -s "$TMP_ERR" ] && sed 's/^/  stderr: /' "$TMP_ERR"
                fail "$test_name"
            fi
            continue
            ;;
    esac

    # Překlad měl projít (očekáváme 0 nebo běhovou chybu)
    if [ "$comp_rc" -ne 0 ]; then
        echo -e "${RED}[FAIL]${RESET} $test_name: překlad selhal s kódem $comp_rc (očekáván úspěšný překlad)"
        [ -s "$TMP_ERR" ] && sed 's/^/  stderr: /' "$TMP_ERR"
        fail "$test_name"
        continue
    fi

    # 2. FÁZE: spuštění v interpretu
    if [ ! -x "$INTERPRETER" ]; then
        echo -e "${YELLOW}[SKIP]${RESET} $test_name: překlad OK, ale interpret nebyl nalezen"
        skipped=$((skipped + 1))
        continue
    fi

    if [ -f "$in_file" ]; then
        "$INTERPRETER" "$TMP_CODE" < "$in_file" > "$TMP_OUT" 2> "$TMP_ERR"
    else
        "$INTERPRETER" "$TMP_CODE" < /dev/null > "$TMP_OUT" 2> "$TMP_ERR"
    fi
    int_rc=$?

    if [ "$int_rc" -ne "$expected_rc" ]; then
        echo -e "${RED}[FAIL]${RESET} $test_name: interpret vrátil $int_rc, očekáváno $expected_rc"
        [ -s "$TMP_ERR" ] && sed 's/^/  ic26int stderr: /' "$TMP_ERR"
        fail "$test_name"
        continue
    fi

    # 3. FÁZE: porovnání výstupu
    if [ -f "$out_file" ]; then
        if ! diff -u "$out_file" "$TMP_OUT" > "$TMP_ERR"; then
            echo -e "${RED}[FAIL]${RESET} $test_name: výstup na stdout nesedí:"
            sed 's/^/  /' "$TMP_ERR"
            fail "$test_name"
            continue
        fi
        if [ "$expected_rc" -ne 0 ]; then
            echo -e "${GREEN}[PASS]${RESET} $test_name (očekávaná běhová chyba $expected_rc)"
        else
            echo -e "${GREEN}[PASS]${RESET} $test_name"
        fi
    else
        echo -e "${GREEN}[PASS]${RESET} $test_name (bez kontroly výstupu, chybí $(basename "$out_file"))"
    fi
    passed=$((passed + 1))
done

total=$((passed + failed))

if [ $((total + skipped)) -eq 0 ]; then
    echo -e "${YELLOW}Upozornění:${RESET} ve složce '$TEST_DIR' nebyly nalezeny žádné soubory *.ifj26."
    exit 0
fi

echo "--------------------------------------------------"
echo "Výsledek: $passed/$total testů prošlo, $failed selhalo, $skipped přeskočeno."

if [ "$failed" -gt 0 ]; then
    echo "Selhané testy: ${failed_tests[*]}"
    exit 1
fi

exit 0
