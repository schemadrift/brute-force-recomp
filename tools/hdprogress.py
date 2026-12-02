"""Progress bar for tools\\hdmovies.py (Nov 28, 2026): reads the files on disk every few seconds and redraws.

  python tools\\hdprogress.py

Overall progress counts every queued movie's frames; a frame's work is ~86% the x4plus pass and ~14% the animevideov3 pass
(their speeds), so the bar moves evenly. The time left comes from the speed measured while this runs. Ctrl+C to quit.
"""
import os, struct, sys, time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hdmovies as h

W_Q, W_F = 0.86, 0.14


def frames(name):
    with open(os.path.join(h.GAME, name + ".bik"), "rb") as f:
        return struct.unpack("<I", f.read(12)[8:12])[0]


def count(d):
    try:
        return len([x for x in os.listdir(d) if x.endswith(".png")])
    except OSError:
        return 0


def bar(frac, width=40):
    n = int(frac * width + 0.5)
    return "[" + "#" * n + "-" * (width - n) + "]"


def hms(s):
    s = int(s)
    return "%dh %02dm" % (s // 3600, s // 60 % 60) if s >= 3600 else "%dm %02ds" % (s // 60, s % 60)


def main():
    names = sorted((os.path.splitext(x)[0] for x in os.listdir(h.GAME)
                    if x.lower().endswith(".bik") and os.path.splitext(x)[0].lower() not in h.SKIP), key=h.order)
    total = {n: frames(n) for n in names}
    all_frames = sum(total.values())
    hist = []
    while True:
        done, cur_t, cur_txt = 0.0, 0, ""
        finished = 0
        for n in names:
            if os.path.exists(os.path.join(h.OUT, n + ".mp4")):
                done += total[n]
                finished += 1
                continue
            w = os.path.join(h.WORK, n)
            if not os.path.isdir(w):
                continue
            q, f = count(os.path.join(w, "q")), count(os.path.join(w, "f"))
            part = q * W_Q + f * W_F
            done += part
            mt = max((os.path.getmtime(os.path.join(w, s)) for s in ("in", "q", "f", "q_todo", "f_todo") if os.path.isdir(os.path.join(w, s))), default=0)
            if mt > cur_t:   # the movie being worked on = the work folder that changed last (a stopped run can leave others)
                cur_t = mt
                step = "decoding" if not q and not f else "detail model" if q < total[n] else "smooth model" if f < total[n] else "encoding"
                cur_txt = "%s: %s %d/%d frames (%d%%)" % (n, step, q if q < total[n] else f, total[n], part * 100 / total[n])
        now = time.time()
        hist.append((now, done))
        hist = [x for x in hist if now - x[0] < 600]   # speed over the last 10 minutes
        rate = (hist[-1][1] - hist[0][1]) / (hist[-1][0] - hist[0][0]) if len(hist) > 1 and hist[-1][0] > hist[0][0] else 0
        left = (all_frames - done) / rate if rate > 0 else 0
        frac = done / all_frames if all_frames else 1
        os.system("cls" if os.name == "nt" else "clear")
        print("HD movies  %s %5.1f%%" % (bar(frac), frac * 100))
        print("           %d of %d movies done, %d of %d frames" % (finished, len(names), done, all_frames))
        print("now:       " + (cur_txt or ("all done" if finished == len(names) else "waiting")))
        print("speed:     " + ("%.2f s per frame" % (1 / rate) if rate > 0 else "measuring..."))
        print("time left: " + (hms(left) if rate > 0 else "measuring... (needs a minute)"))
        print("\n(Ctrl+C to close this window; the conversion keeps running)")
        if finished == len(names):
            break
        time.sleep(5)


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
