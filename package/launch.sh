#!/bin/sh
cd "$(dirname "$0")" || exit 1
DX_HOME=. ./shandalargodot-dx > log.txt 2>&1
