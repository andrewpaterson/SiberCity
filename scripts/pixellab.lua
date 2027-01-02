-- pixellab.lua - drives the PixelLab plugin inside a running Aseprite, and tidies and
-- exports what it makes. Load it through the claude-bridge (run_lua), see README.md:
--
--   local PL = dofile(os.getenv("HOME") .. "/Codaphela/SiberCity/scripts/pixellab.lua")
--   return PL.status()
--
-- The plugin's generators are globals in Aseprite's shared Lua state. They are not an
-- official interface: a plugin update can break PL.run. Written against plugin 0.4.137.

local PL = {}
local pc = app.pixelColor
local MASK = "PixelLab - Inpainting"

-- Runs survive between calls, so one call can start a run and a later one can use it.
_PL = _PL or { runs = {} }

---------------------------------------------------------------- small helpers

local function alpha(v) return pc.rgbaA(v) end

local function hex(v) return string.format("#%02x%02x%02x", pc.rgbaR(v), pc.rgbaG(v), pc.rgbaB(v)) end

local function deep(x)
  if type(x) ~= "table" then return x end
  local c = {}
  for k, v in pairs(x) do c[k] = deep(v) end
  return c
end

local function is_open(sprite)
  for _, s in ipairs(app.sprites) do if s == sprite then return true end end
  return false
end

local function is_plugin_layer(layer) return layer.name:match("^PixelLab %- ") ~= nil end

local function must_be_new(path, overwrite)
  if app.fs.isFile(path) and not overwrite then error("file exists: " .. path, 0) end
end

function PL.find_layer(sprite, name)
  local function walk(layers)
    for _, l in ipairs(layers) do
      if l.name == name then return l end
      if l.isGroup then local f = walk(l.layers); if f then return f end end
    end
  end
  return walk(sprite.layers)
end

