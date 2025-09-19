#!/usr/bin/env bash
set -euo pipefail

# Make a 32x32x9 horizontal strip PNG for finn using sips & ImageMagick if available
# Prefer ImageMagick (magick/convert), fallback to sips composition

OUT="assets/finn.png"
mkdir -p assets

have_magick=0
if command -v magick >/dev/null 2>&1; then
  have_magick=1
elif command -v convert >/dev/null 2>&1; then
  have_magick=2
fi

make_frame() {
  local idx=$1 tmp=$2
  local w=32 h=32
  if (( have_magick > 0 )); then
    # Base gray head + white chest (tuxedo) + pink ears
    ${have_magick==1?magick:convert} -size ${w}x${h} canvas:none \
      -fill "#808890" -draw 'rectangle 6,6 26,24' \
      -fill "#ffffff" -draw 'rectangle 12,18 20,24' \
      -fill "#ffc0cb" -draw 'polygon 8,6 12,2 12,6' -draw 'polygon 24,6 20,2 20,6' \
      -fill black -draw 'rectangle 10,12 14,16' -draw 'rectangle 18,12 22,16' \
      -fill black -draw 'rectangle 14,20 18,22' \
      PNG32:${tmp}/f_${idx}.png
  else
    # sips-only crude square
    local frame=${tmp}/f_${idx}.png
    sips -s format png --resampleWidth 32 --resampleHeight 32 /System/Library/CoreServices/CoreTypes.bundle/Contents/Resources/ToolbarAdvanced.icns --out "$frame" >/dev/null 2>&1 || true
  fi
}

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

for i in {0..8}; do
  make_frame "$i" "$work"
  # add tiny offset for run frames
  if (( i>=2 && i<8 )) && (( have_magick > 0 )); then
    local dx=$(( (i%2)*2 - 1 ))
    if (( have_magick==1 )); then magick; else convert; fi "$work/f_${i}.png" -roll +${dx}+0 "$work/f_${i}.png"
  fi
  # jump frame ears up
  if (( i==8 )) && (( have_magick > 0 )); then
    if (( have_magick==1 )); then magick; else convert; fi "$work/f_${i}.png" -fill "#ffc0cb" -draw 'polygon 8,5 12,1 12,5' -draw 'polygon 24,5 20,1 20,5' "$work/f_${i}.png"
  fi

done

# Stitch horizontally
if (( have_magick > 0 )); then
  if (( have_magick==1 )); then
    magick +append "$work"/f_*.png "$OUT"
  else
    convert +append "$work"/f_*.png "$OUT"
  fi
else
  # Fallback: create blank and composite with sips is hard; just copy first
  cp "$work/f_0.png" "$OUT"
fi

echo "Created $OUT"
