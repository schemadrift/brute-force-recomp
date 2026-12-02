"""Watchdog for tools\\hdmovies.py (Nov 28, 2026): every 5 minutes, if the conversion is not running and movies are left, it is started
again (it resumes from the last finished frame). Gives up after 10 restarts, so a movie that keeps failing cannot loop for ever. Ends when
every queued movie has its .mp4. Notes go to loader\\hdmovies\\hdmovies_log.txt.

  python tools\\hdwatch.py
"""
import os, subprocess, sys, time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hdmovies as h


def queued():
    return [os.path.splitext(x)[0] for x in os.listdir(h.GAME)
            if x.lower().endswith(".bik") and os.path.splitext(x)[0].lower() not in h.SKIP]


def left():
    return [n for n in queued() if not os.path.exists(os.path.join(h.OUT, n + ".mp4"))]


def running():
    out = subprocess.run(["powershell", "-NoProfile", "-Command",
                          "Get-CimInstance Win32_Process -Filter \"Name='python.exe'\" | Select-Object -ExpandProperty CommandLine"],
                         stdout=subprocess.PIPE, stderr=subprocess.DEVNULL).stdout.decode("utf-8", "replace")
    return "hdmovies.py" in out


def main():
    restarts = 0
    h.log("watchdog: started, %d movie(s) left" % len(left()))
    while left():
        if not running():
            if restarts >= 10:
                h.log("watchdog: 10 restarts used, giving up (%d left)" % len(left()))
                return
            restarts += 1
            h.log("watchdog: conversion not running, restart %d (%d left)" % (restarts, len(left())))
            subprocess.Popen([sys.executable, "-I", os.path.join(h.ROOT, "tools", "hdmovies.py")], cwd=h.ROOT,
                             creationflags=0x08000000)   # CREATE_NO_WINDOW
        time.sleep(300)
    h.log("watchdog: all movies done")


if __name__ == "__main__":
    main()