function PL.status()
  local out = { "Aseprite " .. tostring(app.version) .. ", plugin " .. tostring(_version)
    .. ", generating: " .. tostring(generatingImage) }
  for name, t in pairs(PL.TOOLS) do
    out[#out+1] = "tool " .. name .. ": " .. (type(PL.find_tool(t.global)) == "table" and "ok" or "MISSING " .. t.global)
  end
  for i, s in ipairs(app.sprites) do
    out[#out+1] = string.format("%s%d: %s %dx%d frames=%d%s", s == app.activeSprite and "*" or " ", i,
      s.filename, s.width, s.height, #s.frames, s.isModified and " (unsaved)" or "")
  end
  return table.concat(out, "\n")
end

---------------------------------------------------------------- pictures

-- The visible picture of one frame, without the plugin's own mask layers. With layer_name,
-- only that layer, hidden or not.
function PL.flatten(sprite, frame, layer_name)
  frame = frame or 1
  local img = Image(sprite.width, sprite.height, ColorMode.RGB)
  local function put(l)
    local c = l:cel(frame)
    if c then img:drawImage(c.image, c.position, math.floor(c.opacity * (l.opacity or 255) / 255 + 0.5), l.blendMode) end
  end
  if layer_name then
    local l = PL.find_layer(sprite, layer_name)
    if not l then error("no layer called " .. layer_name, 0) end
    put(l)
    return img
  end
  local function walk(layers)
    for _, l in ipairs(layers) do
      if l.isVisible and not is_plugin_layer(l) then
        if l.isGroup then walk(l.layers) else put(l) end
      end
    end
  end
  walk(sprite.layers)
  return img
end

-- Every frame of a sprite, or of one tag, as pictures.
function PL.frames(sprite, tag_name)
  local a, b = 1, #sprite.frames
  if tag_name then
    local found
    for _, t in ipairs(sprite.tags) do if t.name == tag_name then found = t end end
    if not found then error("no tag called " .. tag_name, 0) end
    a, b = found.fromFrame.frameNumber, found.toFrame.frameNumber
  end
  local imgs = {}
  for f = a, b do imgs[#imgs+1] = PL.flatten(sprite, f) end
  return imgs, a
end

-- The colours of one or more pictures, most used first: { v=, r=, g=, b=, n= }.
function PL.palette(...)
  local seen, list = {}, {}
  for _, img in ipairs{ ... } do
    for p in img:pixels() do
      local v = p()
      if alpha(v) > 0 then
        if not seen[v] then
          seen[v] = { v = v, r = pc.rgbaR(v), g = pc.rgbaG(v), b = pc.rgbaB(v), n = 0 }
          list[#list+1] = seen[v]
        end
        seen[v].n = seen[v].n + 1
      end
    end
  end
  table.sort(list, function(x, y) return x.n > y.n end)
  return list
end

-- A copy with every pixel moved to the nearest colour of the palette, and how many moved.
-- Pixels under half opacity become transparent.
function PL.snap(img, palette)
  local known, memo, moved = {}, {}, 0
  for _, c in ipairs(palette) do known[c.v] = true end
  local out = img:clone()
  for p in out:pixels() do
    local v = p()
    if alpha(v) > 0 and not known[v] then
      local to = memo[v]
      if not to then
        to = 0
        if alpha(v) >= 128 then
          local best = math.huge
          for _, c in ipairs(palette) do
            local dr, dg, db = pc.rgbaR(v) - c.r, pc.rgbaG(v) - c.g, pc.rgbaB(v) - c.b
            local d = 3 * dr * dr + 4 * dg * dg + 2 * db * db
            if d < best then best, to = d, c.v end
          end
        end
        memo[v] = to
      end
      p(to)
      moved = moved + 1
    end
  end
  return out, moved
end

-- A copy with its colours merged down to max, joining the closest and least used first.
-- It can leave specks of a merged colour, so look at the result.
function PL.reduce(img, max)
  local cl = {}
  for _, c in ipairs(PL.palette(img)) do cl[#cl+1] = { r = c.r, g = c.g, b = c.b, n = c.n, vs = { c.v } } end
  while #cl > max do
    local best, bi, bj = math.huge, 1, 2
    for i = 1, #cl - 1 do
      for j = i + 1, #cl do
        local a, b = cl[i], cl[j]
        local dr, dg, db = a.r - b.r, a.g - b.g, a.b - b.b
        local d = (3 * dr * dr + 4 * dg * dg + 2 * db * db) * a.n * b.n / (a.n + b.n)
        if d < best then best, bi, bj = d, i, j end
      end
    end
    local a, b = cl[bi], cl[bj]
    local n = a.n + b.n
    a.r, a.g, a.b, a.n = (a.r * a.n + b.r * b.n) / n, (a.g * a.n + b.g * b.n) / n, (a.b * a.n + b.b * b.n) / n, n
    for _, v in ipairs(b.vs) do a.vs[#a.vs+1] = v end
    table.remove(cl, bj)
  end
  local map = {}
  local function r(x) return math.floor(x + 0.5) end
  for _, c in ipairs(cl) do for _, v in ipairs(c.vs) do map[v] = pc.rgba(r(c.r), r(c.g), r(c.b), 255) end end
  local out = img:clone()
  for p in out:pixels() do if alpha(p()) > 0 then p(map[p()]) end end
  return out
end

-- Things worth looking at in each picture: where the feet are, stray colours, see-through
-- pixels, enclosed gaps (often real ones, such as between an arm and the body) and single
-- pixels unlike all their neighbours. It points; it does not judge.
function PL.check(imgs, palette)
  if type(imgs) ~= "table" then imgs = { imgs } end
  local known
  if palette then known = {}; for _, c in ipairs(palette) do known[c.v] = true end end
  local lines = {}
  for i, img in ipairs(imgs) do
    local w, h = img.width, img.height
    if img:isEmpty() then
      lines[#lines+1] = i .. ": EMPTY"
    else
      local r = img:shrinkBounds()
      local soft, foreign, gaps, lone = 0, 0, 0, {}
      local out, q = {}, {}
      local function push(x, y)
        if x >= 0 and y >= 0 and x < w and y < h and not out[y * w + x] and alpha(img:getPixel(x, y)) == 0 then
          out[y * w + x] = true
          q[#q+1] = { x, y }
        end
      end
      for x = 0, w - 1 do push(x, 0); push(x, h - 1) end
      for y = 0, h - 1 do push(0, y); push(w - 1, y) end
      while #q > 0 do
        local p = table.remove(q)
        push(p[1] + 1, p[2]); push(p[1] - 1, p[2]); push(p[1], p[2] + 1); push(p[1], p[2] - 1)
      end
      for y = 0, h - 1 do
        for x = 0, w - 1 do
          local v = img:getPixel(x, y)
          if alpha(v) == 0 then
            if not out[y * w + x] then gaps = gaps + 1 end
          else
            if alpha(v) < 255 then soft = soft + 1 end
            if known and not known[v] then foreign = foreign + 1 end
            local alone = true
            for dy = -1, 1 do for dx = -1, 1 do
              local nx, ny = x + dx, y + dy
              if (dx ~= 0 or dy ~= 0) and nx >= 0 and ny >= 0 and nx < w and ny < h
                  and img:getPixel(nx, ny) == v then alone = false end
            end end
            if alone then lone[#lone+1] = x .. "," .. y .. hex(v) end
          end
        end
      end
      lines[#lines+1] = string.format("%d: x %d-%d, top %d, feet %d, colours %d%s, see-through %d, gaps %d, lone %d%s",
        i, r.x, r.x + r.width - 1, r.y, r.y + r.height - 1, #PL.palette(img),
        known and (", not in palette " .. foreign) or "", soft, gaps, #lone,
        #lone > 0 and (" (" .. table.concat(lone, " ", 1, math.min(#lone, 8)) .. (#lone > 8 and " ..." or "") .. ")") or "")
    end
  end
  return table.concat(lines, "\n")
end

-- Writes the pictures side by side, enlarged and cropped alike, on grey, to look at.
-- opts: cols, scale, overwrite (default true: this is a scratch picture).
function PL.compare(imgs, path, opts)
  opts = opts or {}
  must_be_new(path, opts.overwrite ~= false)
  local box
  for _, img in ipairs(imgs) do
    if not img:isEmpty() then box = box and box:union(img:shrinkBounds()) or img:shrinkBounds() end
  end
  if not box then error("every picture is empty", 0) end
  box = Rectangle(box.x - 2, box.y - 2, box.width + 4, box.height + 4)
  local cols = math.min(opts.cols or 8, #imgs)
  local rows = math.ceil(#imgs / cols)
  local scale = opts.scale or math.max(1, math.min(10, math.floor(1900 / (box.width * cols)), math.floor(1400 / (box.height * rows))))
  local cw, ch = box.width * scale, box.height * scale
  local big = Image(cw * cols, ch * rows, ColorMode.RGB)
  big:clear(pc.rgba(120, 120, 130, 255))
  for i, img in ipairs(imgs) do
    local cell = Image(box.width, box.height, ColorMode.RGB)
    cell:drawImage(img, Point(-box.x, -box.y))
    cell:resize(cw, ch)
    big:drawImage(cell, Point(((i - 1) % cols) * cw, math.floor((i - 1) / cols) * ch))
  end
  big:saveAs(path)
  return path .. " (" .. #imgs .. " pictures at " .. scale .. "x)"
end

---------------------------------------------------------------- sprites

-- Changes the canvas so the figure is centred and its feet are foot pixels above the bottom.
function PL.canvas(sprite, width, height, foot)
  foot = foot or 3
  local box
  for f = 1, #sprite.frames do
    local img = PL.flatten(sprite, f)
    if not img:isEmpty() then box = box and box:union(img:shrinkBounds()) or img:shrinkBounds() end
  end
  if not box then error("nothing visible in the sprite", 0) end
  if box.width > width or box.height + foot > height then error("the figure does not fit that canvas", 0) end
  local x = box.x - math.floor((width - box.width) / 2)
  local y = box.y + box.height + foot - height
  app.transaction("Canvas", function() sprite:crop(x, y, width, height) end)
  return string.format("%dx%d, figure %dx%d", width, height, box.width, box.height)
end

-- Adds pictures as new frames at the end of a sprite, on one of its layers, under a tag.
function PL.add_frames(sprite, layer_name, imgs, tag_name, seconds)
  local layer = PL.find_layer(sprite, layer_name)
  if not layer then error("no layer called " .. layer_name, 0) end
  local first = #sprite.frames + 1
  app.transaction("Add " .. (tag_name or "frames"), function()
    for _, img in ipairs(imgs) do
      local f = sprite:newEmptyFrame(#sprite.frames + 1)
      f.duration = seconds or 0.1
      sprite:newCel(layer, f, img, Point(0, 0))
    end
    if tag_name then sprite:newTag(first, #sprite.frames).name = tag_name end
  end)
  return first, #sprite.frames
end

-- Writes <prefix>-sheet.png (frames in a row, transparent) and <prefix>-preview.gif
-- (enlarged on grey, looping). opts: tag, scale, overwrite.
function PL.export(sprite, prefix, opts)
  opts = opts or {}
  local sheet, gif = prefix .. "-sheet.png", prefix .. "-preview.gif"
  must_be_new(sheet, opts.overwrite)
  must_be_new(gif, opts.overwrite)
  local imgs, first = PL.frames(sprite, opts.tag)
  local w, h, scale = sprite.width, sprite.height, opts.scale or 6
  local strip = Image(w * #imgs, h, ColorMode.RGB)
  for i, img in ipairs(imgs) do strip:drawImage(img, Point((i - 1) * w, 0)) end
  strip:saveAs(sheet)
  local back = app.activeSprite
  local g = Sprite(w * scale, h * scale, ColorMode.RGB)
  for i, img in ipairs(imgs) do
    if i > 1 then g:newEmptyFrame(i) end
    local im = Image(w * scale, h * scale, ColorMode.RGB)
    im:clear(pc.rgba(120, 120, 130, 255))
    local up = img:clone()
    up:resize(w * scale, h * scale)
    im:drawImage(up)
    g:newCel(g.layers[1], i, im, Point(0, 0))
    g.frames[i].duration = sprite.frames[first + i - 1].duration
  end
  g:saveCopyAs(gif)
  g:close()
  if back and is_open(back) then app.activeSprite = back end
  return sheet .. "\n" .. gif .. "\n" .. #imgs .. " frames"
end

---------------------------------------------------------------- the plugin

local function blank(w, h, img)
  local s = Sprite(w, h, ColorMode.RGB)
  if img then s:newCel(s.layers[1], 1, img, Point(0, 0)) end
  app.activeSprite = s
  app.activeFrame = s.frames[1]
  return s
end

local function common(j, take)
  j.no_background = take.no_background ~= false
  j.seed = tostring(take.seed or 0)
  j.output_method = "New frame"
end

local function whole_canvas(j)
  j.use_selection = false
  j.selection_origin = { 0, 0 }
end

-- The plugin keeps some of its tools to itself, where only its menu can reach them.
local function find_tool(name)
  if type(_G[name]) == "table" then return _G[name] end
  local seen, found = {}, nil
  local function look(f, deep)
    if found or seen[f] or deep > 4 then return end
    seen[f] = true
    for i = 1, 250 do
      local n, v = debug.getupvalue(f, i)
      if not n or found then return end
      if type(v) == "table" and type(rawget(v, "default_json")) == "table" and v.default_json.model_name == name then found = v end
      if type(v) == "function" then look(v, deep + 1) end
    end
  end
  for _, v in pairs(_G) do if type(v) == "function" then look(v, 0) end end
  _G[name] = found
  return found
end

-- A frame's skeleton where the plugin looks for it. It reads whole pixels from the picture and
-- takes the joints that aren't there from the cel, so only one's drawn and the rest keep their places exactly.
local function put_pose(sprite, layer, frame, joints)
  local order, points = {}, {}
  for i, p in ipairs(joints) do order[i] = p end
  table.sort(order, function(a, b) return a.near < b.near end)
  for i, p in ipairs(order) do points[p.label] = { label = p.label, x = p.x, y = p.y, z = 0, z_index = i } end
  local nose, c = points["NOSE"], handle_pose.points_information.NOSE.color
  local img = Image(sprite.width, sprite.height, ColorMode.RGB)
  img:drawPixel(math.floor(nose.x), math.floor(nose.y), pc.rgba(c.red, c.green, c.blue, 255 - nose.z_index))
  sprite:newCel(layer, frame, img, Point(0, 0)).properties.points = points
end

-- check() refuses what would make the plugin open a box that waits for a click.
-- begin() makes a work sprite, fills in the plugin's settings and returns the sprite.
PL.TOOLS = {
  pixen = { -- text to picture, 1 generation
    global = "generate_pixen",
    begin = function(j, take, ctx)
      local s = blank(ctx.width, ctx.height)
      common(j, take)
      j.description = take.prompt
      j.view = take.view or "side"
      j.direction = take.direction or "south"
      j.outline = take.outline or "single color black outline"
      j.detail = take.detail or "low detail"
      j.init_image = "No"
      j.image_size = { width = ctx.width, height = ctx.height }
      return s
    end,
  },
  edit = { -- redraws the whole picture to an instruction, 1 generation
    global = "generate_edit_pixen", source = true,
    begin = function(j, take, ctx)
      local s = blank(ctx.width, ctx.height, take.start or ctx.image)
      common(j, take)
      whole_canvas(j)
      j.description = take.prompt
      j.text_guidance_scale = take.guidance or 8
      j.color_image = "No"
      j.image_size = { width = ctx.width, height = ctx.height }
      return s
    end,
  },
  inpaint = { -- redraws only what is painted on the mask layer, 10-25 generations
    global = "generate_inpainting_v3", source = true, mask = true,
    begin = function(j, take, ctx)
      local s = blank(ctx.width, ctx.height, ctx.image)
      local base, m = s.layers[1], s:newLayer()
      m.name, m.opacity = MASK, 180
      s:newCel(m, 1, ctx.mask, Point(0, 0))
      app.activeLayer = base
      common(j, take)
      whole_canvas(j)
      j.description = take.prompt
      j.crop_to_mask = false
      j.image_size = { width = ctx.width, height = ctx.height }
      return s
    end,
  },
  animate = { -- a start picture and a description of the movement, 1 generation at 64x64x8
    global = "generate_animate_with_text_v3", source = true, animation = true,
    begin = function(j, take, ctx)
      local start = take.start or ctx.image
      local s = blank(ctx.width, ctx.height, start)
      common(j, take)
      whole_canvas(j)
      j.action = take.prompt
      j.frame_count = take.frames or 8
      j.display_reference_image = start:clone()
      j.display_end_image = take.loop and start:clone() or (take.finish and take.finish:clone() or "")
      return s
    end,
  },
  rotate = { -- a picture turned round, an eighth of a turn a frame from as it is, 1 generation
    global = "generate_8_rotations_v3", source = true,
    begin = function(j, take, ctx)
      local start = take.start or ctx.image
      local s = blank(ctx.width, ctx.height, start)
      common(j, take)
      j.subject_description = take.prompt
      j.multi_reference = false
      j.display_reference_image = start:clone()
      return s
    end,
  },
  skeleton = { -- a start picture and its skeleton, and a skeleton for each new picture, 3 generations for 3 to 13 of them
    global = "generate_animation_skeleton_v3", source = true,
    begin = function(j, take, ctx)
      local s = blank(ctx.width, ctx.height, take.start or ctx.image)
      for i = 2, #take.poses do s:newEmptyFrame(i) end
      local layer = s:newLayer()
      layer.name = "PixelLab - Pose"
      for i, joints in ipairs(take.poses) do put_pose(s, layer, i, joints) end
      app.activeLayer = s.layers[1]
      app.activeFrame = s.frames[1]
      common(j, take)
      j.description, j.action = take.prompt, take.action
      j.direction, j.view = take.direction or "south-east", take.view or "low top-down"
      j.motion_source, j.frame_count = "skeletons", #take.poses - 1
      return s
    end,
  },
  rig = { -- the same with a skeleton of any shape, for 1 to 15 of them
    global = "generate_animation_skeleton_v3", source = true,
    begin = function(j, take, ctx)
      local s = blank(ctx.width, ctx.height, take.start or ctx.image)
      for i = 2, #take.headings do s:newEmptyFrame(i) end
      local picture = s.layers[1]
      local rig, frames = PL.turn_rig(take.rig, take.headings)
      find_tool("generate_animation_skeleton_v3").custom_skeleton.apply(s, "Rig", rig, frames)
      app.activeLayer = picture
      app.activeFrame = s.frames[1]
      common(j, take)
      j.description, j.action = take.prompt, take.action
      j.direction, j.view = take.direction or "south-east", take.view or "low top-down"
      j.motion_source, j.frame_count = "skeletons", #take.headings - 1
      return s
    end,
  },
}

-- The text that PaintCity's people sticks wrote: a list of joints for each "<step> <heading>". It isn't read here, as
-- Aseprite stops to ask whether a script's file may read another: io.open it in the call.
PL.find_tool = find_tool

function PL.sticks(text)
  local out = {}
  for line in text:gmatch("[^\n]+") do
    local step, heading, joint, x, y, near = line:match("(%d+) (%d+) (%S+) (%S+) (%S+) (%S+)")
    local key = step .. " " .. heading
    out[key] = out[key] or {}
    table.insert(out[key], { label = joint:gsub("_", " "), x = tonumber(x), y = tonumber(y), near = tonumber(near) })
  end
  return out
end

-- The text that PaintCity's people riders wrote: joints that hang from each other, and where each is for every heading.
-- As with PL.sticks, io.open it in the call.
function PL.rig(text)
  local out = { joints = {}, at = {} }
  for line in text:gmatch("[^\r\n]+") do
    local kind, size = line:match("^rig (%S+) (%d+)$")
    local name, parent, estimate = line:match("^joint (%S+) (%S+) (.+)$")
    local heading, joint, x, y, side = line:match("^at (%d+) (%S+) (%d+) (%d+) (%S+)$")
    if kind then
      out.kind, out.size = kind, tonumber(size)
    elseif name then
      local i = #out.joints
      table.insert(out.joints, { name = name, parent = parent ~= "-" and parent or nil, estimate = estimate ~= "-" and estimate or nil,
        color = string.format("%02x%02x%02x", 250 - 3 * i, 40 + 3 * i, i * 37 % 250) })
    elseif heading then
      heading = tonumber(heading)
      out.at[heading] = out.at[heading] or {}
      out.at[heading][joint] = { x = tonumber(x), y = tonumber(y), side = side }
    else
      error("not a line of a rig: " .. line, 0)
    end
  end
  return out
end

-- The plugin's rig, and where its joints are in each frame. It has one side near and the other far for a whole run, so
-- headings 11 to 4, whose right's nearest, can't be in the same one as 5 to 10.
function PL.turn_rig(rig, headings)
  local out, frames = { kind = rig.kind, joints = {} }, {}
  for i, heading in ipairs(headings) do
    local at = rig.at[heading] or error("the rig has no heading " .. tostring(heading), 0)
    frames[i] = {}
    for k, joint in ipairs(rig.joints) do
      local p = at[joint.name]
      if i == 1 then
        out.joints[k] = deep(joint)
        out.joints[k].side = p.side
      elseif out.joints[k].side ~= p.side then
        error("headings " .. headings[1] .. " and " .. heading .. " have different sides nearest: paint them in two runs", 0)
      end
      frames[i][joint.name] = { x = p.x, y = p.y }
    end
  end
  return out, frames
end

local function validate(opts, tool)
  if generatingImage then error("the plugin is already generating", 0) end
  find_tool(tool.global)
  if type(_G[tool.global]) ~= "table" or type(_G[tool.global].generate) ~= "function" then
    error("the plugin has no " .. tool.global .. ": is it installed, or has an update renamed it?", 0)
  end
  if type(opts.takes) ~= "table" or #opts.takes == 0 then error("takes is empty", 0) end
  local ctx = { width = opts.width, height = opts.height }
  if tool.source then
    local s = opts.source or app.activeSprite
    if not s then error("no sprite open", 0) end
    if s.colorMode ~= ColorMode.RGB then error("the sprite must be in RGB colour mode", 0) end
    ctx.width, ctx.height = s.width, s.height
    ctx.image = PL.flatten(s, opts.frame or 1, opts.layer)
    if ctx.image:isEmpty() then error("the source picture is empty", 0) end
    if tool.mask then
      if not PL.find_layer(s, MASK) then error('paint the area to change on a layer called "' .. MASK .. '"', 0) end
      ctx.mask = Image(s.width, s.height, ColorMode.RGB)
      local c = PL.find_layer(s, MASK):cel(opts.frame or 1)
      if c then ctx.mask:drawImage(c.image, c.position) end
      if ctx.mask:isEmpty() then error("nothing is painted on the mask layer", 0) end
    end
  end
  local w, h = ctx.width, ctx.height
  if not w or not h then error("give width and height", 0) end
  if w % 4 ~= 0 or h % 4 ~= 0 or w < 32 or h < 32 or w > 256 or h > 256 then
    error("the canvas must be 32 to 256 pixels each way and a multiple of 4, not " .. w .. "x" .. h, 0)
  end
  for i, t in ipairs(opts.takes) do
    if type(t.prompt) ~= "string" or not t.prompt:match("%S") then error("take " .. i .. " has no prompt", 0) end
    if opts.tool == "skeleton" then
      if type(t.poses) ~= "table" or #t.poses < 4 or #t.poses > 16 then error("take " .. i .. " needs its start's skeleton and 3 to 15 more", 0) end
      if type(t.action) ~= "string" or not t.action:match("%S") then error("take " .. i .. " has no action", 0) end
      for k, joints in ipairs(t.poses) do
        if #joints ~= 18 then error("take " .. i .. "'s skeleton " .. k .. " hasn't 18 joints", 0) end
        for _, p in ipairs(joints) do
          if p.x < 0 or p.y < 0 or p.x > w or p.y > h then error("take " .. i .. "'s skeleton " .. k .. " isn't all in the picture", 0) end
        end
      end
    end
    if opts.tool == "rig" then
      if type(t.rig) ~= "table" or #t.rig.joints < 2 or #t.rig.joints > 64 then error("take " .. i .. " needs a rig of 2 to 64 joints", 0) end
      if t.rig.size ~= w or t.rig.size ~= h then error("take " .. i .. "'s rig is for a canvas of " .. t.rig.size .. "x" .. t.rig.size, 0) end
      if type(t.headings) ~= "table" or #t.headings < 2 or #t.headings > 16 then error("take " .. i .. " needs its start's heading and 1 to 15 more", 0) end
      if type(t.action) ~= "string" or not t.action:match("%S") then error("take " .. i .. " has no action", 0) end
      PL.turn_rig(t.rig, t.headings)
    end
    local n = t.frames or 8
    if tool.animation and (n < 4 or n > 16 or n % 2 ~= 0) then error("frames must be even, 4 to 16", 0) end
    for _, img in ipairs{ t.start or false, t.finish or false } do
      if img and (img.width ~= w or img.height ~= h or img:isEmpty()) then
        error("take " .. i .. ": start and finish must be " .. w .. "x" .. h .. " and not empty", 0)
      end
    end
  end
  return ctx
end

-- Starts one generation per take, one after another, each in its own new unsaved sprite.
-- The user's plugin settings are put back at the end. Returns the run at once: wait for the
-- file run.marker to appear (wait.sh), then use PL.result().
--   tool    pixen, edit, inpaint, animate, rotate, skeleton or rig
--   takes   { { prompt = "...", seed =, ... }, ... }
--           pixen: view, direction, outline, detail. edit: start, guidance.
--           animate: start, finish, frames, loop = true (end on the start picture)
--           rotate: start. Seven results; the fourth is from behind.
--           skeleton: start, action, direction, poses (the start's, then one for each result, from PL.sticks)
--           rig: start, action, direction, rig (from PL.rig), headings (the start's, then one for each result)
--   source  the sprite to work from (default: the active one); frame, layer to narrow it
--   width, height   for pixen
function PL.run(opts)
  local tool = PL.TOOLS[opts.tool] or error("unknown tool " .. tostring(opts.tool), 0)
  local ctx = validate(opts, tool)
  local model = _G[tool.global]
  local j = model.current_json
  local saved, back = deep(j), app.activeSprite
  local run = { tool = opts.tool, takes = {}, log = {}, done = false, ctx = ctx }
  _PL.runs[#_PL.runs+1] = run
  run.id = #_PL.runs
  run.marker = app.fs.joinPath(app.fs.tempPath, string.format("pixellab-run-%d-%d.png", os.time(), run.id))
  local at, began = 0, nil

  local function collect(t)
    t.images, t.results = {}, {}
    if not is_open(t.sprite) then t.failed = "its sprite was closed"; return end
    for f = 1, #t.sprite.frames do
      t.images[f] = PL.flatten(t.sprite, f)
      if f > 1 and not t.images[f]:isEmpty() then t.results[#t.results+1] = t.images[f] end
    end
    if #t.results == 0 then
      t.failed = t.failed or "nothing came back; Aseprite is probably showing an error (capture-dialogs.sh)"
    end
  end

  local function finish()
    for k in pairs(j) do if saved[k] == nil then j[k] = nil end end
    for k, v in pairs(saved) do j[k] = v end
    if back and is_open(back) then app.activeSprite = back end
    run.done = true
    Image(1, 1, ColorMode.RGB):saveAs(run.marker)
  end

  -- One look at the plugin: collects a finished take and starts the next. True when done.
  function run.step()
    if run.done then return true end
    local t = run.takes[at]
    if t then
      local slow = os.time() - began > (opts.timeout or 600)
      if generatingImage and not slow then return false end
      if slow and generatingImage then t.failed = "timed out"; at = #opts.takes end
      t.seconds = os.time() - began
      collect(t)
    end
    if at >= #opts.takes then finish(); return true end
    at, began = at + 1, os.time()
    t = { prompt = opts.takes[at].prompt }
    run.takes[at] = t
    local ok, err = pcall(function()
      t.sprite = tool.begin(j, opts.takes[at], ctx)
      for k, v in pairs(opts.takes[at].set or {}) do j[k] = v end
      model.generate(model, "Basic")
    end)
    if not ok then t.failed = tostring(err) end
    return false
  end

  run.step()
  run.timer = Timer{ interval = 0.5, ontick = function()
    local ok, over = pcall(run.step)
    if not ok then run.log[#run.log+1] = tostring(over); pcall(finish) end
    if not ok or over then run.timer:stop() end
  end }
  run.timer:start()
  return run
end

-- The latest run, or run number id.
function PL.result(id) return _PL.runs[id or #_PL.runs] or error("no such run", 0) end

function PL.report(run)
  run = run or PL.result()
  local out = { "run " .. run.id .. " (" .. run.tool .. ") " .. (run.done and "done" or "still going") }
  for i, t in ipairs(run.takes) do
    out[#out+1] = string.format("take %d: %s, %s s", i, t.failed or (#(t.results or {}) .. " pictures"), tostring(t.seconds))
  end
  for _, l in ipairs(run.log) do out[#out+1] = l end
  return table.concat(out, "\n")
end

-- The first result of every take, with the source picture in front when there is one.
function PL.firsts(run)
  local imgs = { run.ctx.image }
  for _, t in ipairs(run.takes) do if t.results and t.results[1] then imgs[#imgs+1] = t.results[1] end end
  return imgs
end

-- The frames of an animation made with loop = true. The last is the first again, so it goes.
function PL.loop(take)
  if not take.images or #take.images < 3 then error("that take has no animation", 0) end
  local imgs = {}
  for f = 1, #take.images - 1 do imgs[f] = take.images[f] end
  return imgs
end

-- An inpainted result, keeping the source for every pixel outside the mask.
function PL.masked(run, img)
  local out = run.ctx.image:clone()
  for p in run.ctx.mask:pixels() do
    if alpha(p()) > 0 then out:drawPixel(p.x, p.y, img:getPixel(p.x, p.y)) end
  end
  return out
end

-- Closes a run's work sprites without saving them. Only sprites PL.run made.
function PL.close(run)
  local n = 0
  for _, t in ipairs(run.takes) do
    if t.sprite and is_open(t.sprite) then t.sprite:close(); n = n + 1 end
    t.sprite = nil
  end
  return n .. " work sprites closed"
end

return PL
