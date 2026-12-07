#!/bin/bash
# usage: fetch.sh <dest_root> <url_prefix> <raw|b64> path...
dest=$1; prefix=$2; mode=$3; shift 3
for p in "$@"; do
  out="$dest/$p"; mkdir -p "$(dirname "$out")"
  if [ "$mode" = b64 ]; then
    if curl -sSfL --retry 3 --max-time 180 "$prefix/$p?format=TEXT" -o "$out.b64"; then base64 -d < "$out.b64" > "$out"; rm -f "$out.b64"; else echo "FAIL $p"; rm -f "$out.b64" "$out"; continue; fi
  else
    if ! curl -sSfL --retry 3 --max-time 180 "$prefix/$p" -o "$out"; then echo "FAIL $p"; rm -f "$out"; continue; fi
  fi
  printf '%7d %s\n' "$(wc -l < "$out")" "$p"
done
