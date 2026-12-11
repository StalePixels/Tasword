-- The main menu and its screens: the menu with its boxes and menu
-- confirmation, save, view, rename, load and erase through the NextZXOS
-- file browser, block save, customise (P and L), the help changed with
-- unlock help, save Tasword, a drive picked in the browser, and into
-- BASIC (the dot command ends).
-- Checks read the screen of menus from the tilemap (80x32, rows 0-29)
-- and the program's variables.
local pinesy = ...
local tw = dofile(os.getenv("TW_TEST") .. "/lib.lua")(pinesy)

-- Row r of the screen of menus: characters, "#" for a line (a made tile of
-- kind 3), the character of a made tile with a line under it (kind 4).
local function srow(r)
  local t = tw.tiles(r, 0, 80, 80)
  local s = {}
  for i = 1, 80 do
    local c = t[i]
    if c >= 256 then
      local h = c - 256
      local kind = tw.mem(0x7C80 + h, 1):byte(1)
      c = kind == 4 and tw.mem(0x7C80 + 256 + h, 1):byte(1) or 0
      s[i] = kind == 3 and "#" or ((c >= 32 and c < 127) and string.char(c) or "?")
    else
      s[i] = (c >= 32 and c < 127) and string.char(c) or "?"
    end
  end
  return table.concat(s)
end

