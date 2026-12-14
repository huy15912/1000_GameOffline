param([switch]$Test, [switch]$RefreshArt, [switch]$Stage)
$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
    $compiler = (Get-Command g++.exe).Source
    $windres = Join-Path (Split-Path $compiler) 'windres.exe'
    $dest = 'games\Gemvale'
    New-Item -ItemType Directory -Path 'build', $dest -Force | Out-Null
    $flags = @('-std=c++20','-O2','-Wall','-Wextra','-static','-s','-DUNICODE','-D_UNICODE')
    $libs = @('-ld2d1','-ldwrite','-lole32','-luuid','-lshell32','-ldwmapi','-lxaudio2_9','-lwindowscodecs')
    if ($Test) {
        & $compiler @flags tests/gemvale.cpp -o build/gemvale_test.exe
        if ($LASTEXITCODE) { throw 'Build tests' }
        & .\build\gemvale_test.exe
        if ($LASTEXITCODE) { throw 'Game tests' }
        & $compiler @flags tests/gemvale_balance.cpp -o build/gemvale_balance.exe
        if ($LASTEXITCODE) { throw 'Build balance test' }
        & .\build\gemvale_balance.exe 300
        if ($LASTEXITCODE) { throw 'Balance test' }
        & $compiler @flags tests/gemvale_sound.cpp @libs -o build/gemvale_sound.exe
        if ($LASTEXITCODE) { throw 'Build sound tests' }
        & .\build\gemvale_sound.exe
        if ($LASTEXITCODE) { throw 'Sound tests' }
        & $compiler @flags tests/gemvale_scenery.cpp -o build/gemvale_scenery.exe
        if ($LASTEXITCODE) { throw 'Build scenery tests' }
        & .\build\gemvale_scenery.exe
        if ($LASTEXITCODE) { throw 'Scenery tests' }
    }
    $png=[IO.File]::ReadAllBytes("$PSScriptRoot\src\gemvale\diamond.png")
    $writer=[IO.BinaryWriter]::new([IO.File]::Create("$PSScriptRoot\src\gemvale\gem.ico"))
    try {
        $writer.Write([byte[]](0,0,1,0,1,0,32,32,0,0,1,0,32,0))
        $writer.Write([int]$png.Length)
        $writer.Write([int]22)
        $writer.Write($png)
    } finally { $writer.Dispose() }
    & $windres src/gemvale/game.rc -O coff -o build/gemvale.o
    if ($LASTEXITCODE) { throw 'Gemvale resources' }
    if ($RefreshArt -or !(Test-Path "$dest\Gemvale.png")) {
        & $compiler @flags tools/gemvale_cover.cpp build/gemvale.o @libs -o build/gemvale_cover.exe
        if ($LASTEXITCODE) { throw 'Build cover' }
        & .\build\gemvale_cover.exe
        if ($LASTEXITCODE) { throw 'Image validation' }
        Copy-Item build/gemvale-cover.png "$dest\Gemvale.png" -Force
    }
    if ($Stage) { return }
    & $compiler @flags -municode -mwindows src/gemvale.cpp build/gemvale.o @libs -o build/Gemvale.exe
    if ($LASTEXITCODE) { throw 'Build Gemvale' }
    Copy-Item build/Gemvale.exe,src/gemvale/LICENSE.txt -Destination $dest -Force
    Write-Output "$dest\Gemvale.exe"
} finally { Pop-Location }
