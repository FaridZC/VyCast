# Package independent runtimes so Qt and the two receivers don't share DLLs.
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$version = '5.1'
$archive = "scrcpy-win64-v$version"
Invoke-WebRequest "https://github.com/Genymobile/scrcpy/releases/download/v$version/$archive.zip" -OutFile deps/scrcpy.zip
if ((Get-FileHash deps/scrcpy.zip).Hash -ne 'c605b06a5875f54dcceecc499dcee0eca0e3102ecfacf738660c12dbcbdc78d4') {
    throw 'scrcpy SHA-256 mismatch'
}
Expand-Archive deps/scrcpy.zip -DestinationPath deps -Force
New-Item -ItemType Directory -Force dist/android, dist/airplay | Out-Null
Copy-Item "deps/$archive/*" dist/android -Recurse -Force
if (!(Test-Path dist/android/scrcpy-server)) { throw 'Missing scrcpy-server' }
Invoke-WebRequest "https://raw.githubusercontent.com/Genymobile/scrcpy/v$version/LICENSE" -OutFile dist/android/LICENSE.txt
Copy-Item deps/airplay/* dist/airplay -Recurse -Force
# Check the packaged DLLs in isolation, without Qt or MSYS2 on PATH.
$oldPath = $env:PATH
try {
    $env:PATH = "$PWD\dist\airplay\bin;$env:SystemRoot\System32;$env:SystemRoot"
    ./dist/android/adb.exe version
    ./dist/android/scrcpy.exe --version
    ./dist/airplay/bin/uxplay.exe -h
    $env:GST_PLUGIN_SYSTEM_PATH_1_0 = (Resolve-Path dist/airplay/lib/gstreamer-1.0).Path
    $env:GST_REGISTRY = "$PWD\deps\test-registry.bin"
    $env:GST_REGISTRY_FORK = 'no'
    foreach ($plugin in 'appsrc','avdec_h264','avdec_aac','avdec_alac','h264parse','aacparse','mp4mux','audioconvert','audioresample','volume','videoconvert','d3d11','wasapi','playback','autodetect','videoscale') {
        ./dist/airplay/bin/gst-inspect-1.0.exe $plugin > $null
    }
} finally {
    $env:PATH = $oldPath
}
