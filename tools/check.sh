#!/bin/sh
# Controles des schemas sur PC : sh tools/check.sh [--overlap | --shots dossier]   (gcc requis)
set -e
cd "$(dirname "$0")/.."
NB=tools
gcc -std=gnu11 -O1 -w -I"$NB/host" -Ielecform/src tools/check_schemas.c -o /tmp/elecform_check -lm
/tmp/elecform_check "$@"
