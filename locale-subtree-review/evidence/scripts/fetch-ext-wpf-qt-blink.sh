#!/bin/bash
# usage: fetch.sh <framework> <repo-key> <path> [<path> ...]
# repo-key: wpf | winui | qtbase | qtdecl | chromium | maui | gtk
set -u
EXT=/tmp/claude-1000/-home-jae-dali-dali-ui/e81b46d3-027e-4059-be29-ceb9c0d56e29/scratchpad/ext
fw="$1"; key="$2"; shift 2
case "$key" in
  wpf)      base='https://raw.githubusercontent.com/dotnet/wpf/4d8df4924e8be3d2279e022346649e8f862166ab' ;;
  winui)    base='https://raw.githubusercontent.com/microsoft/microsoft-ui-xaml/f8f09309fdb93447446a4da146d0ee984d03ca23' ;;
  qtbase)   base='https://raw.githubusercontent.com/qt/qtbase/32c4977ea4e778a92509f4c60e310ec2cd33eb37' ;;
  qtdecl)   base='https://raw.githubusercontent.com/qt/qtdeclarative/86e891fb229a546766aa81c60672e814d1473078' ;;
  chromium) base='https://raw.githubusercontent.com/chromium/chromium/e6b006c848a9624091335811191aa716aa94cfd1' ;;
  maui)     base='https://raw.githubusercontent.com/dotnet/maui/370d60a8ec59e09d45fac7893d155bfc0687cb79' ;;
  gtk)      base='https://gitlab.gnome.org/GNOME/gtk/-/raw/462faf1f709f8b4381409f763ea9ffd432080ef2' ;;
  *) echo "bad key"; exit 1 ;;
esac
for p in "$@"; do
  out="$EXT/$fw/$p"
  mkdir -p "$(dirname "$out")"
  code=$(curl -sS -L -o "$out" -w '%{http_code}' "$base/$p")
  if [ "$code" != "200" ]; then
    echo "FAIL $code $p"; rm -f "$out"
  else
    echo "OK $(wc -l < "$out") lines  $fw/$p"
  fi
done
