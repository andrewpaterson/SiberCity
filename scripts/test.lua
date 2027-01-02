-- Checks pixellab.lua without a window and without spending generations: the plugin's own
-- generators run, but the step that sends the request is replaced. Run it with test.sh.
local here, tmp = app.params.here, app.params.tmp
local PL = dofile(here .. "/pixellab.lua")
local pc, bad, n = app.pixelColor, 0, 0
local function check(name, ok, info)
  n = n + 1
  if not ok then bad = bad + 1 end
  print((ok and "ok   " or "FAIL ") .. name .. ((not ok and info ~= nil) and (": " .. tostring(info)) or ""))
end
local function fails(name, text, f, ...)
  local ok, err = pcall(f, ...)
  check(name, not ok and tostring(err):find(text, 1, true) ~= nil, ok and "no error" or err)
end

app.alert = function(t) print("ALERT " .. tostring(type(t) == "table" and t.text or t)); return 0 end

-- Without a window there are no dialogs, and the plugin stops half loaded. Load it again with
-- stand-ins that accept anything, for dialogs and for its network connections.
local dummy = { bounds = Rectangle(0, 0, 10, 10) }
setmetatable(dummy, { __index = function() return dummy end, __call = function() return dummy end })
Dialog = function() return dummy end
WebSocket = function() return dummy end
local plugin = app.fs.joinPath(app.fs.userConfigPath, "extensions", "pixellab")
package.path = plugin .. "/?.lua;" .. package.path
local loaded, why_not = pcall(dofile, plugin .. "/plugin-menu.lua")
check("the plugin loads", loaded, why_not)

-- A 10x20 figure with one odd pixel, on 48x48.
local red, blue, odd = pc.rgba(200, 0, 0, 255), pc.rgba(0, 0, 200, 255), pc.rgba(190, 10, 5, 255)
local fig = Image(48, 48, ColorMode.RGB)
for y = 10, 29 do for x = 12, 21 do fig:drawPixel(x, y, y < 20 and red or blue) end end
fig:drawPixel(15, 15, odd)
local s = Sprite(48, 48, ColorMode.RGB)
s.layers[1].name = "Body"
s:newCel(s.layers[1], 1, fig, Point(0, 0))
local hidden = s:newLayer(); hidden.name = "Old"; hidden.isVisible = false
local junk = Image(48, 48, ColorMode.RGB); junk:clear(odd)
s:newCel(hidden, 1, junk, Point(0, 0))

