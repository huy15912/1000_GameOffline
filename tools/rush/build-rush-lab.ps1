param([switch]$Test)
$ErrorActionPreference='Stop'
Push-Location (Join-Path $PSScriptRoot '..\..')
try {
    $cc=(Get-Command g++.exe).Source
    $res=Join-Path (Split-Path $cc) 'windres.exe'
    if(!(Test-Path -LiteralPath 'build/rush.ico')){& "$PSScriptRoot\build-rush.ps1" -ArtOnly}
    & $res src/rush/game.rc -O coff -o build/contact-lab.o
    if($LASTEXITCODE){throw 'Icon'}
    $exe='build/Puck Rush Lab.exe'
    & $cc -std=c++20 -O2 -Wall -Wextra -static -s -DUNICODE -D_UNICODE -municode -mwindows tools/rush_lab.cpp build/contact-lab.o -ld2d1 -ldwrite -lole32 -luuid -lshell32 -ldwmapi -lxaudio2_9 -o $exe
    if($LASTEXITCODE){throw 'Build Contact Lab'}
    if($Test){
        & $cc -std=c++20 -O2 -Wall -Wextra -static tests/rush_lab.cpp -o build/rush-frames-test.exe
        if($LASTEXITCODE){throw 'Build i-frame test'}
        & .\build\rush-frames-test.exe
        if($LASTEXITCODE){throw 'i-frame test'}
        $p=Start-Process -FilePath $exe -ArgumentList '--test' -Wait -PassThru -WindowStyle Hidden
        if($p.ExitCode){throw "Lab test $($p.ExitCode)"}
        Write-Output "Contact Lab OK"
    }
    $dest='games\Puck Rush\Lab'
    New-Item -ItemType Directory -Path $dest -Force | Out-Null
    Copy-Item -LiteralPath $exe -Destination $dest -Force
    Write-Output "$dest\Puck Rush Lab.exe"
} finally {Pop-Location}
