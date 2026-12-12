#!/usr/bin/env bash
# Gera o .zip de entrega a partir do último commit, com o nome exigido no enunciado:
#   matricula1-matricula2-matricula3-<md5 do arquivo>.zip
# Dentro: relatorio.pdf na raiz e o código em codigo/ (sem .git, build/ e third_party/,
# que não estão no commit, e sem o que o .gitattributes marca com export-ignore).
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
pasta=$(mktemp -d)
trap 'rm -rf "$pasta"' EXIT

git archive --format=tar --prefix=codigo/ HEAD | tar -x -C "$pasta"
git show HEAD:docs/relatorio/relatorio.pdf > "$pasta/relatorio.pdf"

# Mesma data do commit em tudo: o mesmo commit gera o mesmo zip e, portanto, o mesmo MD5
touch -d "@$(git log -1 --format=%ct)" "$pasta/relatorio.pdf"

# -X: sem atributos extras do sistema de arquivos (dono, permissões estendidas)
(cd "$pasta" && zip -q -r -X entrega.zip relatorio.pdf codigo)

md5=$(md5sum "$pasta/entrega.zip" | cut -d' ' -f1)
destino="${prefixo}-${md5}.zip"
mv "$pasta/entrega.zip" "$destino"
echo "Gerado: $destino"
