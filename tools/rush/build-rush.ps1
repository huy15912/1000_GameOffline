param([switch]$Test,[switch]$Stage,[switch]$ArtOnly)
$ErrorActionPreference='Stop'
Push-Location (Join-Path $PSScriptRoot '..\..')
try {
    $compiler=(Get-Command g++.exe).Source
    $windres=Join-Path (Split-Path $compiler) 'windres.exe'
    $flags=@('-std=c++20','-O2','-Wall','-Wextra','-static','-s','-DUNICODE','-D_UNICODE')
    $libs=@('-ld2d1','-ldwrite','-lole32','-luuid','-lshell32','-ldwmapi','-lwindowscodecs','-lxaudio2_9','-lws2_32','-lbcrypt','-liphlpapi')
    New-Item -ItemType Directory -Path 'build' -Force | Out-Null
    if($Test){
        foreach($name in @('rush','rush_lan','rush_flow')){
            & $compiler @flags -DPUCK_RUSH_TEST_PORT=39441 "tests/$name.cpp" @libs -o "build/$name-test.exe"
            if($LASTEXITCODE){throw "Build $name test"}
            & ".\build\$name-test.exe"
            if($LASTEXITCODE){throw "Test $name"}
        }
    }
    & $compiler @flags tools/rush_art.cpp @libs -o build/rush_art.exe
    if($LASTEXITCODE){throw 'Build art'}
    & .\build\rush_art.exe
    if($LASTEXITCODE){throw 'Render art'}
    & $windres src/rush/game.rc -O coff -o build/rush.o
    if($LASTEXITCODE){throw 'Icon'}
    if($ArtOnly){return}
    & $compiler @flags -municode -mwindows src/puck_rush.cpp build/rush.o @libs -o build/PuckRush.exe
    if($LASTEXITCODE){throw 'Build Puck Rush'}
    if(!$Stage){
        $dest='games\Puck Rush'
        New-Item -ItemType Directory -Path $dest -Force | Out-Null
        Copy-Item build/PuckRush.exe "$dest\Puck Rush.exe" -Force
        Copy-Item build/rush-cover.png "$dest\Puck Rush.png" -Force
        Write-Output "$dest\Puck Rush.exe"
    }
} finally {Pop-Location}
