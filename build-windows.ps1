# Run in PowerShell 7. Qt, ffmpeg (with libx264), ffprobe and Python must be on PATH.
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force deps, dist | Out-Null
$bundle = 'ffmpeg-master-latest-win64-lgpl-shared'
if (!(Test-Path "deps/$bundle/lib/avcodec.lib")) {
    Invoke-WebRequest "https://github.com/BtbN/FFmpeg-Builds/releases/download/latest/$bundle.zip" -OutFile deps/ffmpeg.zip
    Expand-Archive deps/ffmpeg.zip -DestinationPath deps -Force
}
$sdk = (Resolve-Path "deps/$bundle").Path
rustc --edition=2021 --test core/lib.rs -o deps/core-tests.exe
./deps/core-tests.exe
cmake -S . -B build -A x64 "-DFFMPEG_ROOT=$sdk" "-DCMAKE_PREFIX_PATH=$(qmake -query QT_INSTALL_PREFIX)"
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
Copy-Item build/Release/VyCast.exe dist/
windeployqt --release --compiler-runtime --no-translations dist/VyCast.exe
foreach ($library in 'avcodec','avformat','avutil','swscale','swresample') {
    Copy-Item "$sdk/bin/$library-*.dll" dist/
}
Copy-Item "$sdk/LICENSE*" dist/
Copy-Item README.md, THIRD_PARTY.md, CHANGELOG.md dist/
# Carry the x64 runtime when building outside a Visual Studio developer shell.
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (Test-Path $vswhere) {
    $vs = & $vswhere -latest -products '*' -property installationPath
    $crt = Get-Item "$vs/VC/Redist/MSVC/*/x64/Microsoft.VC*.CRT" | Sort-Object FullName | Select-Object -Last 1
    if ($crt) { Copy-Item "$($crt.FullName)/*.dll" dist/ -Force }
}
ffmpeg -loglevel error -y -f lavfi -i testsrc=size=1920x1080:rate=60 -f lavfi -i sine=frequency=440:sample_rate=48000 -t 30 -c:v libx264 -pix_fmt yuv420p -preset veryfast -bf 0 -g 30 -c:a aac dist/demo.mkv
$demo = ffprobe -v error -select_streams v:0 -show_entries stream=width,height,r_frame_rate -of csv=p=0 dist/demo.mkv
if ($demo -ne "1920,1080,60/1") { throw "Unexpected demo format $demo" }
python tests/smoke.py dist/VyCast.exe
$test = Start-Process dist/VyCast.exe -ArgumentList "--check-stage" -Wait -PassThru
if ($test.ExitCode -ne 0) { throw "Window embedding failed ($($test.ExitCode))" }
./tools/mobile.ps1