local function screen()
  local out = {}
  for r = 0, 29 do out[#out + 1] = srow(r) end
  return out
end

local function has(what, text, rows)
  local s = rows or screen()
  for r = 1, #s do
    if s[r]:find(text, 1, true) then return tw.check(what, true) end
  end
  for r = 1, #s do tw.log("%2d |%s|", r - 1, s[r]) end
  return tw.check(what, false, "no " .. text)
end

local function rowhas(what, r, text)
  local s = srow(r)
  return tw.check(what, s:find(text, 1, true) ~= nil, string.format("row %d is %q", r, s))
end

local function name(n)
  tw.type(n)
  tw.enter()
end

local function same(what, want)
  local got = tw.lines()
  while #got > 0 and got[#got] == "" do got[#got] = nil end
  local ok = #got == #want
  for i = 1, math.max(#got, #want) do
    if got[i] ~= want[i] then
      ok = false
      tw.log("%s line %d: %q, want %q", what, i, tostring(got[i]), tostring(want[i]))
    end
  end
  tw.check(what, ok)
end

-- What bank 5 held before the program started: the copies mem_start made
-- in own_page[2] and own_page[3] (BAK_PAGE0 in tw.h), read when start-up
-- writes the vector table.
local bak5, bak14
tw.at_start(function()
  local own = tw.mem(tw.sym("own_page") + 2, 2)
  bak5 = pinesy.ram_read(0x40000 + own:byte(1) * 0x2000, 0x2000)
    .. pinesy.ram_read(0x40000 + own:byte(2) * 0x2000, 0x2000)
end)

tw.run(function()
  tw.check("editor ready", tw.ready())
  tw.type("alpha beta")
  tw.enter()
  tw.type("gamma")
  tw.enter()

  -- The menu.
  tw.chord("SYM", "a")
  rowhas("menu title", 0, "TASWORD PLUS THREE")
  rowhas("menu P", 3, "Print text file       P")
  rowhas("menu B", 20, "into Basic            B")
  rowhas("menu counts", 24, "words")
  rowhas("menu drive", 24, "Drive C")
  tw.eq("menu box: left edge", srow(10):sub(25, 25), "#")
  tw.eq("menu box: right edge", srow(10):sub(56, 56), "#")
  tw.eq("menu box: top", srow(2):sub(31, 31), "#")
  tw.eq("menu box: line under D", srow(5):sub(31, 31), "#")

  -- Menu confirmation: DELETE picks again.
  tw.chord("s")
  rowhas("confirm row 24", 24, "press ENTER to confirm or")
  rowhas("confirm row 25", 25, "DELETE to change.")
  tw.chord("CAPS", "0")
  rowhas("DELETE: counts again", 24, "words")

  -- Save: the browser, into /tasword, SPACE there, then the name.
  tw.chord("s")
  tw.press("ENTER")
  tw.check("save: the browser", tw.browser())
  tw.bpick("tasword")
  tw.bspace()
  rowhas("save prompt", 19, "Name of text file for saving?")
  rowhas("save prompt: type the name", 26, "Type file name and press ENTER.")
  name("t1.txt")
  rowhas("save: menu again", 0, "TASWORD PLUS THREE")

  -- View: the browser opens in /tasword.
  tw.chord("v")
  tw.press("ENTER")
  tw.check("view: the browser", tw.browser())
  tw.bpath("t1.txt")
  tw.wait(50)
  rowhas("view: end", 4, "END OF FILE.")
  rowhas("view: title", 2, "View text file option")
  tw.check("view: file name", srow(3):lower():find("c:/tasword/t1.txt", 1, true) ~= nil, srow(3))
  tw.eq("view: screen row 27", (srow(27):gsub(" +$", "")), "alpha beta")
  tw.eq("view: screen row 28", (srow(28):gsub(" +$", "")), "gamma")
  tw.chord("SPACE")
  rowhas("view: menu again", 0, "TASWORD PLUS THREE")

  -- Rename t1 to t2 in the browser: R, EDIT to clear the name, the new one.
  tw.chord("n")
  tw.press("ENTER")
  tw.check("rename: the browser", tw.browser())
  tw.bkey("h")
  tw.btype("t1.txt")
  tw.bkey("ENTER")
  tw.bkey("r")
  tw.bkey("CAPS", "1")
  tw.btype("t2.txt")
  tw.bkey("ENTER")
  tw.bspace()
  rowhas("rename: menu again", 0, "TASWORD PLUS THREE")

  -- t1 is gone: the browser's search for it finds t2, which loads.
  tw.chord("l")
  tw.press("ENTER")
  tw.check("load: the browser", tw.browser())
  tw.bpath("t1.txt")
  tw.check("load: editor", tw.idle())
  tw.check("t1 gone: t2 picked", tw.mem(0x5000, 40):lower():find("c:/tasword/t2.txt", 1, true) == 1,
    tw.mem(0x5000, 40))
  same("load t2", { "alpha beta", "gamma" })

  -- Erase t2 in the browser: E, then Y to confirm. The folder is empty
  -- then: ENTER picks nothing, and SPACE goes back to the menu.
  tw.chord("SYM", "a")
  tw.chord("e")
  tw.press("ENTER")
  tw.check("erase: the browser", tw.browser())
  tw.bkey("h")
  tw.btype("t2.txt")
  tw.bkey("ENTER")
  tw.bkey("e")
  tw.bkey("y")
  tw.bspace()
  rowhas("erase: menu again", 0, "TASWORD PLUS THREE")
  tw.chord("l")
  tw.press("ENTER")
  tw.check("erased: the browser", tw.browser())
  tw.bkey("ENTER")
  tw.bspace()
  rowhas("erased: nothing picked, the menu again", 0, "TASWORD PLUS THREE")
  tw.chord("r")
  tw.enter()

  -- Block save: one, two, three marked, saved, loaded back.
  tw.ext("x")
  tw.chord("y")
  tw.type("zero")
  tw.enter()
  tw.ext("b")
  tw.chord("CAPS", "6")
  tw.type("one")
  tw.enter()
  tw.type("two")
  tw.ext("v")
  tw.chord("CAPS", "6")
  tw.chord("CAPS", "SYM")
  tw.press("s")
  tw.check("block save: the browser", tw.browser())
  tw.bspace()
  rowhas("block save prompt", 19, "Type in filename and press ENTER")
  rowhas("block save prompt, its second row", 20, "or press EDIT to quit")
  name("blk.txt")
  tw.check("block save: editor", tw.idle())
  tw.chord("SYM", "a")
  tw.chord("l")
  tw.press("ENTER")
  tw.check("block file: the browser", tw.browser())
  tw.bpath("blk.txt")
  tw.check("block file: editor", tw.idle())
  same("block file", { "one", "two" })

  -- Customise P.
  tw.chord("SYM", "a")
  tw.chord("c")
  tw.enter()
  rowhas("customise menu", 5, "Customisation menu")
  rowhas("customise P", 16, "Change program           P")
  tw.chord("p")
  tw.enter()
  rowhas("P list", 4, "Pen colour 1 (0)")
  rowhas("P left margin from 1", 10, "Left margin (1)")
  rowhas("P defaults", 27, "Press ENTER for defaults")
  tw.enter()                  -- pen 1
  tw.enter()                  -- pen 2
  tw.enter()                  -- paper
  tw.type("5") tw.enter()     -- border 1
  tw.enter()                  -- border 2
  tw.type("10") tw.enter()    -- cursor: below 32, so 0x8C
  tw.type("5") tw.enter()     -- left margin 5: column 4
  tw.type("60") tw.enter()    -- right margin
  tw.enter()                  -- data merge character
  tw.enter()                  -- file print character
  tw.type("2") tw.enter()     -- spaces after full stops
  tw.enter()                  -- print spooling
  tw.chord("n")               -- menu confirmation off
  tw.chord("y")               -- unlock help on
  tw.chord("CAPS", "3")       -- TRUE VIDEO: the rest as they are
  tw.eq("border 1", tw.rd8("set_border1"), 5)
  tw.eq("cursor", tw.rd8("set_cursor"), 0x8C)
  tw.eq("left margin", tw.rd8("set_lmargin"), 4)
  tw.eq("right margin", tw.rd8("set_rmargin"), 60)
  tw.eq("full stops", tw.rd8("set_fullstop"), 2)
  tw.eq("menu confirmation off", tw.rd8("fl76") & 2, 0)
  tw.eq("unlock help on", tw.rd8("fl76") & 1, 1)

  -- Customise L, with no confirmation now.
  rowhas("customise menu again", 5, "Customisation menu")
  tw.chord("l")
  rowhas("L list", 9, "No. text lines on page (50)")
  tw.enter()
  tw.enter()
  tw.type("60") tw.enter()
  tw.chord("CAPS", "3")
  tw.eq("page length", tw.rd8("set_pagelines"), 60)
  tw.chord("CAPS", "1")
  rowhas("customise: main menu", 0, "TASWORD PLUS THREE")

  -- With unlock help on, EXT 3 and EXT 4 change the first help row.
  tw.chord("r")
  tw.ext("3")
  tw.type("HELPTEST")
  tw.ext("4")
  -- The help text is in its own page, own_page[29] (HELP_PAGE in tw.h).
  local hp = tw.mem(tw.sym("own_page") + 29, 1):byte(1)
  tw.eq("help row changed", pinesy.ram_read(0x40000 + hp * 0x2000, 8), "HELPTEST")

  -- Save Tasword: the settings file, with the help; unlock help goes off.
  tw.chord("SYM", "a")
  tw.chord("t")
  rowhas("save Tasword", 5, "save Tasword option")
  tw.enter()
  rowhas("save Tasword: menu again", 0, "TASWORD PLUS THREE")
  tw.eq("unlock help off", tw.rd8("fl76") & 1, 0)
  tw.press("l")
  tw.check("settings file: the browser", tw.browser())
  tw.bkey("CAPS", "1")
  tw.bpath("sys/TASWORD.CFG")
  tw.check("settings file: editor", tw.idle())
  local l = table.concat(tw.lines(), "\n")
  tw.check("settings file: TWSE2", l:sub(1, 5) == "TWSE2", l:sub(1, 40))
  tw.check("settings file: the help", l:find("HELPTEST", 1, true) ~= nil)

  -- A drive in the browser: D shows the next drive, and SPACE leaves the
  -- browser with it as the current drive, which the menu shows.
  tw.chord("SYM", "a")
  tw.press("l")
  tw.check("drive: the browser", tw.browser())
  tw.bkey("d")
  tw.bspace()
  rowhas("drive: menu again", 0, "TASWORD PLUS THREE")
  tw.check("drive: another drive", not srow(24):find("Drive C", 1, true), srow(24))

  -- Page 14 as NextZXOS has it: its calls in the browser change it, and
  -- the program keeps it in own_page[4] while it runs.
  bak14 = pinesy.ram_read(0x40000 + tw.mem(tw.sym("own_page") + 4, 1):byte(1) * 0x2000, 0x2000)

  -- B, into BASIC: the dot command ends. When it frees its last page
  -- (sp_page_free reads own_page[29]), bank 5 (but 0x5B00-0x5CFF) holds
  -- again what it held before the program started, and page 14 what
  -- NextZXOS has in it. Then BASIC runs the
  -- command line takes the next line typed, POKE 65000,42 in bank 0.
  tw.stack_check()
  local last, done = tw.sym("own_page") + 29, false
  local space = manager.machine.devices[":maincpu"].spaces["program"]
  tw_btap = space:install_read_tap(last, last, "tw-end", function()
    if done then return end
    done = true
    local b5 = pinesy.ram_read(0x40000 + 10 * 0x2000, 0x4000)
    tw.check("into BASIC: bank 5 put back",
      b5:sub(1, 0x1B00) == bak5:sub(1, 0x1B00) and b5:sub(0x1D01) == bak5:sub(0x1D01))
    tw.check("into BASIC: page 14 put back", pinesy.ram_read(0x40000 + 14 * 0x2000, 0x2000) == bak14)
  end)
  tw.chord("SYM", "a")
  tw.press("b")
  tw.wait(200)
  tw.basic("POKE 65000,42")
  tw.wait(50)
  tw_btap:remove()
  tw.check("into BASIC: the program ended", done)
  tw.eq("into BASIC: the next BASIC line ran",
    pinesy.ram_read(0x40000 + 1 * 0x2000 + (65000 - 0xE000), 1):byte(1), 42)
end)
