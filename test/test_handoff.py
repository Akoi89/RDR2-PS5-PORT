#!/usr/bin/env python3
"""The launcher's side of the payload: settings put into its file before it is sent, starting the
game once the launcher has closed, and the report the launcher shows."""
import json
import os
import shutil
import socket
import struct
import subprocess
import sys
import tempfile
import threading
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import fake_rdr2 as rs  # noqa: E402
import run_tests_combined as t  # noqa: E402

AMERICAN = os.environ.get("RDR2_TITLE") == "CUSA03041"  # run_all.sh runs this for both copies
rs.PORT = 47973 + AMERICAN
MARK = b"RDR2PS5PORT/one\0"
NO_GAME, RDR2 = t.NO_GAME, t.RDR2
TITLE = RDR2[1]


def filled(exe, tell=0, play=0, launcher=b"", settings=b""):
    """The payload as the launcher sends it."""
    data = bytearray(open(exe, "rb").read())
    assert data.count(MARK) == 1, data.count(MARK)
    at = data.index(MARK) + 16
    block = struct.pack("<HH12s8000s", tell, play, launcher, settings)
    data[at:at + len(block)] = block
    out = exe + "-filled"
    with open(out, "wb") as f:
        f.write(data)
    os.chmod(out, 0o755)
    subprocess.run(["codesign", "-f", "-s", "-", out], check=True, capture_output=True)
    return out


def report(exe):
    """What `tell` sends back."""
    srv = socket.socket()
    srv.bind(("127.0.0.1", 0))
    srv.listen(1)
    srv.settimeout(20)
    got = []

    def take():
        c, _ = srv.accept()
        while chunk := c.recv(65536):
            got.append(chunk)
    th = threading.Thread(target=take)
    th.start()
    p = subprocess.run([filled(exe, tell=srv.getsockname()[1])], capture_output=True, text=True, timeout=30)
    th.join()
    srv.close()
    return p, b"".join(got).split(b"\0")


