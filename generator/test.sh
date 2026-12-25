#!/bin/sh
# Regenere la partie CORE (elecform/src/core.h) puis lance les tests sur PC (gcc requis).
set -e
cd "$(dirname "$0")"
python3 gen/gen.py
python3 - <<'PY'
s = open("main.c", encoding="utf-8").read()
a = s.index("CORE BEGIN ===== */") + len("CORE BEGIN ===== */")
b = s.index("/* =====", a)
core = s[a:b]
open("gen/core.h", "w", encoding="utf-8").write(core)
# la partie CORE est aussi livree avec l'appli : elecform/src/core.h
open("../elecform/src/core.h", "w", encoding="utf-8").write(
    "/* Fichier fabrique par generator/test.sh (a partir de generator/gen/fiches_*.py) : ne pas modifier a la main.\n"
    " * La table des fiches et le calcul d'ElecForm. */\n#ifndef ELECFORM_CORE_H\n#define ELECFORM_CORE_H\n" + core.strip("\n") + "\n#endif\n")
PY
gcc -O1 -Wall -Wextra -Wdouble-promotion -Wno-unused-function -Wno-unused-parameter -Wno-unused-variable -Igen gen/test_all.c -o gen/test_all -lm
./gen/test_all
gcc -O1 -Wall -Wextra -Wdouble-promotion -Wno-unused-function -Igen gen/test_math.c -o gen/test_math -lm
./gen/test_math
python3 gen/check_steps.py
