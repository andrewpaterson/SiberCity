# Pixel characters with PixelLab and Aseprite

Scripts for Claude to drive the PixelLab plugin inside a running Aseprite, then tidy and export
the result.

| File | What it does |
|---|---|
| `pixellab.lua` | The library: runs the plugin's tools, fixes colours, checks frames, exports |
| `claude-bridge.lua` | Runs inside Aseprite and carries out what Claude sends |
| `start-relay.sh` | Starts the link between Claude and Aseprite |
| `wait.sh` | Waits for a run to finish |
| `capture-dialogs.sh` | Pictures of Aseprite's open dialogs, to read plugin errors |
| `test.sh`, `test.lua` | Checks the library against the installed plugin. No generations used |

## Setting up a computer

Claude Code has to run on the same computer as Aseprite: everything goes over localhost. The
shell scripts are for Linux, and `capture-dialogs.sh` needs X11.

1. Install Aseprite 1.3 or later, and the PixelLab plugin, downloaded from PixelLab while signed
   in. Never copy the plugin from another computer into a repository: it holds the account's key.
2. Install `uv` in `~/.local/bin`.
3. Fetch the relay, to the place `start-relay.sh` looks for it:

   ```
   git clone https://github.com/oaktreegames/aseprite-live-mcp ~/tools/aseprite-live-mcp
   ```

4. Give Aseprite the bridge, then File > Scripts > Rescan Scripts Folder. Use this copy, not the
   one that comes with the relay, which has a much bigger panel:

   ```
   mkdir -p ~/.config/aseprite/scripts
   cp ~/Codaphela/SiberCity/scripts/claude-bridge.lua ~/.config/aseprite/scripts/
   ```

5. Tell Claude Code about it. The path is Steam's; the `mcp<2` matters, as 0.2.0 crashes with 2.x:

   ```
   claude mcp add aseprite-live --scope user \
     -e ASEPRITE_PATH="$HOME/.steam/steam/steamapps/common/Aseprite/aseprite" \
     -e ASEPRITE_MCP_BACKEND=live \
     -- "$HOME/.local/bin/uvx" --with "mcp<2" aseprite-live-mcp
   ```

6. Run `./test.sh`. It needs no relay and uses no generations. If Aseprite isn't Steam's, set
   `ASEPRITE` to its path.

## Starting

1. `./start-relay.sh` (it runs until stopped).
2. In Aseprite: File > Scripts > claude-bridge. Give it full trust. The panel says "connected".
3. The `status` tool of aseprite-live should say `connected: true`.
4. After a plugin update, run `./test.sh` first. The library uses the plugin's internals, which
   can change. Written against plugin 0.4.137.

## The process

1. **Take several, choose on proportions** (`pixen`). Noise can be removed later, proportions can't.
2. **Simplify** (`edit`). Name plain garments and colours. It redraws the whole picture, so never
   use it for a local change. Erase any ground shadow first.
3. **Change one part** (`inpaint`). Paint the part, with a margin round it, on a layer called
   `PixelLab - Inpainting`; the plugin's Inpaint window makes that layer.
4. **Settle the design, then enlarge the canvas** (`PL.canvas`).
5. **Animate** (`animate`). Take one from the standing pose, pick a good mid-stride frame, then
   use that frame with `loop = true`.
6. **After every step**: `PL.compare` and look, `PL.check`, `PL.snap` to the character's palette,
   and mend the rest by hand. Keep the raw result on a hidden layer.

Fixed so far: 64x64 canvas, figure 46 pixels tall, feet 3 pixels above the bottom edge,
100 ms a frame, about 20 colours.

| Tool | Generations |
|---|---|
| `pixen`, `edit` | 1 a picture |
| `animate` | 1 for 8 frames at 64x64, more when larger |
| `rotate` | 1 for the seven other eighths of a turn |
| `inpaint` | 10-25 (about 10 at 48x48) |

For a tree, a bush or a grass, start from a drawing instead of words: `propmodels/README.md`, "References from TreeBuilder".

## Using the library

Through the bridge's `run_lua`. A run goes on after the call returns.

```lua
local PL = dofile(os.getenv("HOME") .. "/Codaphela/SiberCity/scripts/pixellab.lua")
local run = PL.run{ tool = "pixen", width = 48, height = 48, takes = {
  { prompt = "cyberpunk mercenary, realistic proportions, small head, long legs, plain black jacket, no shadow" },
  { prompt = "the same with other words" },
} }
return run.marker          -- then: ./wait.sh <marker>
```

```lua
local PL = dofile(os.getenv("HOME") .. "/Codaphela/SiberCity/scripts/pixellab.lua")
local run = PL.result()
return PL.report(run) .. "\n" .. PL.compare(PL.firsts(run), os.getenv("HOME") .. "/tmp/takes.png")
```

A walk, from frame 5 of an earlier take, added to the open sprite and exported:

```lua
local run = PL.run{ tool = "animate", takes = { { start = PL.result().takes[1].images[5], loop = true,
  prompt = "looping walk cycle in place seen from the front, walking toward the viewer, left and right legs step alternately, one full stride with each foot, arms swing" } } }
```

```lua
local run, s, walk = PL.result(), app.activeSprite, {}
local palette = PL.palette(PL.flatten(s, 1))
for i, img in ipairs(PL.loop(run.takes[1])) do walk[i] = PL.snap(img, palette) end
PL.add_frames(s, "Character", walk, "Walk", 0.1)
PL.close(run)              -- closes the work sprites, unsaved
return PL.check(walk, palette) .. "\n" .. PL.export(s, os.getenv("HOME") .. "/tmp/name-walk", { tag = "Walk" })
```

For `inpaint`, `PL.masked(run, picture)` keeps everything outside the mask exactly as it was.
Nothing here saves the open sprite, and `PL.export` won't overwrite unless told to.

Prompt that simplified the first character: "change the jacket to a plain solid black jacket with
two cyan neon lines, change the trousers to plain solid dark blue, remove small details, keep the
same pose and body proportions".

## Worth knowing

- If a take reports "nothing came back", Aseprite is showing an error: `./capture-dialogs.sh <folder>`.
- The template animation tool isn't included: its "humanoid-1" template doesn't exist on the
  server, which lists bear, cat, dog, horse, lion and mannequin.
- Don't end the name of a picture to open with a number (`take1.png`, `take2.png`): Aseprite asks whether to load them as
  an animation, and nothing else runs until that's answered.
- The plugin's `package.json` holds the PixelLab key. Don't print it.
- The bridge runs any script it is sent by a program on this computer. Close its panel when done.
