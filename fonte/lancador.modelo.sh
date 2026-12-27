#!/bin/bash
# LANCADOR-DO-ADAPTADOR v2 - Demon's Souls no R36S (ArkOS). Arquivo unico.
# Nao altera o sistema nem os arquivos do jogo.
# Desfazer: apague este arquivo e a pasta demons-souls-vita/adaptador.
case "$0" in */*) cd -- "${0%/*}" || exit 1 ;; esac
AQUI=$(pwd -P)
LOG="$AQUI/RESULTADO-ADAPTADOR.txt"
echo "=== ADAPTADOR lancador v2 ===" > "$LOG"
date >> "$LOG"
uname -a >> "$LOG"
free -m >> "$LOG" 2>&1
echo "este arquivo: $AQUI/${0##*/}" >> "$LOG"

falha() {
  echo "ERRO: $1" >> "$LOG"
  echo "--- conteudo das pastas ports ---" >> "$LOG"
  ls -la "$AQUI" /roms2/ports /roms/ports >> "$LOG" 2>&1
  sync
  exit 1
}

# 1. Acha a pasta do jogo.
JOGO=""
for d in "$AQUI" /roms2/ports /roms/ports; do
  if [ -z "$JOGO" ] && [ -f "$d/demons-souls-vita/runtime/dsv-vk" ]; then
    JOGO="$d/demons-souls-vita"
  fi
done
[ -n "$JOGO" ] || falha "nao achei a pasta demons-souls-vita com o jogo"
echo "jogo: $JOGO" >> "$LOG"

# 2. Acha o lancador original pelo conteudo, com qualquer nome.
ORIGINAL=""
for f in "${JOGO%/*}"/*.sh "$AQUI"/*.sh /roms2/ports/*.sh /roms/ports/*.sh; do
  if [ -z "$ORIGINAL" ] && [ -f "$f" ] && grep -q "^NXV7_PORT=.demons-souls-vita" "$f"; then
    ORIGINAL="$f"
  fi
done
[ -n "$ORIGINAL" ] || falha "nao achei o lancador original do jogo (Demon's Souls.sh)"
echo "lancador original: $ORIGINAL" >> "$LOG"

# 3. Grava a biblioteca do adaptador (vem no fim deste arquivo).
ADAPT="$JOGO/adaptador"
LIB="$ADAPT/libadaptador-vk.so"
mkdir -p "$ADAPT" || falha "nao consegui criar $ADAPT"
sed '1,/^__BIBLIOTECA__$/d' "$AQUI/${0##*/}" | base64 -d > "$LIB" 2>> "$LOG"
chmod 755 "$LIB" 2>/dev/null
SOMA=$(sha256sum "$LIB" | cut -d' ' -f1)
[ "$SOMA" = "@SHA256@" ] || falha "biblioteca gravada com defeito ($SOMA)"
echo "biblioteca: ok" >> "$LOG"

# 4. Abre o jogo com o adaptador.
MARCA="$ADAPT/.inicio"
echo inicio > "$MARCA"
export RAC_VK_LIBRARY="$LIB"
export RAC_VK_DIRECT=0
export RAC_VK_ZERO_COPY=0
export RAC_VK_LIST_EXT=1
echo "abrindo o jogo..." >> "$LOG"
sync
bash "$ORIGINAL" 2>> "$LOG"
STATUS=$?

# 5. Junta os logs desta abertura.
echo "=== status final: $STATUS ===" >> "$LOG"
find "$JOGO/.runs" -type f -newer "$MARCA" -size -2000k 2>/dev/null | while read -r f; do
  case "$f" in
    *app.stderr|*gxm-fatal.txt|*supervisor.json)
      echo "=== $f ===" >> "$LOG"
      head -c 300000 "$f" >> "$LOG"
      echo >> "$LOG"
      ;;
  esac
done
echo "=== kernel ===" >> "$LOG"
dmesg 2>/dev/null | tail -n 40 >> "$LOG"
rm -f "$MARCA"
sync
exit "$STATUS"
__BIBLIOTECA__
