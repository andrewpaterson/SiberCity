-- claude-bridge.lua - live control channel into THIS running Aseprite.
-- Part of aseprite-live-mcp, changed locally to use a small panel.
--
-- Run from File > Scripts (grant the script full trust when asked - it needs
-- localhost network access to reach the relay on 127.0.0.1). A one-line panel
-- shows the connection state; its Details button opens a second dialog with the
-- Aseprite + active-document info, the last few commands, a Pause toggle (reject
-- commands without disconnecting) and Stop. Closing Details leaves the bridge
-- running; closing the small panel stops it.
--
-- The relay sends Lua snippets over a local WebSocket; they execute HERE against
-- the live app - every open file (app.sprites), the active frame/layer/cel,
-- unsaved state included. The caller wraps its edits in app.transaction so each
-- edit is a single undo step (Ctrl+Z reverts it like any of your own actions).

if WebSocket == nil then
  app.alert("This Aseprite has no WebSocket support - the bridge needs Aseprite v1.3+.")
  return
end

local PORT = 9877
local execCount = 0
local errCount = 0
local paused = false
local stopped = false
local ws = nil
local heartbeat = nil
local logLines = { "", "", "" }
local dlg = nil      -- the small panel
local details = nil  -- the Details dialog, nil while closed

local function infoTexts()
  local ver = tostring(app.version)
  local s = app.activeSprite
  local doc = "none"
  if s then
    local name = tostring(s.filename):match("[^\\/]+$") or "untitled"
    doc = name .. " (" .. s.width .. "x" .. s.height .. ", " .. #s.frames .. "f)"
  end
  return "Aseprite " .. ver .. "   open docs: " .. #app.sprites, "Active: " .. doc
end

local function refreshDetails()
  if details == nil then return end
  local ase, doc = infoTexts()
  pcall(function()
    details:modify{ id = "aseinfo", text = ase }
    details:modify{ id = "docinfo", text = doc }
    details:modify{ id = "log1", text = logLines[1] or "" }
    details:modify{ id = "log2", text = logLines[2] or "" }
    details:modify{ id = "log3", text = logLines[3] or "" }
  end)
end

local function setStatus(text)
  pcall(function() dlg:modify{ id = "status", text = text } end)
end

local function countsStatus()
  if paused then return "paused" end
  return "connected - " .. execCount .. " run, " .. errCount .. " err"
end

local function pushLog(text)
  table.insert(logLines, 1, text)
  logLines[4] = nil
  refreshDetails()
end

local function stopBridge()
  if stopped then return end
  stopped = true
  if heartbeat then pcall(function() heartbeat:stop() end) end
  if ws then pcall(function() ws:close() end) end
  if details then
    local d = details
    details = nil
    pcall(function() d:close() end)
  end
  pcall(function() dlg:close() end)
end

local function handle(msg)
  local nl = msg:find("\n", 1, true)
  if not nl then return end
  local id   = msg:sub(1, nl - 1)
  local code = msg:sub(nl + 1)

  if paused then
    ws:sendText(id .. "\nERR\nbridge paused by user")
    pushLog("- (paused, rejected)")
    return
  end

  local fn, compileErr = load(code, "claude")
  if not fn then
    ws:sendText(id .. "\nERR\ncompile: " .. tostring(compileErr))
    return
  end

  local ok, res = pcall(fn)
  execCount = execCount + 1
  if ok then
    ws:sendText(id .. "\nOK\n" .. (res == nil and "" or tostring(res)))
    pushLog("#" .. execCount .. " ok")
  else
    errCount = errCount + 1
    ws:sendText(id .. "\nERR\n" .. tostring(res))
    pushLog("#" .. execCount .. " ERR: " .. tostring(res):sub(1, 40))
  end

  setStatus(countsStatus())
  app.refresh()
end

local function openDetails()
  if details ~= nil then return end
  local ase, doc = infoTexts()
  local d = Dialog{
    title = "Claude Bridge Details",
    onclose = function() details = nil end,
  }
  d:label{ id = "aseinfo", label = "", text = ase .. "          " }
  d:newrow()
  d:label{ id = "docinfo", label = "", text = doc }
  d:separator{ text = "Recent activity" }
  d:label{ id = "log1", label = "", text = logLines[1] or "" }
  d:newrow()
  d:label{ id = "log2", label = "", text = logLines[2] or "" }
  d:newrow()
  d:label{ id = "log3", label = "", text = logLines[3] or "" }
  d:separator()
  d:check{
    id = "pause", text = "Pause (reject commands, stay connected)", selected = paused,
    onclick = function()
      paused = d.data.pause
      setStatus(countsStatus())
    end,
  }
  d:button{ text = "Stop bridge", onclick = stopBridge }
  d:button{ text = "Close", onclick = function() d:close() end }
  details = d
  d:show{ wait = false }
end

-- NOTE: the callback is `onreceive(messageType, data)` per the official API
-- (docs: aseprite/api websocket.md) - NOT per-type callbacks. An `onreceivetext`
-- param is SILENTLY IGNORED (sends work, receives vanish) - do not "fix" this.
ws = WebSocket{
  url = "ws://127.0.0.1:" .. PORT,
  deflate = false,
  onreceive = function(mt, data)
    if mt == WebSocketMessageType.TEXT then
      local ok, err = pcall(handle, data)
      if not ok and ws then
        pcall(function() ws:sendText("__handler__\nERR\n" .. tostring(err)) end)
      end
    elseif mt == WebSocketMessageType.OPEN then
      setStatus(countsStatus())
      refreshDetails()
    elseif mt == WebSocketMessageType.CLOSE then
      if not stopped then setStatus("disconnected - retrying") end
    end
  end,
}

-- Heartbeat: Aseprite only dispatches websocket callbacks while its event loop is
-- awake; an idle/unfocused editor starves them. A ticking Timer keeps the loop
-- pumping so the bridge responds even when Aseprite is in the background.
-- Every ~5s it also sends a beacon frame + refreshes the Details dialog.
local ticks = 0
if Timer ~= nil then
  heartbeat = Timer{
    interval = 0.15,
    ontick = function()
      ticks = ticks + 1
      if ticks % 33 == 1 and ws ~= nil then
        pcall(function() ws:sendText("__beacon__\nOK\nlua alive, ticks=" .. ticks) end)
        refreshDetails()
      end
    end,
  }
end

dlg = Dialog{ title = "Claude", onclose = stopBridge }
-- The long first text sets the label's width, so later status texts are not clipped.
dlg:label{ id = "status", text = "connected - 9999 run, 999 err" }
dlg:button{ text = "Details", onclick = openDetails }
dlg:show{ wait = false }
setStatus("connecting")

-- Move the small panel to the bottom-right corner, clear of the status bar.
pcall(function()
  local b = dlg.bounds
  local w = app.window
  local x = math.max(0, w.width - b.width - 8)
  local y = math.max(0, w.height - b.height - 40)
  dlg.bounds = Rectangle(x, y, b.width, b.height)
end)

ws:connect()
if heartbeat then heartbeat:start() end
if heartbeat == nil then setStatus("connecting (keep Aseprite focused)") end
