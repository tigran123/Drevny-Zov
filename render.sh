#!/usr/bin/env bash
set -euo pipefail
# Usage ./render.sh input.flac [output.mp4] [width] [render threads] [start seconds] [end seconds]
# ZOV_FPS sets the frame rate, 60 unless given. The renderer reads it as well.
audio=$(realpath -- "${1:?Provide the original Master 2 FLAC}")
out=$(realpath -m -- "${2:-Drevny-zov.mp4}")
width=${3:-1920}
threads=${4:-6}
start=${5:-0}
end=${6:-352}
fps=${ZOV_FPS:-60}
export ZOV_FPS="$fps"
cd -- "$(dirname -- "$0")"
[[ -f "$audio" && -s music.dat ]] || { echo "Missing input or music.dat" >&2; exit 1; }
[[ ! -e "$out" ]] || { echo "Output already exists" >&2; exit 1; }
for n in "$width" "$threads" "$start" "$end" "$fps"; do
  [[ "$n" =~ ^(0|[1-9][0-9]*)$ ]] || { echo "Use whole numbers in decimal" >&2; exit 1; }
done
((width >= 320 && width%32 == 0 && threads >= 1 && end > start && end <= 352 && fps >= 1 && fps <= 240)) || exit 2
height=$((width*9/16))
if [[ $(ffprobe -v error -select_streams a:0 -show_entries stream=sample_rate,channels,duration -of csv=p=0 "$audio") != "48000,2,352.000000" ]]; then
  echo "Expected a 352 s stereo master at 48 kHz" >&2
  exit 3
fi
expected=83e2379150ebb12152ccbbd5df014937fb5dab594514b86f0e66eacd49bbab80
if [[ $(sha256sum < "$audio" | cut -d ' ' -f 1) != "$expected" ]]; then
  echo "Different file hash. Check that the audio matches Master 2." >&2
fi
tmpdir=$(mktemp -d)
trap 'rm -f -- "$tmpdir/film"; rmdir -- "$tmpdir"' EXIT
g++ -std=c++17 -O3 -ffast-math -march=native -fopenmp -funroll-loops film.cpp -o "$tmpdir/film"
"$tmpdir/film" "$width" "$((start*fps))" "$((end*fps))" "$threads" |
 ffmpeg -v warning -nostdin -n -f rawvideo -pix_fmt rgb24 -s "${width}x${height}" -framerate "$fps" -i pipe:0 \
 -ss "$start" -t "$((end-start))" -i "$audio" -map 0:v -map 1:a:0 \
 -vf "scale=out_color_matrix=bt709:out_range=tv,format=yuv420p" \
 -color_primaries bt709 -color_trc bt709 -colorspace bt709 \
 -c:v libx264 -threads:v 4 -crf 15.5 -preset fast -g "$((2*fps))" -bf 2 \
 -c:a aac -b:a 320k -ar 48000 -movflags +faststart -metadata title="Древний зов" "$out"
frames=$(ffprobe -v error -select_streams v -show_entries stream=nb_frames -of csv=p=0 "$out")
[[ "$frames" -eq "$(((end-start)*fps))" ]] || { echo "Check output frame count" >&2; exit 4; }
