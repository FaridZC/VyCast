#!/usr/bin/env bash
# Run from the repository root in an MSYS2 UCRT64 shell (see windows.yml).
set -euo pipefail
commit=0555e0e3a8e910443940a5be53c42fcaa813341c
out="$PWD/deps/airplay"
mkdir -p "$out/bin" "$out/lib/gstreamer-1.0" "$out/libexec/gstreamer-1.0" deps/ux
curl -fLsS --retry 3 "https://codeload.github.com/FDH2/UxPlay/tar.gz/$commit" -o "$out/UxPlay-source.tar.gz"
tar xzf "$out/UxPlay-source.tar.gz" --strip-components=1 -C deps/ux
cp deps/ux/LICENSE "$out/UxPlay-LICENSE.txt"
cmake -S deps/ux -B deps/ux/build -G Ninja -DCMAKE_BUILD_TYPE=Release -DUSE_MDNS=ON \
    -DNO_MARCH_NATIVE=ON -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
    -DCMAKE_C_FLAGS="-march=x86-64 -mtune=generic" -DCMAKE_CXX_FLAGS="-march=x86-64 -mtune=generic"
# Reject CPU-specific instructions from the build host in portable releases.
commands=deps/ux/build/compile_commands.json
test -s "$commands"
grep -q -- '-march=x86-64' "$commands"
if grep -Eq -- '-m(arch|tune|cpu)=native' "$commands"; then
    echo "UxPlay must target generic x64" >&2
    exit 1
fi
echo "UxPlay portable x64 flags verified"
cmake --build deps/ux/build --parallel 4
cp deps/ux/build/uxplay.exe "$out/bin/"
cp /ucrt64/bin/gst-inspect-1.0.exe "$out/bin/"
cp /ucrt64/libexec/gstreamer-1.0/gst-plugin-scanner.exe "$out/libexec/gstreamer-1.0/"
for plugin in coreelements app videoparsersbad audioparsers isomp4 libav videoconvertscale \
              audioconvert audioresample volume typefindfunctions playback autodetect \
              wasapi wasapi2 directsound d3d11 d3d12 videofilter level; do
    for file in /ucrt64/lib/gstreamer-1.0/{lib,}gst"$plugin".dll; do
        if test -f "$file"; then cp "$file" "$out/lib/gstreamer-1.0/"; fi
    done
done
# Follow imports of the executable, scanner, and dynamically loaded plugins.
# Never bundle DLLs from Windows or the runner's other development kits.
declare -A seen
queue=("$out"/bin/*.exe "$out"/libexec/*/*.exe "$out"/lib/*/*.dll)
for ((i=0; i<${#queue[@]}; i++)); do
    file="${queue[i]}"
    while read -r name; do
        if [[ -n "${seen[${name,,}]:-}" ]]; then continue; fi
        seen[${name,,}]=1
        if test -f "/ucrt64/bin/$name"; then
            cp "/ucrt64/bin/$name" "$out/bin/"
            queue+=("/ucrt64/bin/$name")
        fi
    done < <(objdump -p "$file" | awk '/DLL Name:/ {print $3}' | tr -d '\r')
done
cp -r /ucrt64/share/licenses "$out/licenses"
pacman -Q | grep ^mingw-w64-ucrt > "$out/versions.txt"
echo "AirPlay runtime ready"
