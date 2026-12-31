#!/usr/bin/env bash
set -euo pipefail
# Usage ./render.sh input.flac [output] [width] [render threads] [start seconds] [end seconds]
# ZOV_FPS sets the frame rate, 60 unless given. The renderer reads it as well.
# ZOV_FOR says what the file is for:
#   unset     a clip to look at. 8-bit H.264 at CRF 15.5 with AAC, in MP4.
#   youtube   the file to upload. 10-bit HEVC from 16-bit frames, with the
#             samples of the master as 24-bit PCM, in MOV. ZOV_CRF sets the
#             quality, 12 unless given.
#   telegram  a small file to send as a document. 8-bit H.264 High with AAC,
#             in MP4, for 1920 or 1280 wide. ZOV_CRF sets the quality and so
#             the size, 21 unless given.
audio=$(realpath -- "${1:?Provide the original Master 2 FLAC}")
kind=${ZOV_FOR:-clip}
case "$kind" in
  clip|telegram) name=Drevny-zov.mp4 ;;
  youtube) name=Drevny-zov.mov ;;
  *) echo "ZOV_FOR must be youtube or telegram, or unset" >&2; exit 1 ;;
esac
out=$(realpath -m -- "${2:-$name}")
width=${3:-1920}
threads=${4:-6}
start=${5:-0}
end=${6:-352}
fps=${ZOV_FPS:-60}
export ZOV_FPS="$fps"
case "$kind" in
  clip) crf=15.5 ;;
  youtube) crf=${ZOV_CRF:-12} ;;
  telegram) crf=${ZOV_CRF:-21} ;;
esac
cd -- "$(dirname -- "$0")"
[[ -f "$audio" && -s music.dat ]] || { echo "Missing input or music.dat" >&2; exit 1; }
[[ ! -e "$out" ]] || { echo "Output already exists" >&2; exit 1; }
for n in "$width" "$threads" "$start" "$end" "$fps"; do
  [[ "$n" =~ ^(0|[1-9][0-9]*)$ ]] || { echo "Use whole numbers in decimal" >&2; exit 1; }
done
[[ "$crf" =~ ^[0-9]+(\.[0-9]+)?$ ]] || { echo "ZOV_CRF must be a number" >&2; exit 1; }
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
tags=(-color_primaries bt709 -color_trc bt709 -colorspace bt709)
case "$kind" in
  clip)
    frames=rgb24
    video=(-vf "scale=out_color_matrix=bt709:out_range=tv,format=yuv420p" "${tags[@]}"
           -c:v libx264 -threads:v 4 -crf "$crf" -preset fast -g "$((2*fps))" -bf 2)
    sound=(-c:a aac -b:a 320k -ar 48000) ;;
  youtube)
    # The renderer leaves the 16-bit frames without noise. The conversion to 10
    # bits spreads its own rounding error, differently in every frame.
    frames=rgb48le
    export ZOV_BITS=16
    video=(-vf "zscale=matrix=709:range=limited:dither=error_diffusion,format=yuv420p10le" "${tags[@]}" -color_range tv
           -c:v libx265 -preset medium -crf "$crf" -tag:v hvc1 -g "$((2*fps))"
           -x265-params "log-level=warning:colorprim=bt709:transfer=bt709:colormatrix=bt709:range=limited")
    sound=(-c:a pcm_s24le) ;;
  telegram)
    # The level keeps the stream within what a phone's decoder must handle.
    frames=rgb24
    level=4.2
    ((width > 1280)) || level=3.2
    ((width <= 1920)) || level=5.2
    video=(-vf "scale=out_color_matrix=bt709:out_range=tv,format=yuv420p" "${tags[@]}"
           -c:v libx264 -threads:v 6 -crf "$crf" -preset slow -profile:v high -level:v "$level" -g "$((2*fps))")
    sound=(-c:a aac -b:a 320k -ar 48000) ;;
esac
tmpdir=$(mktemp -d)
trap 'rm -f -- "$tmpdir/film"; rmdir -- "$tmpdir"' EXIT
g++ -std=c++17 -O3 -ffast-math -march=native -fopenmp -funroll-loops film.cpp -o "$tmpdir/film"
"$tmpdir/film" "$width" "$((start*fps))" "$((end*fps))" "$threads" |
 ffmpeg -v warning -nostdin -n -f rawvideo -pix_fmt "$frames" -s "${width}x${height}" -framerate "$fps" -i pipe:0 \
 -ss "$start" -t "$((end-start))" -i "$audio" -map 0:v -map 1:a:0 \
 "${video[@]}" "${sound[@]}" -movflags +faststart -metadata title="Древний зов" "$out"
frames=$(ffprobe -v error -select_streams v -show_entries stream=nb_frames -of csv=p=0 "$out")
[[ "$frames" -eq "$(((end-start)*fps))" ]] || { echo "Check output frame count" >&2; exit 4; }
