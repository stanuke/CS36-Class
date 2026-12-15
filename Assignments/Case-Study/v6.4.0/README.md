# Running Arena Battle v6.4.0

The game draws in an SDL2 window. In the devcontainer there is no real
screen, so the window goes to a virtual desktop that you open in your
browser through **noVNC**. Game overview and every command:
[`../README.md`](../README.md).

## How the pieces connect

```
./arena ──DISPLAY=:1──> Xtigervnc (virtual screen :1, VNC port 5901)
                              │
                    python3 websockify (port 6080, serves noVNC)
                              │
                     your browser: http://localhost:6080/vnc.html
```

- **Xtigervnc** is the virtual screen `:1`. `DISPLAY=:1` tells the game to draw there.
- **websockify** (the `python3 websockify` process) listens on port **6080**,
  serves the noVNC web page and forwards it to the VNC server on port 5901.
- The devcontainer's `postStartCommand` starts both
  (`.devcontainer/start-display.sh` in the workspace, outside this repo).

## Steps

1. **Build** (from this folder):
   ```bash
   cd /workspaces/cpp-2/CS36-Class/Assignments/Case-Study/v6.4.0
   ./build.sh
   ```
   It builds `./arena`, runs every test and prints the play command at the end.
   In your own terminal it then starts the game for you (step 3).

2. **Open the desktop in your browser**: http://localhost:6080/vnc.html,
   then click **Connect** (no password). An empty desktop means it works.
   - If you see **"Directory listing for /"**, you opened
     `localhost:6080` without the page name: click **`vnc.html`**.
   - If the page won't load, open the VS Code **Ports** tab and check that
     port **6080** is forwarded.

3. **Set the display, then play** (in every new terminal):
   ```bash
   export DISPLAY=:1
   ./arena --windowed
   ```
   Go back to the noVNC tab and click inside it so the keys reach the game.
   Leave out `--windowed` to fill the whole noVNC screen.

4. **Optional: fit the screen.** In noVNC's side menu (tab on the left edge):
   **Settings → Scaling Mode → Local Scaling**.

No browser? Play in the terminal: `./arena --no-gfx`.

## Troubleshooting

| What you see | Cause | Fix |
|---|---|---|
| `No display found: run export DISPLAY=:1 ...` | `DISPLAY` is not set in this terminal | `export DISPLAY=:1`, then run again |
| `error: XDG_RUNTIME_DIR is invalid or not set` | Harmless SDL notice | Ignore it |
| "Directory listing for /" in the browser | Opened the port, not the page | Open `/vnc.html` |
| noVNC says it can't connect | Display server not running | Run `bash /workspaces/cpp-2/.devcontainer/start-display.sh` |
| `echo $DISPLAY` prints nothing in a new terminal | Container env not applied | Rebuild the container, or keep using `export DISPLAY=:1` |

Check what is running:

```bash
echo $DISPLAY                 # should print :1
pgrep -a Xtigervnc            # the virtual screen on :1
pgrep -a websockify           # python3 websockify ... 6080 localhost:5901
```

## Why `./arena` used to look frozen

Without `DISPLAY`, SDL doesn't fail: it quietly picks its invisible
**offscreen** driver, so the game waited for key presses that could never
arrive. Since #160 `app.c` detects this and exits with the message above.
