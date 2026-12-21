#!/bin/sh
# Corre adentro del contenedor (ver linux.Dockerfile). /src = el repo, montado.
# Se prueba lo que esta en el indice de git (git add), con finales de linea LF:
# asi da igual que en Windows los archivos tengan CRLF.
set -e
git config --global --add safe.directory '*'
rm -rf /fw/* && git --git-dir=/src/.git --work-tree=/src checkout-index -a --prefix=/fw/
cd /fw
make all
make test
for ej in $(ls -d examples/[0-9]*/ | xargs -n1 basename | cut -c1-2); do
    FW_MAX_FRAMES=20 make run EJ=$ej > /tmp/run.txt 2>&1 || { cat /tmp/run.txt; echo "FALLO el ejemplo $ej"; exit 1; }
    if grep -iE "error|traceback|fatal|no se pudo|omitido" /tmp/run.txt; then echo "FALLO el ejemplo $ej"; exit 1; fi
done
echo "ejemplos: todos corren"
make dist EJ=${EJ_DIST:-30}
ls -la dist/*/c
