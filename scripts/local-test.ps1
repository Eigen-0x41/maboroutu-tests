<#
.SYNOPSIS
ローカルのライブラリを対象に、テストを構成・ビルド・実行する。

.DESCRIPTION
次の cmake コマンドを実行するだけのスクリプトである。
  cmake -S <tests> -B <build> -G <generator> -DCMAKE_BUILD_TYPE=<type> `
        -DMABOROUTU_SOURCE_DIR=<maboroutu> ...
  cmake --build <build> --config <type>
  ctest --test-dir <build> -C <type> --output-on-failure

.PARAMETER Library
テスト対象のライブラリ (maboroutu) のリポジトリのパス。

.PARAMETER Appkit
maboroutu-appkit のリポジトリのパス。省略時は appkit のテストを無効にする。

.PARAMETER GoogleTest
GoogleTest のソースのパス。省略時は GitHub から取得する。

.PARAMETER BuildDir
ビルドディレクトリ。既定は <tests>/build/local-<BuildType>。

.PARAMETER BuildType
CMAKE_BUILD_TYPE。既定は Debug。

.PARAMETER Generator
CMake ジェネレータ。既定は Ninja。

.PARAMETER Compiler
C++ コンパイラ (CMAKE_CXX_COMPILER)。名前またはパス。省略時は CMake の既定。

.PARAMETER CMakeArgs
構成 (configure) の cmake にそのまま渡す引数。

.EXAMPLE
scripts/local-test.ps1 ../maboroutu

.EXAMPLE
scripts/local-test.ps1 ../maboroutu -Appkit ../maboroutu-appkit -BuildType Release

.EXAMPLE
scripts/local-test.ps1 ../maboroutu -Compiler clang++

.EXAMPLE
scripts/local-test.ps1 ../maboroutu -CMakeArgs '-DMABOROUTU_ENABLE_EXTENSION=OFF'
#>
[CmdletBinding()]
param(
   [Parameter(Mandatory = $true, Position = 0)]
   [string]$Library,
   [string]$Appkit = '',
   [string]$GoogleTest = '',
   [string]$BuildDir = '',
   [string]$BuildType = 'Debug',
   [string]$Generator = 'Ninja',
   [string]$Compiler = '',
   [string[]]$CMakeArgs = @()
)

$ErrorActionPreference = 'Stop'

function Resolve-Dir([string]$Path) {
   if (-not (Test-Path -LiteralPath $Path -PathType Container)) {
      throw "directory not found: $Path"
   }
   return (Resolve-Path -LiteralPath $Path).Path
}

function Invoke-Native([string]$Command, [string[]]$Arguments) {
   & $Command @Arguments
   if ($LASTEXITCODE -ne 0) {
      throw "$Command failed with exit code $LASTEXITCODE"
   }
}

$testsDir = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
$libraryDir = Resolve-Dir $Library
if ($BuildDir -eq '') {
   $BuildDir = Join-Path $testsDir "build/local-$BuildType"
}

$configure = @(
   '-S', $testsDir,
   '-B', $BuildDir,
   '-G', $Generator,
   "-DCMAKE_BUILD_TYPE=$BuildType",
   "-DMABOROUTU_SOURCE_DIR=$libraryDir"
)
if ($Compiler -ne '') {
   $configure += "-DCMAKE_CXX_COMPILER=$Compiler"
}
if ($Appkit -ne '') {
   $configure += '-DMABOROUTU_ENABLE_APPKIT_TESTS=ON'
   $configure += "-DMABOROUTU_APPKIT_SOURCE_DIR=$(Resolve-Dir $Appkit)"
} else {
   $configure += '-DMABOROUTU_ENABLE_APPKIT_TESTS=OFF'
}
if ($GoogleTest -ne '') {
   $configure += "-DMABOROUTU_GOOGLETEST_SOURCE_DIR=$(Resolve-Dir $GoogleTest)"
}
$configure += $CMakeArgs

Invoke-Native 'cmake' $configure
Invoke-Native 'cmake' @('--build', $BuildDir, '--config', $BuildType)
Invoke-Native 'ctest' @(
   '--test-dir', $BuildDir, '-C', $BuildType, '--output-on-failure')
