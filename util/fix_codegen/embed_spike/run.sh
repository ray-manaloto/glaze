#!/usr/bin/env bash
# Reruns the #embed / define_aggregate / define_enum / module spike on both compilers.
# Usage: ./run.sh [all|features|define|enum|cxexc|tfor|digest|scan|module|cmodule]
#   scan, module and cmodule take minutes and several GB of RAM
set -u
cd "$(dirname "$0")"
GCC=${GCC:-g++-16}
CLANG=${CLANG:-$HOME/.local/share/p2996/562409c7942690d59ea470762515f88f24b16e23-160a5a16bc16/bin/clang++}
XML=${XML:-$HOME/dev/github/FIXTradingCommunity/orchestrations/FIX Standard/OrchestraFIXLatest.xml}
OUT=${OUT:-build}; mkdir -p "$OUT"
GF=(-std=c++26 -freflection)
CF=(-std=c++26 -freflection -fexpansion-statements -stdlib=libc++)
GLIM=(-fconstexpr-ops-limit=4294967296 -fconstexpr-loop-limit=2147483647)
CLIM=(-fconstexpr-steps=2147483647)
LLVM=${LLVM:-/opt/homebrew/opt/llvm/bin/clang++}
what=${1:-all}
t() { echo "== $1"; shift; /usr/bin/time -l "$@" 2>&1 | grep -E "error|real|maximum resident" | head -6; }
run() { "$1" && echo "  run: ok" || echo "  run: FAILED rc=$?"; }
needxml() { [ -f latest.xml ] || cp "$XML" latest.xml; }   # not committed: Apache-2.0 FIX data, 8.6 MB
case $what in all|define)
  t "gcc define"   "$GCC" "${GF[@]}" define.cpp -o "$OUT/g_define"; run "$OUT/g_define"
  t "clang define" "$CLANG" "${CF[@]}" define.cpp -o "$OUT/c_define"; run "$OUT/c_define";; esac
case $what in all|enum)
  t "clang enum (define_enum, p2996 extension)" "$CLANG" "${CF[@]}" enum.cpp -o "$OUT/c_enum"; run "$OUT/c_enum"
  t "gcc enum (expected to fail: no define_enum)" "$GCC" "${GF[@]}" enum.cpp -o "$OUT/g_enum";; esac
case $what in all|scan) needxml
  t "gcc scan"   "$GCC" "${GF[@]}" "${GLIM[@]}" scan.cpp -o "$OUT/g_scan"; run "$OUT/g_scan"
  t "clang scan" "$CLANG" "${CF[@]}" "${CLIM[@]}" scan.cpp -o "$OUT/c_scan"; run "$OUT/c_scan"
  t "clang scan, new constant interpreter" "$CLANG" "${CF[@]}" "${CLIM[@]}" -fexperimental-new-constant-interpreter -fsyntax-only scan.cpp;; esac
case $what in all|module) needxml
  t "gcc module (computed once)" "$GCC" "${GF[@]}" -fmodules "${GLIM[@]}" -c -x c++ dict.cppm -o "$OUT/dict.o"
  t "gcc importer" "$GCC" "${GF[@]}" -fmodules use.cpp "$OUT/dict.o" -o "$OUT/use"; run "$OUT/use";; esac
case $what in all|features)
  for m in gcc p2996 llvm; do case $m in
    gcc) "$GCC" "${GF[@]}" -dM -E macros.cpp | grep __cpp_ | sort > "$OUT/macros.gcc.txt";;
    p2996) "$CLANG" "${CF[@]}" -dM -E macros.cpp | grep __cpp_ | sort > "$OUT/macros.p2996.txt";;
    llvm) "$LLVM" -std=c++26 -stdlib=libc++ -dM -E macros.cpp | grep __cpp_ | sort > "$OUT/macros.llvm.txt";; esac; done
  echo "== feature macros written to $OUT/macros.{gcc,p2996,llvm}.txt"
  t "p2996 __has_feature" "$CLANG" "${CF[@]}" feat.cpp -o "$OUT/c_feat"; "$OUT/c_feat"
  t "llvm __has_feature" "$LLVM" -std=c++26 -stdlib=libc++ feat.cpp -o "$OUT/l_feat"; "$OUT/l_feat";; esac
case $what in all|cxexc)
  t "gcc constexpr exceptions" "$GCC" "${GF[@]}" cxexc.cpp -o "$OUT/g_cxexc"; run "$OUT/g_cxexc"
  t "gcc constexpr exceptions, bad input (expected diagnostic)" "$GCC" "${GF[@]}" -DBAD -fsyntax-only cxexc.cpp
  t "p2996 constexpr exceptions (expected to fail)" "$CLANG" "${CF[@]}" cxexc.cpp -o "$OUT/c_cxexc";; esac
case $what in all|tfor)
  t "gcc template for" "$GCC" "${GF[@]}" tfor.cpp -o "$OUT/g_tfor"; run "$OUT/g_tfor"
  t "p2996 template for" "$CLANG" "${CF[@]}" tfor.cpp -o "$OUT/c_tfor"; run "$OUT/c_tfor";; esac
case $what in all|digest) needxml
  python3 -I make_digest.py latest.xml digest.txt
  t "gcc digest scan" "$GCC" "${GF[@]}" "${GLIM[@]}" digest_scan.cpp -o "$OUT/g_digest"; run "$OUT/g_digest"
  t "p2996 digest scan" "$CLANG" "${CF[@]}" "${CLIM[@]}" digest_scan.cpp -o "$OUT/c_digest"; run "$OUT/c_digest";; esac
case $what in all|cmodule) needxml
  t "p2996 module (computed once)" "$CLANG" "${CF[@]}" "${CLIM[@]}" --precompile -x c++-module dict.cppm -o "$OUT/dict.pcm"
  t "p2996 importer" "$CLANG" "${CF[@]}" -fmodule-file=dict="$OUT/dict.pcm" use.cpp "$OUT/dict.pcm" -o "$OUT/c_use"; run "$OUT/c_use";; esac
