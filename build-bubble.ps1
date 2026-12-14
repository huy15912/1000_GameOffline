param([switch]$RefreshArt, [switch]$Test, [switch]$Benchmark, [switch]$TestOutput)
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    $compiler = (Get-Command g++.exe).Source
    $windres = Join-Path (Split-Path $compiler) 'windres.exe'
    $dest = 'games\Neon Bubble Pop'
    New-Item -ItemType Directory -Path 'build', $dest -Force | Out-Null
    $flags = @('-std=c++20','-O2','-Wall','-Wextra','-static','-s','-DUNICODE','-D_UNICODE')
    $libs = @('-ld2d1','-ldwrite','-lole32','-luuid','-lshell32','-ldwmapi','-lxaudio2_9')
    if ($Test) {
        & $compiler @flags tests/bubble_test.cpp -o build/bubble_test.exe
        if ($LASTEXITCODE) { throw 'Build tests' }
        & .\build\bubble_test.exe
        if ($LASTEXITCODE) { throw 'Bubble tests' }
        & $compiler @flags tests/bubble_sound.cpp -o build/bubble_sound.exe -lxaudio2_9 -lole32
        if ($LASTEXITCODE) { throw 'Build audio test' }
        & .\build\bubble_sound.exe
        if ($LASTEXITCODE) { throw 'Bubble audio test' }
    }
    if ($TestOutput) {
        & $compiler @flags -I src tests/bubble_output.cpp -lmmdevapi -lole32 -luuid -lxaudio2_9 -o build/bubble_output.exe
        if ($LASTEXITCODE) { throw 'Build output test' }
        & .\build\bubble_output.exe
        if ($LASTEXITCODE) { throw 'Windows output test' }
    }
    $cover = Join-Path $dest 'Neon Bubble Pop.png'
    if ($RefreshArt -or !(Test-Path src/bubble.ico) -or !(Test-Path $cover)) {
        & $compiler @flags tools/bubble_cover.cpp -lole32 -luuid -lwindowscodecs -o build/bubble_cover.exe
        if ($LASTEXITCODE) { throw 'Build artwork' }
        & .\build\bubble_cover.exe
        if ($LASTEXITCODE) { throw 'Generate artwork' }
        try {
            Copy-Item -LiteralPath build/bubble-cover.png -Destination $cover -Force
        } catch [System.IO.IOException] {
            Write-Warning "Close PixelDeck to refresh the cover. New artwork is in build/bubble-cover.png"
        }
    }
    & $windres src/bubble.rc -O coff -o build/bubble.o
    if ($LASTEXITCODE) { throw 'Bubble icon' }
    & $compiler @flags -municode -mwindows src/neon_bubble_pop.cpp build/bubble.o @libs -o build/NeonBubblePop.exe
    if ($LASTEXITCODE) { throw 'Build Neon Bubble Pop' }
    Copy-Item -LiteralPath build/NeonBubblePop.exe -Destination "$dest\Neon Bubble Pop.exe" -Force
    Write-Output "$dest\Neon Bubble Pop.exe"
    if ($Benchmark) {
        & $compiler @flags tests/bubble_bench.cpp @libs -o build/bubble_bench.exe
        if ($LASTEXITCODE) { throw 'Build benchmark' }
        $oldLocal = $env:LOCALAPPDATA
        try {
            $env:LOCALAPPDATA = (Resolve-Path build).Path
            foreach ($rate in 120,144) {
                Write-Output "FPS cap $rate"
                & .\build\bubble_bench.exe $rate
                if ($LASTEXITCODE) { throw 'Benchmark' }
            }
        } finally { $env:LOCALAPPDATA = $oldLocal }
    }
} finally { Pop-Location }
