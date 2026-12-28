#!/bin/sh
# Makes MSXgl build this project on macOS and Linux.
#
#   sh scripts/setup-msxgl.sh /path/to/MSXgl       (or: make setup)
#
# macOS: MSXgl ships no Mac tools, so this uses Homebrew's SDCC.
# Linux: MSXgl's own SDCC is used.
# Both:  MSXhex is compiled from MSXgl's source. The Linux copy that MSXgl
#        includes is older than its build script and leaves data files out.
#
# The result is a `node` wrapper in ~/.msxgl-tools. MSXgl is not modified.
set -eu

MSXGL="$(cd "${1:?usage: sh setup-msxgl.sh /path/to/MSXgl}" && pwd)"
OUT="${MSXGL_TOOLS_DIR:-$HOME/.msxgl-tools}"

need() {
  command -v "$1" >/dev/null 2>&1 || { echo "Missing $1. $2" >&2; exit 1; }
}
if [ "$(uname -s)" = Darwin ]; then
  need c++ "Run: xcode-select --install"
  need node "Run: brew install node"
else
  PATH="$MSXGL/tools/sdcc/bin:$PATH"
  need c++ "Install g++ with your package manager."
  need node "Install Node.js."
fi
need sdcc "Run: brew install sdcc"
need sdasz80 "It should come with SDCC."
[ -f "$MSXGL/engine/script/js/build.js" ] || { echo "$MSXGL is not an MSXgl folder." >&2; exit 1; }

# The folder that holds lib/z80, which MSXgl passes to the linker.
SDCC_BIN="$(dirname "$(command -v sdcc)")"
SDCC_HOME=""
for dir in "$SDCC_BIN/../share/sdcc" "$(brew --prefix sdcc 2>/dev/null)/share/sdcc" "$SDCC_BIN/.."; do
  [ -d "$dir/lib/z80" ] && { SDCC_HOME="$(cd "$dir" && pwd)"; break; }
done
[ -n "$SDCC_HOME" ] || { echo "Cannot find SDCC's lib/z80 near $SDCC_BIN." >&2; exit 1; }

mkdir -p "$OUT"
c++ -std=c++17 -O2 -I"$MSXGL/tools/MSXtk/src" -o "$OUT/MSXhex" "$MSXGL/tools/MSXtk/src/MSXhex.cpp"

# MSXgl's config files assign these globals, so they are made read-only first.
cat > "$OUT/pins.cjs" <<'JS'
const { SDCC_BIN, SDCC_HOME, MSXHEX } = require('./paths.json')
const pins = {
  SDCCPath: `${SDCC_HOME}/`,
  Compiler: `${SDCC_BIN}/sdcc`,
  Assembler: `${SDCC_BIN}/sdasz80`,
  Linker: `${SDCC_BIN}/sdcc`,
  MakeLib: `${SDCC_BIN}/sdar`,
  Hex2Bin: MSXHEX
}
for (const [name, value] of Object.entries(pins)) {
  Object.defineProperty(globalThis, name, { get: () => value, set: () => {}, enumerable: true })
}
JS
SDCC_BIN="$SDCC_BIN" SDCC_HOME="$SDCC_HOME" MSXHEX="$OUT/MSXhex" OUT="$OUT" node -e '
const { SDCC_BIN, SDCC_HOME, MSXHEX, OUT } = process.env
require("fs").writeFileSync(OUT + "/paths.json", JSON.stringify({ SDCC_BIN, SDCC_HOME, MSXHEX }, null, 2))'

cat > "$OUT/node" <<WRAP
#!/bin/sh
exec "$(command -v node)" --require "$OUT/pins.cjs" "\$@"
WRAP
chmod +x "$OUT/node"

echo "SDCC:   $(sdcc --version | head -n 1)"
echo "Ready. In MSXDEVStudio, set Toolchain Settings > Node override to:"
echo "  $OUT/node"
