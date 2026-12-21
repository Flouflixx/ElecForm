#!/bin/sh
# Regenere main.c puis lance les tests sur PC (gcc requis).
set -e
cd "$(dirname "$0")"
python3 gen/gen.py
python3 - <<'PY'
s = open("main.c", encoding="utf-8").read()
a = s.index("CORE BEGIN ===== */") + len("CORE BEGIN ===== */")
b = s.index("/* =====", a)
open("gen/core.h", "w", encoding="utf-8").write(s[a:b])
PY
gcc -O1 -Wall -Wextra -Wdouble-promotion -Wno-unused-function -Wno-unused-parameter -Wno-unused-variable -Igen gen/test_all.c -o gen/test_all -lm
./gen/test_all
gcc -O1 -Wall -Wextra -Wdouble-promotion -Wno-unused-function -Igen gen/test_math.c -o gen/test_math -lm
./gen/test_math
python3 gen/check_steps.py