def write(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(data)


def png(w, h, colour):
    """A PNG file; colour(x, y) -> 3 bytes."""
    rows = b"".join(b"\0" + b"".join(colour(x, y) for x in range(w)) for y in range(h))

    def part(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    return (b"\x89PNG\r\n\x1a\n" + part(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) +
            part(b"IDAT", zlib.compress(rows)) + part(b"IEND", b""))


def artwork_checks(tmp, exe, ini):
    """The launcher in the game's artwork: made before the report goes out. After tile_checks."""
    ours, app = os.path.join(tmp, "launcher"), os.path.join(tmp, "app", "PPSA91899")
    art, meta = os.path.join(tmp, "pictures", TITLE), os.path.join(tmp, "pictures", "PPSA91899")
    shown = [os.path.join(d, f) for d, names in ((os.path.join(ours, "sce_sys"), ("icon0.png", "pic0.dds", "pic1.dds")),
                                                 (os.path.join(app, "sce_sys"), ("icon0.png", "pic0.dds", "pic1.dds")),
                                                 (app, ("icon0.png",)), (meta, ("icon0.png", "pic0.dds"))) for f in names]
    made = [os.path.join(ours, "assets", f) for f in ("game1.pic", "game1.png")]
    for path in shown:
        write(path, b"painted")
    write(os.path.join(ours, "assets/game/label"), bytes(i // 96 % 2 * 255 for i in range(512 * 96)))
    read = lambda path: open(path, "rb").read()  # noqa: E731
    left = lambda: [f for d, _, files in os.walk(tmp) for f in files if f.endswith(".part")]  # noqa: E731

    t.scenario("the artwork: a copy without the two pictures")
    p, got = report(exe)
    t.check("the launcher stays as it is", p.returncode == 0 and got[0] == TITLE.encode() and not any(map(os.path.exists, made)) and
            read(shown[0]) == b"painted" and not left(), p.stdout)

    plain = lambda x, y: bytes((200, 10, 20)) if (x // 9 + y // 9) % 2 else bytes((190, 20, 10))  # noqa: E731
    write(os.path.join(art, "pic0.png"), png(960, 540, plain))
    write(os.path.join(art, "pic1.png"), png(960, 540, lambda x, y: b"\xff\xff\xff" if 60 < x < 400 and 120 < y < 250 else plain(x, y)))
    open(ini, "w").write("fps=30\ntile=0\n")
    t.scenario("the artwork: turned off")
    report(exe)
    t.check("nothing made", not any(map(os.path.exists, made)) and read(shown[0]) == b"painted")

    open(ini, "w").write("fps=30\n")
    t.scenario("the artwork")
    p, got = report(exe)
    data = read(made[0])
    size = struct.unpack("<4i", data[4:20])
    t.check("behind the launcher, with the name", data[:4] == b"PIC1" and size[:3] == (1920, 1080, 660) and
            len(data) == 20 + 1920 * 1080 * 3 + size[2] * size[3] * 4 and size[3] in range(245, 262), size)
    icon = read(made[1])
    t.check("on every copy of its tile", icon[:4] == b"\x89PNG" and
            all(read(f) == (icon if f.endswith("png") else b"pic0.dds" * 9) for f in shown), [len(read(f)) for f in shown])
    t.check("nothing half written, nothing where there was nothing", not left() and not os.path.exists(os.path.join(meta, "pic1.dds")))
    t.check("not a word", p.returncode == 0 and "TOAST" not in p.stdout, p.stdout)

    t.scenario("the artwork: once is enough, and a new launcher gets it back")
    before = [os.stat(f).st_mtime_ns for f in made + shown[1:]]
    write(shown[0], b"painted")
    report(exe)
    t.check("only what changed is written", [os.stat(f).st_mtime_ns for f in made + shown[1:]] == before and read(shown[0]) == icon)


def tile_checks(tmp, exe, ini):
    """The game's own PS5 tile, made when the launcher asks for its report."""
    ours, tile = os.path.join(tmp, "launcher"), os.path.join(tmp, "homebrew", "PPSA91898")
    art = os.path.join(tmp, "pictures", TITLE)
    game = os.path.join(HERE, "..", "launcher", "game")
    parts = {"eboot.bin": os.urandom(200000), "sce_module/libc.prx": os.urandom(65536),
             "assets/rdr2-ps5-port.elf": b"payload one",
             "assets/game/start": open(os.path.join(game, "start"), "rb").read(),
             "assets/game/param.json": open(os.path.join(game, "param.json"), "rb").read()}
    for name, data in parts.items():
        write(os.path.join(ours, name), data)
    os.makedirs(os.path.dirname(tile), exist_ok=True)
    con = t.Console(tmp, [NO_GAME, RDR2])  # puts the installed game back
    con.close()

    def there():
        return {os.path.relpath(os.path.join(d, f), tile): open(os.path.join(d, f), "rb").read()
                for d, _, files in os.walk(tile) for f in files}

    t.scenario("the game's tile: the launcher's folder isn't known")
    p, got = report(exe)
    t.check("no tile, the report is as ever", p.returncode == 0 and got[0] == TITLE.encode() and not there(), got[:2])

    write(os.path.join(tmp, "app", "PPSA91899", "mount.lnk"), ours.encode())
    t.scenario("the game's tile: no picture yet")
    p, _ = report(exe)
    t.check("it says so and there's no title", "couldn't be made" in p.stdout and "sce_sys/param.json" not in there(), p.stdout)

    for name in ("icon0.png", "pic0.dds", "snd0.at9"):
        write(os.path.join(art, name), name.encode() * 9)
    open(ini, "w").write("fps=30\ntile=0\n")
    t.scenario("the game's tile: turned off")
    p, _ = report(exe)
    t.check("none", "sce_sys/param.json" not in there() and "TOAST" not in p.stdout, p.stdout)

    open(ini, "w").write("fps=30\n")
    t.scenario("the game's tile")
    p, _ = report(exe)
    want = {"eboot.bin": parts["eboot.bin"], "sce_module/libc.prx": parts["sce_module/libc.prx"],
            "assets/rdr2-ps5-port.elf": b"payload one", "assets/start": parts["assets/game/start"],
            "sce_sys/param.json": parts["assets/game/param.json"], "sce_sys/icon0.png": b"icon0.png" * 9,
            "sce_sys/pic0.dds": b"pic0.dds" * 9, "sce_sys/pic1.dds": b"pic0.dds" * 9, "sce_sys/snd0.at9": b"snd0.at9" * 9}
    t.check("the launcher's program with the game's pictures, and nothing half written", there() == want, sorted(there()))
    t.check("it says so once", "PS5 tile of its own" in p.stdout, p.stdout)
    t.check("every user can read it", all(os.stat(os.path.join(d, f)).st_mode & 0o777 == 0o777
                                          for d, _, files in os.walk(tile) for f in files))
    data = json.loads(want["sce_sys/param.json"])
    t.check("a PS5 title with the game's name", data["titleId"] == "PPSA91898" and data["contentId"][7:16] == "PPSA91898" and
            data["localizedParameters"]["en-US"]["titleName"] == "Red Dead Redemption 2", data)

    t.scenario("the game's tile: a newer launcher, and a picture of your own")
    write(os.path.join(ours, "assets/rdr2-ps5-port.elf"), b"payload two")
    write(os.path.join(tile, "sce_sys/icon0.png"), b"mine")
    p, _ = report(exe)
    want["assets/rdr2-ps5-port.elf"], want["sce_sys/icon0.png"] = b"payload two", b"mine"
    t.check("the program follows, the picture stays, not a word", there() == want and "TOAST" not in p.stdout, p.stdout)


def main():
    tmp = tempfile.mkdtemp(prefix="rdr2-handoff-")
    exe = t.build(tmp, lock=47963 + 2 * AMERICAN)
    out = os.path.join(tmp, "out")
    ini = os.path.join(out, "settings.ini")

    t.scenario("the report before anything is there")
    p, got = report(exe)
    t.check("exit 0", p.returncode == 0, p.returncode)
    t.check("no game, no settings, no log", got == [b"", b"", b"", b"", b""], got)
    t.check("no word on the screen", "TOAST" not in p.stdout, p.stdout)

    t.scenario("PLAY: new settings, the launcher closes, the game starts")
    con = t.Console(tmp, [NO_GAME, RDR2])
    con.fg_seq, con.launcher_looks = [NO_GAME], 4
    want = "fps=60\ncheckerboard=0\nrender_scale=0\ngraphics=stock\n"
    rc, toasts, log = t.run(filled(exe, play=1, launcher=b"PPSA99132", settings=want.encode()), tmp, con)
    t.check("exit 0", rc == 0, rc)
    t.check("the settings are saved as they were sent", open(ini).read() == want)
    t.check("nothing left half written", not os.path.exists(ini + ".new"))
    t.check("used in this start", "settings: 60 fps, checkerboard off" in log, log)
    t.check("the game is started once, after the launcher", con.started_titles == [(TITLE, 0)], con.started_titles)
    t.check("60 fps on, in a game that is new to it", t.has(toasts, "60") and not t.has(toasts, "already open"), toasts)
    t.check("not asked to start it by hand", not t.has(toasts, "Start Red Dead"), toasts)

    t.scenario("the report afterwards")
    p, got = report(exe)
    t.check("game, version, settings, log", got[:3] == [TITLE.encode(), b"01.32", want.encode()] and
            got[3].decode() == log and got[4:] == [b""], got[:3])
    t.check("the log is still that of the game", open(os.path.join(out, "port.log")).read() == log)

    t.scenario("settings only")
    con = t.Console(tmp, [NO_GAME, RDR2])
    rc, toasts, log = t.run(filled(exe, settings=b"fps=30\ngraphics=ultra\n"), tmp, con, keep=True, settings=None)
    t.check("exit 0", rc == 0, rc)
    t.check("taken", "30 fps" in log and "graphics ultra" in log, log)
    t.check("the game isn't started for you", not con.started_titles and t.has(toasts, "Start Red Dead"), toasts)

    t.scenario("PLAY with the game already running")
    con = t.Console(tmp, [RDR2])
    rc, toasts, _ = t.run(filled(exe, play=1), tmp, con)
    t.check("isn't started again, and it says why the picture stays", not con.started_titles and
            t.has(toasts, "already open"), toasts)

    t.scenario("PLAY without the game")
    shutil.rmtree(os.path.join(tmp, "appmeta"))
    con = t.Console(tmp, [NO_GAME])
    con.fg_seq = [NO_GAME, RDR2]
    rc, toasts, _ = t.run(filled(exe, play=1), tmp, con)
    t.check("says so, starts nothing", not con.started_titles and t.has(toasts, "isn't installed"), toasts)

    tile_checks(tmp, exe, ini)
    artwork_checks(tmp, exe, ini)
    shutil.rmtree(tmp, ignore_errors=True)
    print(f"\n{sum(t.results)}/{len(t.results)} checks passed")
    return 0 if all(t.results) else 1


if __name__ == "__main__":
    sys.exit(main())
