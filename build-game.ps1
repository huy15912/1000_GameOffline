param(
    [Parameter(Mandatory)][string]$Name,
    [Parameter(Mandatory)][string]$Source,
    [ValidateSet('wWinMain','WinMain','main')][string]$Entry = 'wWinMain',
    [string]$Cover,
    [switch]$Replace
)
$ErrorActionPreference = 'Stop'
if ([string]::IsNullOrWhiteSpace($Name) -or $Name -ne $Name.Trim() -or
    $Name.EndsWith('.') -or $Name.IndexOfAny([IO.Path]::GetInvalidFileNameChars()) -ge 0 -or
    $Name -match '^(CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])(\.|$)') { throw 'Tên game không hợp lệ.' }
$sourceFile = Get-Item -LiteralPath $Source
if ($sourceFile.Extension -ne '.cpp' -or $sourceFile.PSIsContainer) { throw 'Cần mã nguồn .cpp.' }
if ($Cover) {
    $art = Get-Item -LiteralPath $Cover
    if ($art.Extension -notin '.jpg','.jpeg','.png' -or $art.PSIsContainer) { throw 'Cần ảnh PNG hoặc JPG.' }
}
$dest = Join-Path (Join-Path $PSScriptRoot 'games') $Name
$out = Join-Path $dest ($Name+'.exe')
if ((Test-Path -LiteralPath $dest) -and !$Replace) { throw 'Thư mục game đã tồn tại. Dùng -Replace nếu muốn cập nhật.' }
$compiler = (Get-Command g++.exe).Source
$flags = @('-std=c++20','-O2','-Wall','-Wextra','-static','-s','-I',(Join-Path $PSScriptRoot 'src'))
if ($Entry -eq 'wWinMain') { $flags += '-municode' }
if ($Entry -ne 'main') { $flags += '-mwindows' }
$libs = @('-ld2d1','-ldwrite','-lole32','-luuid','-lshell32','-ldwmapi','-lwinmm','-lcomdlg32','-lwindowscodecs','-lnormaliz')
# Chỉ đưa game vào thư viện sau khi biên dịch thành công.
$buildDir = Join-Path $PSScriptRoot 'build'
[IO.Directory]::CreateDirectory($buildDir) | Out-Null
$temp = Join-Path $buildDir 'game-new.exe'
& $compiler @flags $sourceFile.FullName @libs -o $temp
if ($LASTEXITCODE -ne 0) { throw 'Lỗi biên dịch. Game hiện có vẫn được giữ nguyên.' }
[IO.Directory]::CreateDirectory($dest) | Out-Null
Copy-Item -LiteralPath $temp -Destination $out -Force
if ($Cover) {
    $coverDest = Join-Path $dest ('cover'+$art.Extension)
    if ($art.FullName -ne $coverDest) { Copy-Item -LiteralPath $art.FullName -Destination $coverDest -Force }
}
Write-Output $out
