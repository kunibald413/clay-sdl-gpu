#!/usr/bin/env bash
set -e

SCRIPT="bin_to_header.py"
COMPILED_DIR="compiled"
OUT="../src/clay_sdl_gpu_shaders.h"

cat << 'EOF' > "$OUT"
#ifndef CLAY_SHADERS_H
#define CLAY_SHADERS_H

EOF

for filepath in "$COMPILED_DIR"/*.dxil "$COMPILED_DIR"/*.msl "$COMPILED_DIR"/*.spv; do
    [ -e "$filepath" ] || continue

    filename=$(basename "$filepath")
    
    var_name="${filename//./_}"

    python "$SCRIPT" "$filepath" "$var_name" "${filename}.tmp.h"
    cat "${filename}.tmp.h" >> "$OUT"
    echo "" >> "$OUT"
    rm "${filename}.tmp.h"
done

echo "#endif /* CLAY_SHADERS_H */" >> "$OUT"

echo "Done! All shaders from $COMPILED_DIR combined into $OUT"
