#!/usr/bin/env python3
"""Compile une app NumBase en .nwa (a envoyer sur la calculatrice avec https://my.numworks.com/apps).

  python tools/build.py chemin/vers/l-app            -> <app>/output/<nom>.nwa
  python tools/build.py chemin/vers/l-app --name Nom  -> <app>/output/Nom.nwa (sinon : le nom du dossier)
  python tools/build.py chemin/vers/l-app test       -> lance <app>/test/test_*.c sur le PC (il faut gcc ou clang)

L'app est un dossier avec src/main.c (qui fait #include "nb.h") et src/icon.png (55 x 56).
Outils cherches dans le PATH, puis dans ~/.numbase (installes par tools/setup.py).
"""
import glob
import os
import re
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
NB = os.path.join(os.path.dirname(HERE), "nb")
HOME = os.path.join(os.path.expanduser("~"), ".numbase")
WIN = sys.platform in ("win32", "cygwin")


def find(name, extra_dirs):
    exe = shutil.which(name)
    if exe:
        return exe
    for d in extra_dirs:
        for ext in ((".exe", ".cmd") if WIN else ("",)):
            p = os.path.join(d, name + ext)
            if os.path.exists(p):
                return p
    sys.exit(f"build: {name} introuvable. Lance d'abord : python tools/setup.py")


def run(cmd, **kw):
    print(" ".join(os.path.basename(c) if i == 0 else c for i, c in enumerate(cmd)))
    r = subprocess.run(cmd, **kw)
    if r.returncode:
        sys.exit(f"build: echec (code {r.returncode}). Copie le message d'erreur au-dessus.")
    return r


def build(app, name=None):
    gcc = find("arm-none-eabi-gcc", glob.glob(os.path.join(HOME, "xpack-arm-none-eabi-gcc-*", "bin")))
    nwlink = find("nwlink", [os.path.join(HOME, "node_modules", ".bin")])
    out = os.path.join(app, "output")
    os.makedirs(out, exist_ok=True)
    name = name or os.path.basename(os.path.normpath(app))
    eadk = subprocess.run([nwlink, "eadk-cflags-device"], capture_output=True, text=True, check=True).stdout
    cflags = ["-std=c11"] + [f.replace('"', "") for f in re.findall(r'(?:[^\s"]|"[^"]*")+', eadk)]
    cflags += ["-I" + NB, "-Os", "-Wall", "-Wextra", "-fno-math-errno", "-fsingle-precision-constant"]
    ldflags = ["-Wl,--relocatable", "-nostartfiles", "--specs=nano.specs", "-Wl,-e,main",
               "-Wl,-u,eadk_app_name", "-Wl,-u,eadk_app_icon", "-Wl,-u,eadk_api_level"]
    main_o, icon_o, nwa = (os.path.join(out, n) for n in ("main.o", "icon.o", name + ".nwa"))
    run([gcc, *cflags, "-c", os.path.join(app, "src", "main.c"), "-o", main_o])
    run([nwlink, "png-icon-o", os.path.join(app, "src", "icon.png"), icon_o])
    run([gcc, *cflags, *ldflags, main_o, icon_o, "-o", nwa])
    print(f"\nOK : {nwa}")


def test(app):
    cc = shutil.which("gcc") or shutil.which("clang") or sys.exit("build: il faut gcc ou clang pour les tests")
    out = tempfile.mkdtemp(prefix="numbase-test-")
    files = sorted(glob.glob(os.path.join(app, "test", "test_*.c")))
    if not files:
        sys.exit("build: aucun test/test_*.c")
    for f in files:
        exe = os.path.join(out, os.path.basename(f)[:-2] + (".exe" if WIN else ""))
        run([cc, "-std=c11", "-Wall", "-Wextra", "-I" + NB, f, "-o", exe, "-lm"])
        run([exe])


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    app = os.path.abspath(sys.argv[1])
    if sys.argv[2:] == ["test"]:
        test(app)
    elif sys.argv[2:3] == ["--name"] and len(sys.argv) == 4:
        build(app, sys.argv[3])
    else:
        build(app)
