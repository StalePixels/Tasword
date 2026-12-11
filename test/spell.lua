-- Tas-Spell's test steps (test/spell.py runs them): each case of
-- test/spellcases.txt as the original ran it in the simulator (spellsim.py,
-- $TW_SPELL). At each key Tas-Spell waits for, what the screen shows (its
-- rows' words, in order) and check word's suggestions with their scores
-- must be what the original had; then
-- the case's key is pressed. Printed bytes go to the capture driver.
local pinesy = ...
local tw = dofile(os.getenv("TW_TEST") .. "/lib.lua")(pinesy)
local cap = dofile(os.getenv("TW_TEST") .. "/twcap.lua")(pinesy, tw)
local cases = dofile(os.getenv("TW_SPELL"))

-- spell.h: SH->spw at 0x7C41 + 35; SW->f264 at 0x4000 + 24, 250 bytes
-- with the scores.
local SPW, SUGG = 0x7C64, 0x4018

-- What a screen shows: its rows that are not blank, top to bottom, each
-- as its words (runs of characters between spaces) with one space between.
-- The positions are not compared: the port spreads Tas-Spell's 32x24
-- screen over the 80x30 screen of menus (src/spell/core.c).
local function words(row)
  local t = {}
  for w in row:gmatch("[^ ]+") do t[#t + 1] = w end
  return table.concat(t, " ")
end
local function shown(rows)
  local out = {}
  for _, r in ipairs(rows) do
    local w = words(r)
    if w ~= "" then out[#out + 1] = w end
  end
  return out
end

-- The port's screen: rows 0-29 of the 80-column tilemap.
local function screen()
  local rows = {}
  for r = 0, 29 do
    local t, s = tw.tiles(r, 0, 80, 80), {}
    for i = 1, 80 do s[i] = t[i] < 256 and string.char(t[i]) or "?" end
    rows[#rows + 1] = table.concat(s)
  end
  return shown(rows)
end

-- The original's screen as spellsim.py writes it: 24 rows of 32 cells, a
-- 32-column character and 0xFF, or the two 64-column characters of the
-- cell.
local function orig(sc)
  local rows = {}
  for r = 1, 24 do
    local s = {}
    local row = sc.rows[r]
    for i = 1, #row, 2 do
      local a, b = row:sub(i, i), row:byte(i + 1)
      s[#s + 1] = b == 0xFF and a or (a .. string.char(b))
    end
    rows[#rows + 1] = table.concat(s)
  end
  return shown(rows)
end

local function show(row)
  return (row:gsub("[%c\128-\255]", "~"))
end

-- Until Tas-Spell waits for a key and none is queued.
local function waiting(limit)
  local qn, kr = tw.sym("keys_c__keyq_n"), tw.sym("key_ready")
  for _ = 1, limit or 30000 do
    coroutine.yield()
    if tw.mem(SPW, 1):byte(1) == 1 and tw.mem(kr, 1):byte(1) == 0 and tw.mem(qn, 1):byte(1) == 0 then
      tw.wait(2)
      if tw.mem(SPW, 1):byte(1) == 1 then return true end
    end
  end
  return false
end

local function key(chord)
  tw.press(table.unpack(chord))
  tw.wait(7)
end

local function compare(what, sc, extw)
  local got, want, ok = screen(), orig(sc), true
  for r = 1, math.max(#got, #want) do
    if got[r] ~= want[r] then
      ok = false
      tw.log("%s line %d: port   |%s|", what, r, show(got[r] or ""))
      tw.log("%s line %d: orig   |%s|", what, r, show(want[r] or ""))
    end
  end
  tw.check(what .. ": what the screen shows", ok)
  if not extw and tw.mem(SUGG, 250) ~= sc.sugg then
    tw.check(what .. ": suggestions and scores", false)
  end
end

-- Main menu N from the editor: a file of /tasword, the folder TASWORD
-- starts in, renamed in the browser. The main menu follows.
local function rename(from, to)
  tw.chord("SYM", "a")
  tw.chord("n")
  tw.press("ENTER")
  tw.check("rename " .. from .. ": the browser", tw.browser())
  tw.bkey("h")
  tw.btype(from)
  tw.bkey("ENTER")
  tw.bkey("r")
  tw.bkey("CAPS", "1")
  tw.btype(to)
  tw.bkey("ENTER")
  tw.bspace()
end

local function at_menu()
  for _ = 1, 30000 do
    coroutine.yield()
    local t = tw.tiles(0, 0, 80, 80)
    local s = {}
    for i = 1, 80 do s[i] = t[i] < 128 and string.char(t[i]) or "?" end
    if table.concat(s):find("TASWORD PLUS THREE", 1, true) then return true end
  end
  return false
end

-- C at the user dictionary's menu: screen i takes C alone, after U at the
-- screen before it.
local function user_change(c, i)
  local sc, before = c.screens[i], c.screens[i - 1]
  local function only(s, k) return s and #s.chords == 1 and s.chords[1][1] == k and #s.chords[1] == 1 end
  return only(sc, "c") and only(before, "u")
end

-- The name the original was given from screen i on, up to ENTER.
local function typed_name(screens, i)
  local t = {}
  for j = i, #screens do
    for _, ch in ipairs(screens[j].chords) do
      if ch[1] == "ENTER" then return table.concat(t) end
      if ch[1] == "SYM" and ch[2] == "m" then t[#t + 1] = "."
      elseif ch[1] == "CAPS" then t[#t + 1] = ch[2]:upper()
      else t[#t + 1] = ch[1] end
    end
  end
  return table.concat(t)
end

-- A user dictionary of the case that is in the folder before it runs.
local function in_folder(c, name)
  for _, u in ipairs(c.users) do
    if u.name:upper() == name:upper() and u.before then return true end
  end
  return false
end

-- TC4's user dictionary name (tc4name in src/spell/dict.c, in bank 5 at
-- 0x5690) set to "USER.DCT", as TC4.BIN has it. The simulator loads
-- TC4.BIN for each extw case (spellsim.py, run_extw); in one run of the
-- port the name is the one the last Tas-Spell session left there.
local prog = manager.machine.devices[":maincpu"].spaces["program"]
local function tc4_fresh()
  local name = "USER.DCT\xFF"
  for i = 1, #name do prog:write_u8(0x5690 + i - 1, name:byte(i)) end
end

tw.run(function()
  tw.check("editor ready", tw.ready())
  tw.check("capture driver", cap.find())
  for _, c in ipairs(cases) do
    tw.log("case %s", c.name)
    -- The text cleared, then typed or loaded.
    tw.ext("x")
    tw.chord("y")
    if c.text ~= "" then tw.type(c.text) end
    if c.file then
      tw.chord("SYM", "a")
      tw.chord("l")
      tw.press("ENTER")
      tw.check(c.name .. ": load: the browser", tw.browser())
      tw.bpath(c.file)
    end
    for _, n in ipairs(c.nodict) do
      rename(n, "NO" .. n:sub(-4))
      tw.chord("r")
      tw.enter()
    end
    cap.buf = ""
    if c.extw then
      tc4_fresh()
      for _, ch in ipairs(c.extkeys) do tw.chord(table.unpack(ch)) end
      tw.chord("CAPS", "SYM")
      tw.press("w")
      tw.wait(7)
    else
      tw.chord("SYM", "a")
      tw.chord("k")
      tw.press("ENTER")
      tw.wait(7)
    end
    local done, skip = true, false
    for i, sc in ipairs(c.screens) do
      local what = string.format("%s %d", c.name, i)
      if sc.where == "exit" then break end
      -- The original's screens of a name typed after C, which the port's
      -- browser takes the place of, up to the one that ENTER ends.
      if skip then
        for _, ch in ipairs(sc.chords) do
          if ch[1] == "ENTER" then skip = false end
        end
        goto next_screen
      end
      if sc.where == "rom error" then
        -- 0xAC45 stops in the ROM's error B; the port shows the message at
        -- the top and waits for a key.
        tw.check(what .. ": waits for a key", waiting())
        local row = screen()[1] or ""
        tw.check(what .. ": DICTION.ARY message", show(row):find("Diction.ary not found", 1, true) == 1, show(row))
        key({ "ENTER" })
        break
      end
      if not tw.check(what .. ": waits for a key", waiting()) then
        done = false
        break
      end
      compare(what, sc, c.extw)
      if user_change(c, i) then
        -- C at the user dictionary's menu: the browser. A dictionary that
        -- is in the folder is picked there; for another, SPACE, and the
        -- port asks for the name as the original does.
        local name = typed_name(c.screens, i + 1)
        key({ "c" })
        tw.check(what .. ": the browser", tw.browser())
        if in_folder(c, name) then
          tw.bpick(name)
          tw.browser_gone()
          skip = true
        else
          tw.bkey("SPACE")
          tw.browser_gone()
        end
      else
        for _, ch in ipairs(sc.chords) do key(ch) end
      end
      ::next_screen::
    end
    tw.eq(c.name .. ": printed", cap.buf, c.lpt)
    if c.extw then
      tw.idle()
      local b = tw.mem(0x5550 + (c.banner == "found" and 4 or 5) * 25, 25)
      local ruler = tw.mem(0x4000 + 28 * 128, 128)
      tw.check(c.name .. ": banner " .. c.banner, ruler:find(b, 1, true) ~= nil,
        (ruler:gsub("[%c\128-\255]", "~")))
      -- The banner takes the next key.
      tw.chord("CAPS", "5")
    elseif done then
      tw.check(c.name .. ": main menu again", at_menu())
      tw.chord("r")
      tw.enter()
    end
    for _, n in ipairs(c.nodict) do
      rename("NO" .. n:sub(-4), n)
      tw.chord("r")
      tw.enter()
    end
    if not done then break end
  end
end)
