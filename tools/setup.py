#!/usr/bin/env python3
"""Installe les outils de compilation de NumBase dans ~/.numbase (une seule fois).

  python tools/setup.py

  - arm-none-eabi-gcc (xPack, telecharge depuis github.com/xpack-dev-tools)
  - nwlink (l'outil officiel NumWorks, installe avec npm : il faut Node.js, https://nodejs.org)

Ce qui a deja ete installe n'est pas retelecharge. Rien de NumPlay n'est utilise.
"""
import os
import platform
import shutil
import subprocess
import sys
import tarfile
import urllib.request
import zipfile

GCC_VERSION = "15.2.1-1.1"
NWLINK_VERSION = "1.0.0"
HOME = os.path.join(os.path.expanduser("~"), ".numbase")


def gcc_asset():
    m = platform.machine().lower()
    arm = m in ("arm64", "aarch64")
    base = f"xpack-arm-none-eabi-gcc-{GCC_VERSION}"
    if sys.platform.startswith("win"):
        return f"{base}-win32-x64.zip"
    if sys.platform == "darwin":
        return f"{base}-darwin-{'arm64' if arm else 'x64'}.tar.gz"
    return f"{base}-linux-{'arm64' if arm else 'x64'}.tar.gz"


def install_gcc():
    folder = os.path.join(HOME, f"xpack-arm-none-eabi-gcc-{GCC_VERSION}")
    if os.path.isdir(folder):
        print("gcc : deja installe")
        return
    name = gcc_asset()
    url = f"https://github.com/xpack-dev-tools/arm-none-eabi-gcc-xpack/releases/download/v{GCC_VERSION}/{name}"
    dest = os.path.join(HOME, name)
    print(f"gcc : telechargement de {name} (environ 150 Mo, ca peut durer quelques minutes)")
    urllib.request.urlretrieve(url, dest)
    print("gcc : decompression")
    if name.endswith(".zip"):
        zipfile.ZipFile(dest).extractall(HOME)
    else:
        tarfile.open(dest).extractall(HOME)
    os.remove(dest)
    print("gcc : OK")


def install_nwlink():
    if os.path.exists(os.path.join(HOME, "node_modules", ".bin", "nwlink.cmd" if sys.platform.startswith("win") else "nwlink")):
        print("nwlink : deja installe")
        return
    npm = shutil.which("npm") or shutil.which("npm.cmd")
    if not npm:
        sys.exit("setup: npm introuvable. Installe Node.js (https://nodejs.org), rouvre le terminal, puis relance.")
    print("nwlink : installation avec npm")
    subprocess.run([npm, "install", "--prefix", HOME, f"nwlink@{NWLINK_VERSION}"], check=True)
    print("nwlink : OK")


if __name__ == "__main__":
    os.makedirs(HOME, exist_ok=True)
    install_gcc()
    install_nwlink()
    print(f"\nTout est pret dans {HOME}. Tu peux compiler : python tools/build.py <dossier de l'app>")
