"""HD replacement movies (Nov 28, 2026).

Every Bink movie in the game is 640x480. This makes an upscaled copy of each one for the loader's viewer to show
instead (the game keeps playing its own movie underneath, for timing and sound):

  1. decode the video frames with ffmpeg (it reads Bink),
  2. upscale every frame 4x twice with Real-ESRGAN (tools\\realesrgan): realesrgan-x4plus (detail, but it sharpens the
     source's stair-stepped edges) and realesr-animevideov3 (smooth),
  3. average the two (the look the user picked: half the jaggies, some texture kept), scale to 1920x1440 (4:3),
  4. encode H.264 (NVENC) to loader\\hdmovies\\<name>.mp4 - no audio, the game plays the original's.

Movies that already have an .mp4 are skipped, so it can be stopped and run again. Work files go to tools\\hdwork\\<name>
and are deleted once a movie is done. The output is made from the user's own game files: it is never committed or
put in the download (see .gitignore).

  python tools\\hdmovies.py            all movies
  python tools\\hdmovies.py M05_CS1    only the named ones
"""
import os, shutil, subprocess, sys, time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GAME = os.path.join(os.path.dirname(ROOT), "Brute Force (USA) (En,Fr,De,Es,It).xiso", "data", "movies")
ESR = os.path.join(ROOT, "tools", "realesrgan")
WORK = os.path.join(ROOT, "tools", "hdwork")
OUT = os.path.join(ROOT, "loader", "hdmovies")
LOG = os.path.join(OUT, "hdmovies_log.txt")


def log(msg):
    line = time.strftime("%Y-%m-%d %H:%M:%S ") + msg
    print(line, flush=True)
    with open(LOG, "a", encoding="utf-8") as f:
        f.write(line + "\n")


def run(cmd):
    r = subprocess.run(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    if r.returncode != 0:
        raise RuntimeError(" ".join(cmd[:3]) + " failed: " + r.stderr.decode("utf-8", "replace")[-400:])


def upscale(src, dst, model, extra):
    """Upscales the frames of src that dst does not have yet (a stopped run resumes where it was)."""
    os.makedirs(dst, exist_ok=True)
    have = os.listdir(dst)
    if have and len(have) < len(os.listdir(src)):   # resuming: the newest frame may be half-written by a stopped run
        os.remove(max((os.path.join(dst, x) for x in have), key=os.path.getmtime))
    todo = sorted(set(os.listdir(src)) - set(os.listdir(dst)))
    if not todo:
        return
    inp = src
    if len(todo) < len(os.listdir(src)):   # only the missing frames, through a folder of links
        inp = dst + "_todo"
        shutil.rmtree(inp, ignore_errors=True)
        os.makedirs(inp)
        for f in todo:
            try:
                os.link(os.path.join(src, f), os.path.join(inp, f))
            except OSError:
                shutil.copyfile(os.path.join(src, f), os.path.join(inp, f))
    run([os.path.join(ESR, "realesrgan-ncnn-vulkan.exe"), "-i", inp, "-o", dst, "-n", model, "-m",
         os.path.join(ESR, "models"), "-f", "png"] + extra)
    if inp != src:
        shutil.rmtree(inp, ignore_errors=True)


# Order (Nov 28, user): mission cutscenes and briefings first, then intros and endings. Skipped unless named: credits, the two publisher
# logos and the menu background (little gain in HD, ~6,400 frames).
SKIP = {"credits", "da_logo_final1", "mgs_logo_final", "menuback"}


def order(name):
    n = name.lower()
    if n.startswith("m") and "_cs" in n:
        return (0, n)
    if n.startswith("mb"):
        return (1, n)
    return (2, n)


def one(name):
    bik = os.path.join(GAME, name + ".bik")
    mp4 = os.path.join(OUT, name + ".mp4")
    if os.path.exists(mp4):
        log(name + ": already done")
        return
    w = os.path.join(WORK, name)
    inp, q, f = os.path.join(w, "in"), os.path.join(w, "q"), os.path.join(w, "f")
    t0 = time.time()
    if not (os.path.isdir(inp) and os.listdir(inp)):
        os.makedirs(inp, exist_ok=True)
        run(["ffmpeg", "-v", "error", "-y", "-i", bik, "-map", "0:v:0", "-fps_mode", "passthrough", os.path.join(inp, "%05d.png")])
    n = len(os.listdir(inp))
    log("%s: %d frames decoded" % (name, n))
    upscale(inp, q, "realesrgan-x4plus", [])
    log("%s: x4plus done (%.0f s so far)" % (name, time.time() - t0))
    upscale(inp, f, "realesr-animevideov3", ["-s", "4"])
    log("%s: animevideov3 done (%.0f s so far)" % (name, time.time() - t0))
    tmp = mp4 + ".part.mp4"
    run(["ffmpeg", "-v", "error", "-y", "-framerate", "30000/1001", "-i", os.path.join(q, "%05d.png"),
         "-framerate", "30000/1001", "-i", os.path.join(f, "%05d.png"),
         "-filter_complex", "[0]scale=1920:1440:flags=lanczos[a];[1]scale=1920:1440:flags=lanczos[b];[a][b]blend=all_mode=average,format=yuv420p",
         "-c:v", "h264_nvenc", "-preset", "p7", "-rc", "vbr", "-cq", "19", "-b:v", "0", "-g", "30", tmp])
    os.replace(tmp, mp4)
    shutil.rmtree(w, ignore_errors=True)
    log("%s: done, %d frames, %.1f MB, %.0f s" % (name, n, os.path.getsize(mp4) / 1e6, time.time() - t0))


def main():
    # Nov 30: Windows put the PC to sleep at 00:38 on Nov 29 and the run never came back. While this runs the system stays awake
    # (ES_CONTINUOUS | ES_SYSTEM_REQUIRED; the screen may still turn off); Windows drops the request when the process ends.
    try:
        import ctypes
        ctypes.windll.kernel32.SetThreadExecutionState(0x80000000 | 0x00000001)
    except Exception:
        pass
    os.makedirs(OUT, exist_ok=True)
    names = sys.argv[1:] or sorted((os.path.splitext(x)[0] for x in os.listdir(GAME)
                                    if x.lower().endswith(".bik") and os.path.splitext(x)[0].lower() not in SKIP), key=order)
    log("start: %d movie(s)" % len(names))
    for name in names:
        try:
            one(name)
        except Exception as e:
            log("%s: FAILED %s" % (name, e))
    log("finished")


if __name__ == "__main__":
    main()
