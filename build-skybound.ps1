param([switch]$Test,[switch]$ArtOnly,[switch]$Stage)
$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
    $compiler=(Get-Command g++.exe).Source
    $windres=Join-Path (Split-Path $compiler) 'windres.exe'
    $flags=@('-std=c++20','-O2','-Wall','-Wextra','-static','-s','-DUNICODE','-D_UNICODE')
    $libs=@('-ld2d1','-ldwrite','-lole32','-luuid','-lshell32','-ldwmapi','-lwindowscodecs')
    New-Item -ItemType Directory -Path 'build' -Force | Out-Null
    if($Test){
        & $compiler @flags tests/skybound.cpp -o build/skybound_test.exe
        if($LASTEXITCODE){throw 'Build tests'}
        & .\build\skybound_test.exe
        if($LASTEXITCODE){throw 'Flight tests'}
        & $compiler @flags tests/skybound_sound.cpp @libs -lxaudio2_9 -o build/skybound_sound_test.exe
        if($LASTEXITCODE){throw 'Build sound tests'}
        & .\build\skybound_sound_test.exe
        if($LASTEXITCODE){throw 'Sound tests'}
    }
    & $compiler @flags tools/skybound_art.cpp @libs -o build/skybound_art.exe
    if($LASTEXITCODE){throw 'Build art'}
    & .\build\skybound_art.exe
    if($LASTEXITCODE){throw 'Render art'}
    if($ArtOnly){return}
    & $windres src/skybound/game.rc -O coff -o build/skybound.o
    if($LASTEXITCODE){throw 'Icon'}
    & $compiler @flags -municode -mwindows src/skybound.cpp build/skybound.o @libs -lxaudio2_9 -o build/Skybound.exe
    if($LASTEXITCODE){throw 'Build Skybound'}
    if(!$Stage){
        $dest='games\Skybound'
        New-Item -ItemType Directory -Path $dest -Force | Out-Null
        Copy-Item build/Skybound.exe -Destination $dest -Force
        Copy-Item build/skybound-cover.png -Destination "$dest\Skybound.png" -Force
        Write-Output "$dest\Skybound.exe"
    }
} finally {Pop-Location}
