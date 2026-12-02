# Brute Force PC port: install guide

This runs the original Xbox game **Brute Force** on a Windows PC. The download contains **no game files**. You need your
own copy of the game (the USA version) as a disc image (`.iso`), and this guide turns that into the folder the PC port runs.

What you need:

- Windows 10 or 11, 64-bit
- A graphics card with up-to-date drivers (any card from the last ~10 years: NVIDIA, AMD or Intel)
- Your own copy of **Brute Force (USA)** as an `.iso` file (a dump of your own disc)
- About 2 GB of free disk space

---

## Step 1: Get the programs

| Program | What it's for | Link |
|---|---|---|
| **xdvdfs** | Unpacks the Xbox `.iso` into a normal folder | <https://github.com/antangelo/xdvdfs/releases> |
| **7-Zip** (only if your `.iso` came inside a `.7z` or `.rar` file) | Opens the archive | <https://www.7-zip.org/download.html> |
| **The PC port** | The game launcher and installer | <https://github.com/zackattackly/brute-force-recomp/releases/tag/v0.99> |

1. **xdvdfs:** on the releases page, open the newest release, scroll down to **Assets**, and download the **Windows** `.zip`.
   Right-click the zip → **Extract All…** → **Extract**. You get a folder with `xdvdfs.exe` in it.
2. **7-Zip** (only if needed): download the **64-bit Windows x64** installer and run it.
3. **The PC port:** download **`BruteForceRecomp.zip`** from the release page (under **Assets**). Don't extract it yet.

---

## Step 2: Get the `.iso` ready

If your game is already a single `.iso` file, skip to Step 3.

If it is inside a `.7z`, `.rar` or `.zip` file: right-click it → **7-Zip** → **Extract Here** (or **Extract All…** for a
`.zip`). You should end up with one large file ending in `.iso` (several GB).

> **Tip:** put the `.iso` somewhere with a short path, for example `C:\Games\Brute Force.iso`. Paths are typed in Step 3.

---

## Step 3: Unpack the `.iso` into a game folder

This turns the disc image into a normal folder with the game's files.

1. Open the folder that has **`xdvdfs.exe`** in it.
2. Click the **address bar** at the top of the window, type **`powershell`** and press **Enter**. A blue/black PowerShell
   window opens in that folder.
3. Type this command (change the two paths to yours) and press **Enter**:

   ```
   .\xdvdfs.exe unpack "C:\Games\Brute Force.iso" "C:\Games\Brute Force"
   ```

   - The first path is your `.iso` file.
   - The second path is the new game folder it creates.
   - Keep the quotation marks (the names have spaces).
4. Wait until the prompt comes back (a minute or two). Nothing needs to be typed while it works.

**Optional:** to see what is on the disc first, without unpacking:

```
.\xdvdfs.exe ls "C:\Games\Brute Force.iso"
```

**Prefer not to use a command?** xdvdfs also has a browser version, linked from the top of its GitHub page
(<https://github.com/antangelo/xdvdfs>). It works in Chrome or Edge.

**Alternative tool:** extract-xiso (<https://github.com/XboxDev/extract-xiso/releases>) does the same job:

```
.\extract-xiso.exe -x "C:\Games\Brute Force.iso" -d "C:\Games\Brute Force"
```

---

## Step 4: Check the game folder

Open the new folder (`C:\Games\Brute Force` in the example). It must contain, **directly inside it**:

- **`default.xbe`**: the game's program (about 4 MB)
- a folder named **`data`** with **`common.tgz`** inside it

You will also see folders like `media`, `music`, `videos`, `fx`, `Mech`, `Images` and a few other `.xbe` files. Leave
everything as it is: the port reads these files directly, nothing else needs extracting.

> **If `default.xbe` is one folder deeper** (for example `C:\Games\Brute Force\Brute Force\default.xbe`), use that
> inner folder in the next step. The installer needs the folder that has `default.xbe` **directly** inside it.

---

## Step 5: Install the PC port

1. Right-click **`BruteForceRecomp.zip`** → **Extract All…** → **Extract**.
2. In the extracted folder, double-click **`Install.bat`**.
   - If Windows shows **"Windows protected your PC"**: click **More info** → **Run anyway**. (The program is not signed
     by a company, so Windows warns about it.)
3. The installer looks for your game folder by itself (it searches the Desktop, Downloads, Documents, `C:\Games`, `D:\`
   and `E:\`). If it doesn't find it, a window asks you to **pick the game folder**: choose the folder from Step 4.
4. When it says **Done**, it has added a **Brute Force** shortcut to your desktop and Start menu. It offers to start the
   game right away.

The game is installed to `%LOCALAPPDATA%\BruteForceRecomp`. Your game folder is only read, never changed.

---

## Step 6: Play

- Start **Brute Force** from the desktop shortcut. It opens **full screen** (**F11** or **Alt+Enter** switches to a window).
- The first start can take a little longer while Windows Defender checks the new files.
- **Menus:** a silver arrow cursor. Point at an option to highlight it, **left click** to select, **right click** to go back.
- **In play:** the mouse aims automatically. **F10** frees the mouse, click in the game to take it back.
- **Keys:** WASD move, mouse aim, left click fire, right click aim, Left Shift sprint, Q or middle click grenade,
  Esc pause / back. Change any key in the pause menu under **KEY BINDINGS**. An Xbox / XInput controller works too.
- **F12** saves a screenshot.

### Online

Pick **PLAY ONLINE** in the game, then host a match or join one. There is nothing to set up: no port forwarding or
router settings. Everyone needs the same version of the PC port.

---

## Updating

Download the newest `BruteForceRecomp.zip` from the release page, extract it and run `Install.bat` again. Your game
folder, saves and key bindings stay as they are.

---

## Troubleshooting

| Problem | What to do |
|---|---|
| The installer says it can't find `default.xbe` / `data\common.tgz` | Pick the folder that has `default.xbe` **directly** inside it (Step 4). |
| `xdvdfs.exe` "is not recognized" | The PowerShell window is not in the xdvdfs folder: open it from that folder's address bar (Step 3), and type `.\` before `xdvdfs.exe`. |
| A black window that keeps closing and reopening | Download the newest release and run `Install.bat` again (older versions did this with unmodified game copies). |
| Very low frame rate, even alone | Update your graphics driver: [NVIDIA](https://www.nvidia.com/Download/index.aspx), [AMD](https://www.amd.com/en/support/download/drivers.html), [Intel](https://www.intel.com/content/www/us/en/support/detect.html). On a laptop, set `bfview.exe` to the **High performance** GPU (Windows Settings → System → Display → Graphics). |
| Anything else | Send `bfloader.log` from `%LOCALAPPDATA%\BruteForceRecomp` (paste that into **Win + R**). |

---

*Only use a copy of the game you own. This project contains no game files and does not include tools to copy discs.*
