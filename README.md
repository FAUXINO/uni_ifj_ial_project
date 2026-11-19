# uni_ifj_ial_project

## Konvence generování kódu

### Kostra programu
- program začíná hlavičkou `.IFJcode26`, následně se definují pomocné proměnné, následně se volá funkce s anotací `@main` pod svým jménem, `CLEARS` a `EXIT int@0`, následně těla funkcí a nakonec vestavěné funkce

### Volání funkcí
- argumenty se pushují na datový zásobník zleva doprava volajícím, který zavolá `CALL $jmeno`
- každá funkce začíná vygenerovaným kódem `CREATEFRAME` `PUSHFRAME` a potom ve smyčce `DEFVAR` a `POPS` pro parametry v opačném pořadí
- když je parametr typu `Double` a argument typu `Int`, převede volající argument pomocí `INT2FLOATS`

### Návratová hodnota
- před příkazy `POPFRAME` a `RETURN` na konci funkce zůstane na datovém zásobníku právě jedna hodnota
- hodnota, kterou funkce vrací, je hodnota posledního příkazu funkce, nebo hodnota z `return` a když je návratový typ `Unit` tak vrací `nil`

### Proměnné
- lokální proměnné jsou v `LF@jmeno$n`, kde n je unikátní číslo, parametry funkcí jsou v `LF@jmeno`
- pomocné globální proměnné generátoru jsou `GF@$tmp1`, `GF@$tmp2` a `GF@$trash`
- `DEFVAR` se vždy generuje na začátku funkce, protože druhý `DEFVAR` by skončil chybou 52

### Návěští
- každá funkce má jméno `$jmeno`
- řízení toku, pomocí unikátního čísla n návěští má `$if$else$n`, `$if$end$n`, `$while$start$n`, `$while$end$n`, `$print$val$n`, `$print$end$n`, `$read$ok$n`, `$and$false$n`, `$and$end$n`, `$or$true$n`, `$or$end$n`
- Vestavěné funkce mají `$builtin$toStr`, `$builtin$ord`, `$builtin$subStr`, `$builtin$floor`
- jména, která začínají na `$`, nemůžou kolidovat s IFJ26 kódem, protože IFJ26 identifikátory nemůžou mít `$` ve jméně

### Výrazy
- každý výraz se zpracovává na datovém zásobníku, kde nechá právě jednu hodnotu
- `Int` se převádí na `Double` pomocí `INT2FLOATS`, když je cílovým typem `Double` (deklarace, přiřazení, `return`, argument) nebo když je druhý operand aritmetiky `Double`
- dělení dvou `Int` používá `IDIVS`, jinak `DIVS`
- `+` mezi dvěma `String` se dělá přes `GF@$tmp1`, `GF@$tmp2` a `CONCAT`, protože zásobníková verze neexistuje
- `!=` je `EQS` a `NOTS`, `<=` je `GTS` a `NOTS`, `>=` je `LTS` a `NOTS`
- `&&` a `||` se vyhodnocují zkráceně, pravá strana se vyhodnotí jen tehdy, když na ní výsledek závisí

### Vestavěné funkce
- přímo na místě volání se generují `print`, `readInt`, `readDouble`, `readLine`, `readBoolean`, `toInt`, `chr` a `strLength`
- přes `CALL` se volají `toStr`, `ord`, `subStr` a `floor`
- při neplatném vstupu nebo konci vstupu vrací `readInt` `0`, `readDouble` `0.0`, `readLine` `""` a `readBoolean` `false`
- `ord` mimo rozsah řetězce vrací `-1`
- parser posílá členy hodnot jako volání funkcí: `x.toString` jako `toStr(x)`, `x.toInt` jako `toInt(x)`, `s.length` jako `strLength(s)` a `x.floor` jako `$floor(x)`

### Hodnota ()
- reprezentuje se jako `nil@nil` ve výsledném kódu a `print` ji vypíše jako `()`