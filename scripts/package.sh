#!/usr/bin/env bash
# Gera o .zip de entrega a partir do último commit, com o nome exigido no enunciado:
#   matricula1-matricula2-matricula3-<md5 do arquivo>.zip
# Uso: scripts/package.sh 20001101 20010203 20020304
set -euo pipefail

if [ "$#" -lt 1 ]; then
    echo "Uso: $0 <matricula> [matricula...]" >&2
    exit 1
fi

if [ -n "$(git status --porcelain)" ]; then
    echo "Aviso: há mudanças sem commit; elas NÃO entram no zip." >&2
fi

prefixo=$(IFS=-; echo "$*")
tmp=$(mktemp --suffix=.zip)
git archive --format=zip --output="$tmp" HEAD
md5=$(md5sum "$tmp" | cut -d' ' -f1)
destino="${prefixo}-${md5}.zip"
mv "$tmp" "$destino"
echo "Gerado: $destino"