check("flatten skips hidden layers", PL.flatten(s):isEqual(fig))
check("flatten one named layer", PL.flatten(s, 1, "Old"):isEqual(junk))
local pal = PL.palette(fig)
check("palette", #pal == 3 and pal[#pal].v == odd, #pal)
local snapped, moved = PL.snap(fig, { pal[1], pal[2] })
check("snap", moved == 1 and snapped:getPixel(15, 15) == red, moved)
check("snap leaves its source alone", fig:getPixel(15, 15) == odd)
check("reduce", #PL.palette(PL.reduce(fig, 2)) == 2)
local report = PL.check({ fig, Image(48, 48, ColorMode.RGB) }, { pal[1], pal[2] })
check("check finds the odd pixel, the feet and an empty picture",
  report:find("feet 29", 1, true) and report:find("not in palette 1", 1, true) and report:find("lone 1 (15,15", 1, true)
  and report:find("2: EMPTY", 1, true), report)
PL.compare({ fig, snapped }, tmp .. "/compare.png")
check("compare", app.fs.isFile(tmp .. "/compare.png"))

-- Mask for inpaint, on a layer the pictures must leave out.
local m = s:newLayer(); m.name = "PixelLab - Inpainting"
local mi = Image(6, 6, ColorMode.RGB); mi:clear(pc.rgba(255, 0, 255, 255))
s:newCel(m, 1, mi, Point(12, 10))
check("flatten skips the mask", PL.flatten(s):isEqual(fig))

-- Stand in for the server: keeps the request, draws into the cels the plugin prepared.
local sent, answer = {}, true
websocket.request = function(model, data, url, cels)
  sent[#sent+1] = { json = json.decode(data), url = url }
  for _, c in ipairs(cels) do
    if c and answer then local im = Image(48, 48, ColorMode.RGB); im:clear(blue); c.image = im; c.position = Point(0, 0) end
  end
end
local function settle(run) for _ = 1, 50 do if run.step() then return true end end return false end
local function same(a, b)
  if type(a) ~= type(b) then return false end
  if type(a) ~= "table" then return a == b end
  for k, v in pairs(a) do if not same(v, b[k]) then return false end end
  for k in pairs(b) do if a[k] == nil then return false end end
  return true
end
local function copy(t) if type(t) ~= "table" then return t end local c = {} for k, v in pairs(t) do c[k] = copy(v) end return c end

local cases = {
  pixen = { width = 48, height = 48, takes = { { prompt = "one" }, { prompt = "two", seed = 7 } } },
  edit = { source = s, takes = { { prompt = "one" }, { prompt = "two" } } },
  inpaint = { source = s, takes = { { prompt = "one" } } },
  animate = { source = s, takes = { { prompt = "one" }, { prompt = "two", loop = true, frames = 6 } } },
}
for _, tool in ipairs{ "pixen", "edit", "inpaint", "animate" } do
  local opts, model = cases[tool], _G[PL.TOOLS[tool].global]
  opts.tool = tool
  local before, first = copy(model.current_json), #sent + 1
  app.activeSprite = s
  local run = PL.run(opts)
  check(tool .. ": finishes", settle(run))
  check(tool .. ": one request per take", #sent - first + 1 == #opts.takes, #sent - first + 1)
  local ok, why = true, ""
  for i, t in ipairs(run.takes) do if t.failed or #t.results == 0 then ok, why = false, t.failed end end
  check(tool .. ": every take has results", ok, why)
  local r = sent[#sent] and sent[#sent].json or {}
  check(tool .. ": sends the prompt and size", (r.description == opts.takes[#opts.takes].prompt or r.action == opts.takes[#opts.takes].prompt)
    and r.image_size and r.image_size.width == 48, r.description or r.action)
  check(tool .. ": puts the settings back", same(before, model.current_json))
  check(tool .. ": goes back to the user's sprite", app.activeSprite == s)
  check(tool .. ": leaves the marker", app.fs.isFile(run.marker))
  if tool == "inpaint" then
    check("inpaint: sends picture and mask", r.inpainting_image and r.mask_image and r.mask_image.width == 48)
    local k = PL.masked(run, run.takes[1].results[1])
    check("masked keeps the outside", k:getPixel(12, 10) == blue and k:getPixel(20, 12) == red and k:getPixel(0, 0) == 0)
  elseif tool == "animate" then
    check("animate: loop sends the same last frame", r.first_frame and r.last_frame and r.first_frame.base64 == r.last_frame.base64)
    check("animate: loop drops the repeat", #PL.loop(run.takes[2]) == #run.takes[2].images - 1)
  end
  os.remove(run.marker)
  PL.close(run)
end

-- The elves and their horse, if PaintCity's people riders has written them.
local turns = { { "3 0", "11 0", "0 0", "1 0", "2 0", "3 0", "4 0" }, { "6 0", "5 0", "6 0", "7 0", "8 0", "9 0", "10 0" } }
local mounts = {}
for i, heading in ipairs{ 3, 6, 9, 0 } do
  mounts[i] = {}
  for step = 9, 0, -1 do table.insert(mounts[i], heading .. " " .. step) end
end
local stoops = {}
for i, heading in ipairs{ 3, 6, 9, 0 } do
  stoops[i] = {}
  for _, step in ipairs{ 8, 0, 1, 2, 3, 4, 5, 6, 7 } do table.insert(stoops[i], heading .. " " .. step) end
end
for _, who in ipairs{ "lord", "lady", "both", "horse", "lord-on-foot", "lady-on-foot", "lord-mounting", "lady-mounting", "lord-stooping", "lady-stooping",
  "lord-mounted-walk", "lady-mounted-walk", "lord-mounted-gallop", "lady-mounted-gallop", "lord-walk", "lady-walk",
  "horse-still", "lord-mounted-still", "lady-mounted-still", "lord-still", "lady-still" } do
  local file = io.open(here .. "/peoplepainted/made/riders " .. who .. ".txt")
  if file then
    local rig = PL.rig(file:read("a"))
    file:close()
    local big = Sprite(rig.size, rig.size, ColorMode.RGB)
    big:newCel(big.layers[1], 1, fig, Point(0, 0))
    local stills = {}
    if who:find("still", 1, true) then
      -- Every pose that it has, and then a run to each way of the first step of each thing they do.
      for i, heading in ipairs{ 3, 6, 9, 0 } do
        local all = { heading .. " 0" }
        stills[i] = { heading .. " 0" }
        for tens = 10, 120, 10 do
          for step = tens, tens + 5 do
            if rig.at[heading .. " " .. step] then table.insert(all, heading .. " " .. step) end
          end
          if rig.at[heading .. " " .. tens] then table.insert(stills[i], heading .. " " .. tens) end
        end
        local _, frames = PL.turn_rig(rig, all)
        local whole, inside = #all > 16, true
        for _, frame in ipairs(frames) do
          for _, joint in ipairs(rig.joints) do
            local p = frame[joint.name]
            inside = inside and p.x > 0 and p.y > 0 and p.x < rig.size and p.y < rig.size
          end
        end
        check("rig of " .. who .. " at heading " .. heading .. ": every pose whole and in the picture", whole and inside, #all)
      end
    end
    for _, poses in ipairs(#stills > 0 and stills or who:find("mounting", 1, true) and mounts or (who:find("stooping", 1, true) or who:find("walk", 1, true) or who:find("gallop", 1, true)) and stoops or turns) do
      local name, first = "rig of " .. who .. " from " .. poses[1], #sent + 1
      local run = PL.run{ tool = "rig", source = big, takes = { { prompt = "one", action = "turn", rig = rig, poses = poses } } }
      settle(run)
      local r = #sent == first and sent[first].json or { keypoints = {}, rig = {}, bones = {} }
      check(name .. ": one request with every pose", #r.keypoints == #poses - 1, run.takes[1].failed)
      check(name .. ": a tree of every joint", #r.rig == #rig.joints and #r.bones == #rig.joints - 1, #r.rig .. ", " .. #r.bones)
      local right, moved = true, 0
      for i, pose in ipairs(poses) do
        local sent_joints = i == 1 and r.first_frame_keypoints or r.keypoints[i - 1] or {}
        right = right and #sent_joints == #rig.joints
        for k = 1, #sent_joints do
          local p = rig.at[pose][sent_joints[k].label]
          moved = math.max(moved, math.abs(sent_joints[k].x * rig.size - p.x), math.abs(sent_joints[k].y * rig.size - p.y))
        end
      end
      check(name .. ": every joint where it was drawn", right and moved < 0.01, moved)
      os.remove(run.marker); PL.close(run)
    end
    fails("rig of " .. who .. ": refuses both sides in one run", "two runs", PL.run,
      { tool = "rig", source = big, takes = { { prompt = "one", action = "turn", rig = rig, poses = { "3 0", "9 0" } } } })
    big:close()
    app.activeSprite = s
  else
    print("skip rig of " .. who .. ": run PaintCity people riders first")
  end
end

answer = false
local run = PL.run{ tool = "edit", source = s, takes = { { prompt = "x" } } }
settle(run)
check("an empty answer is reported", (run.takes[1].failed or ""):find("nothing came back", 1, true) ~= nil, run.takes[1].failed)
os.remove(run.marker); PL.close(run)

fails("refuses an odd canvas size", "multiple of 4", PL.run, { tool = "pixen", width = 50, height = 48, takes = { { prompt = "x" } } })
fails("refuses an empty prompt", "no prompt", PL.run, { tool = "pixen", width = 48, height = 48, takes = { { prompt = " " } } })
fails("refuses an odd frame count", "even", PL.run, { tool = "animate", source = s, takes = { { prompt = "x", frames = 5 } } })
s:deleteLayer(m)
fails("refuses inpaint without a mask", "paint the area", PL.run, { tool = "inpaint", source = s, takes = { { prompt = "x" } } })

PL.canvas(s, 64, 64, 3)
local b = PL.flatten(s):shrinkBounds()
check("canvas centres the figure and sets its feet", s.width == 64 and b.x == 27 and b.y + b.height == 61, b.x .. "," .. b.y)
local a, z = PL.add_frames(s, "Body", { PL.flatten(s), PL.flatten(s) }, "Walk", 0.12)
check("add_frames", a == 2 and z == 3 and #PL.frames(s, "Walk") == 2)
PL.export(s, tmp .. "/x", { tag = "Walk", scale = 2 })
local sheet = Image{ fromFile = tmp .. "/x-sheet.png" }
check("export writes the sheet and the gif", sheet.width == 128 and sheet.height == 64 and app.fs.isFile(tmp .. "/x-preview.gif"))
fails("export does not overwrite", "file exists", PL.export, s, tmp .. "/x", { tag = "Walk" })
check("status", PL.status():find("MISSING", 1, true) == nil, PL.status())
print(string.format("%d checks, %d failed", n, bad))
