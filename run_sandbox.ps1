param(
    [switch]$Diag,
    [switch]$Rumble,
    [switch]$Rebuild
)

$ErrorActionPreference = "Stop"
$repo = Split-Path -Parent $MyInvocation.MyCommand.Path
$buildDir = Join-Path $repo "build"
$exe = Join-Path $buildDir "gamepad_3d_sandbox.exe"

function Get-ShortPath([string]$PathValue) {
    if (-not (Test-Path $PathValue)) { return $PathValue }
    $fso = New-Object -ComObject Scripting.FileSystemObject
    if (Test-Path $PathValue -PathType Container) {
        return $fso.GetFolder($PathValue).ShortPath
    }
    return $fso.GetFile($PathValue).ShortPath
}

if ($Rebuild -or -not (Test-Path $exe)) {
    if ($Rebuild -and (Test-Path $buildDir)) {
        Remove-Item -Recurse -Force $buildDir
    }
    $gxxCmd = Get-Command g++ -ErrorAction SilentlyContinue
    $cmakeArgs = @("-S", $repo, "-B", $buildDir, "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release")
    if ($gxxCmd) {
        # Short 8.3 GCC_EXEC_PREFIX avoids MinGW ld.exe failures on Windows usernames containing spaces.
        $mingwRoot = Split-Path (Split-Path $gxxCmd.Source -Parent) -Parent
        $shortRoot = (Get-ShortPath $mingwRoot) -replace '\\', '/'
        $env:GCC_EXEC_PREFIX = "$shortRoot/lib/gcc/"
        $cmakeArgs += "-DCMAKE_CXX_COMPILER=$($gxxCmd.Source -replace '\\', '/')"
    }
    cmake @cmakeArgs
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    cmake --build $buildDir
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

Push-Location $repo
try {
    $argsList = @()
    if ($Diag) { $argsList += "--diag" }
    if ($Rumble) { $argsList += "--rumble-test" }
    & $exe @argsList
    exit $LASTEXITCODE
} finally {
    Pop-Location
}
