#!/bin/sh
set -eu
DUALC=${1:-./build/dualc}
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

"$DUALC" check examples/hello.dual
"$DUALC" run examples/hello.dual > "$TMP/out"
printf '7\n' > "$TMP/expected"
diff -u "$TMP/expected" "$TMP/out"

cat > "$TMP/bilingual.dual" <<'DUAL'
task main()
    let answer := 40 + 2
    print(answer)
DUAL
"$DUALC" run "$TMP/bilingual.dual" > "$TMP/out"
printf '42\n' > "$TMP/expected"
diff -u "$TMP/expected" "$TMP/out"

cat > "$TMP/equality.dual" <<'DUAL'
tarea main()
    imprimir(5 = 5)
DUAL
"$DUALC" run "$TMP/equality.dual" > "$TMP/out"
printf '1\n' > "$TMP/expected"
diff -u "$TMP/expected" "$TMP/out"

cat > "$TMP/divzero.dual" <<'DUAL'
tarea main()
    imprimir(5 / 0)
DUAL
if "$DUALC" run "$TMP/divzero.dual" > /dev/null 2>&1; then
    echo "ERROR: division by zero was accepted" >&2
    exit 1
fi

echo "DUAL: todas las pruebas iniciales pasaron"
