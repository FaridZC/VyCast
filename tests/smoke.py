"""Exercise the real Qt executable, receiver, video conversion and packet copy."""
import json
import os
from pathlib import Path
import socket
import subprocess
import sys
import tempfile
import time

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")
exe = Path(sys.argv[1]).resolve()


def packets(path, kind):
    raw = subprocess.check_output([
        "ffprobe", "-v", "error", "-select_streams", kind, "-show_packets",
        "-show_entries", "packet=data_hash,pts_time", "-show_data_hash", "sha256",
        "-of", "json", path,
    ])
    entries = json.loads(raw)["packets"]
    assert entries
    return [(i["data_hash"], i["pts_time"]) for i in entries]


def verify(name, live=False):
    out = root / (name + ".mkv")
    png = out.with_suffix(".png")
    args = [exe, "--smoke", "--listen" if live else source, out, png]
    with subprocess.Popen(args) as process:
        try:
            if live:
                for attempt in range(60):
                    try:
                        client = socket.create_connection(("127.0.0.1", 47832), 1)
                        break
                    except OSError:
                        if process.poll() is not None or attempt == 59:
                            raise
                        time.sleep(0.1)
                with client:
                    client.sendall(source.read_bytes())
            assert process.wait(timeout=15) == 0, process.returncode
        finally:
            if process.poll() is None:
                process.kill()
    assert png.read_bytes().startswith(b"\x89PNG\r\n\x1a\n")
    assert png.read_bytes()[16:24] == bytes.fromhex("0000078000000438")  # 1920 x 1080
    assert len(packets(out, "v")) == 120
    for kind in ("v", "a"):
        expected = packets(source, kind)
        actual = packets(out, kind)
        # AAC priming packets before the first video keyframe may be omitted.
        assert len(actual) >= len(expected) - (1 if kind == "a" else 0)
        tail = expected[-len(actual):]
        assert [p[0] for p in actual] == [p[0] for p in tail]
        for original, copied in zip(tail, actual):
            assert abs(float(original[1]) - float(copied[1])) < 0.025
        print(name, kind, len(actual), "packets OK")


with tempfile.TemporaryDirectory() as work:
    root = Path(work)
    source = root / "test.mkv"
    subprocess.run([
        "ffmpeg", "-v", "error", "-f", "lavfi", "-i", "testsrc2=s=1920x1080:r=60",
        "-f", "lavfi", "-i", "sine=sample_rate=48000", "-t", "2", "-c:v", "libx264",
        "-preset", "veryfast", "-g", "30", "-bf", "0", "-c:a", "aac", source,
    ], check=True)
    verify("vídeo local")
    verify("tcp", live=True)
    bad = root / "invalid.mkv"
    bad.write_bytes(b"not a video")
    assert subprocess.run([exe, "--smoke", bad, root / "bad.mkv", root / "bad.png"],
                          timeout=10).returncode == 3
    assert not (root / "bad.mkv").exists()
