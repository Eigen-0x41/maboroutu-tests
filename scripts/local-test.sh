#!/bin/sh
# ローカルのライブラリを対象に、テストを構成・ビルド・実行する。
#
# 使い方:
#   scripts/local-test.sh [options] <maboroutu> [-- <cmake configure args>...]
#
#   <maboroutu>   テスト対象のライブラリ (maboroutu) のリポジトリのパス
#   -a <path>     maboroutu-appkit のリポジトリのパス
#                 (省略時は appkit のテストを無効にする)
#   -g <path>     GoogleTest のソースのパス
#                 (省略時は GitHub から取得する)
#   -b <dir>      ビルドディレクトリ (既定: <tests>/build/local-<type>)
#   -t <type>     CMAKE_BUILD_TYPE (既定: Debug)
#   -G <name>     CMake ジェネレータ (既定: Ninja)
#   -c <path>     C++ コンパイラ (CMAKE_CXX_COMPILER。名前またはパス。
#                 省略時は CMake の既定)
#   -h            このヘルプを表示する
#
#   `--` 以降は、構成 (configure) の cmake にそのまま渡す。
#   例: -- -DCMAKE_CXX_COMPILER=clang++ -DMABOROUTU_ENABLE_EXTENSION=OFF
#
# このスクリプトは、次の cmake コマンドを実行するだけである。
#   cmake -S <tests> -B <build> -G <generator> -DCMAKE_BUILD_TYPE=<type> \
#         -DMABOROUTU_SOURCE_DIR=<maboroutu> ...
#   cmake --build <build> --config <type>
#   ctest --test-dir <build> -C <type> --output-on-failure
set -eu

usage() {
   sed -n '2,/^set -eu$/p' "$0" | sed '$d' | sed 's/^# \{0,1\}//'
}

abs_dir() {
   if [ ! -d "$1" ]; then
      echo "error: directory not found: $1" >&2
      exit 2
   fi
   (cd "$1" && pwd)
}

appkit=""
googletest=""
build_dir=""
build_type="Debug"
generator="Ninja"
compiler=""

while getopts "a:g:b:t:G:c:h" opt; do
   case "$opt" in
      a) appkit="$OPTARG" ;;
      g) googletest="$OPTARG" ;;
      b) build_dir="$OPTARG" ;;
      t) build_type="$OPTARG" ;;
      G) generator="$OPTARG" ;;
      c) compiler="$OPTARG" ;;
      h) usage; exit 0 ;;
      *) usage >&2; exit 2 ;;
   esac
done
shift $((OPTIND - 1))

if [ "$#" -lt 1 ]; then
   usage >&2
   exit 2
fi
library="$1"
shift
if [ "$#" -gt 0 ]; then
   if [ "$1" != "--" ]; then
      echo "error: unexpected argument: $1 (extra cmake args go after --)" >&2
      exit 2
   fi
   shift
fi

tests_dir=$(cd "$(dirname "$0")/.." && pwd)
library=$(abs_dir "$library")
if [ -z "$build_dir" ]; then
   build_dir="$tests_dir/build/local-$build_type"
fi

# 位置引数を cmake の引数列として組み立てる(空白を含むパスも扱うため)。
# `--` 以降の引数は、後勝ちで上書きできるよう最後に置く。
extra_count=$#
set -- "$@" -S "$tests_dir" -B "$build_dir" -G "$generator" \
   "-DCMAKE_BUILD_TYPE=$build_type" \
   "-DMABOROUTU_SOURCE_DIR=$library"
if [ -n "$compiler" ]; then
   set -- "$@" "-DCMAKE_CXX_COMPILER=$compiler"
fi
if [ -n "$appkit" ]; then
   set -- "$@" "-DMABOROUTU_ENABLE_APPKIT_TESTS=ON" \
      "-DMABOROUTU_APPKIT_SOURCE_DIR=$(abs_dir "$appkit")"
else
   set -- "$@" "-DMABOROUTU_ENABLE_APPKIT_TESTS=OFF"
fi
if [ -n "$googletest" ]; then
   set -- "$@" "-DMABOROUTU_GOOGLETEST_SOURCE_DIR=$(abs_dir "$googletest")"
fi
i=0
while [ "$i" -lt "$extra_count" ]; do
   set -- "$@" "$1"
   shift
   i=$((i + 1))
done

cmake "$@"
cmake --build "$build_dir" --config "$build_type"
ctest --test-dir "$build_dir" -C "$build_type" --output-on-failure
