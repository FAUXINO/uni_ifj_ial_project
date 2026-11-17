# uni_ifj_ial_project

## Konvence generování kódu

### Kostra programu
- program začíná hlavičkou `.IFJcode26`, následně se definují pomocné proměnné, následně `CALL $main`, `CLEARS` a `EXIT int@0`, následně těla funkcí a nakonec vestavěné funkce

### Volání funkcí
- argumenty se pushují na datový zásobník zleva doprava volajícím, který zavolá `CALL $jmeno`
- každá funkce začíná vygenerovaným kódem `CREATEFRAME` `PUSHFRAME` a potom ve smyčce `DEFVAR` a `POPS` pro parametry v opačném pořadí

### Návratová hodnota
- před příkazy `POPFRAME` a `RETURN` na konci funkce zůstane na datovém zásobníku právě jedna hodnota
- hodnota, kterou funkce vrací, je hodnota posledního příkazu funkce, nebo hodnota z `return` a když je návratový typ `Unit` tak vrací `nil`

### Proměnné
- lokální proměnné jsou v `LF@jmeno$n`, kde n je unikátní číslo, parametry funkcí jsou v `LF@jmeno`
- pomocné globální proměnné generátoru jsou `GF@$tmp1`, `GF@$tmp2` a `GF@$trash`
- `DEFVAR` se vždy generuje na začátku funkce, protože druhý `DEFVAR` by skončil chybou 52

### Návěští
- každá funkce má jméno `$jmeno`
- řízení toku, pomocí unikátního čísla n návěští má `$if$else$n`, `$if$end$n`, `$while$start$n`, `$while$end$n`, `$print$val$n`, `$read$ok$n`
- Vestavěné funkce mají `$builtin$toStr`, `$builtin$ord` a `$builtin$subStr`
- jména, která začínají na `$`, nemůžou kolidovat s IFJ26 kódem, protože IFJ26 identifikátory nemůžou mít `$` ve jméně

### Výrazy
- každý výraz se zpracovává na datovém zásobníku, kde nechá právě jednu hodnotu

### Hodnota ()
- reprezentuje se jako `nil@nil` ve výsledném kódu a `print` ji vypíše jako `()`