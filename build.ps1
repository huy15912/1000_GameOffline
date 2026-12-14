$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    $compiler = (Get-Command g++.exe).Source
    $windres = Join-Path (Split-Path $compiler) 'windres.exe'
    New-Item -ItemType Directory -Path 'build', 'games\Neon Breaker' -Force | Out-Null
    $flags = @('-std=c++20','-O2','-Wall','-Wextra','-static','-s','-municode','-mwindows')
    $libs = @('-ld2d1','-ldwrite','-lole32','-luuid','-lshell32','-ldwmapi')
    & $windres src/pixeldeck.rc -O coff -o build/launcher.o
    if ($LASTEXITCODE) { throw 'Resource PixelDeck' }
    & $windres src/neon.rc -O coff -o build/neon.o
    if ($LASTEXITCODE) { throw 'Resource Neon Breaker' }
    & $compiler @flags src/neon_breaker.cpp build/neon.o @libs -lwinmm -o build/NeonBreaker.exe
    if ($LASTEXITCODE) { throw 'Build Neon Breaker' }
    & $compiler @flags src/main.cpp build/launcher.o @libs -lcomdlg32 -lwindowscodecs -lnormaliz -o build/PixelDeck.exe
    if ($LASTEXITCODE) { throw 'Build PixelDeck' }
    $targets = @('PixelDeck.exe','games\Neon Breaker\Neon Breaker.exe')
    foreach ($target in $targets) {
        if (Test-Path -LiteralPath $target) {
            $handle = [System.IO.File]::Open((Resolve-Path -LiteralPath $target).Path, 'Open', 'ReadWrite', 'None')
            $handle.Dispose()
        }
    }
    Copy-Item -LiteralPath build/NeonBreaker.exe -Destination $targets[1] -Force
    Copy-Item -LiteralPath build/PixelDeck.exe -Destination $targets[0] -Force
    Write-Host 'PixelDeck + Neon Breaker OK'
} finally {
    Pop-Location
}
