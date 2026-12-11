-- 0x5B00-0x5CFF belongs to the ROM and NextZXOS. From the moment the
-- program's start-up sets the interrupt vector table (keys_init, before
-- the settings file is read) to the end of a save, a rename, save Tasword
-- and a print, the area keeps what NextZXOS left there, except the system
-- variables of the ROM keyboard routine (keys.c), which the check ignores.
-- Save and rename show the NextZXOS file browser, which is NextZXOS's own
-- and changes the area: what it leaves there when it ends is what the
-- area keeps from then on.
local pinesy = ...
local tw = dofile(os.getenv("TW_TEST") .. "/lib.lua")(pinesy)
local cap = dofile(os.getenv("TW_TEST") .. "/twcap.lua")(pinesy, tw)

-- Bytes that may change, with the system variable each one is.
local ignored = {}
local function ignore(a, n, name)
  for i = 0, n - 1 do ignored[a + i] = name end
end
ignore(0x5C00, 8, "KSTATE")         -- the ROM keyboard routine
ignore(0x5C08, 1, "LAST_K")
ignore(0x5C09, 1, "REPDEL")         -- keys_init
ignore(0x5C0A, 1, "REPPER")         -- keys_init, the editor
ignore(0x5C3B, 1, "FLAGS")
ignore(0x5C41, 1, "MODE")
ignore(0x5C6A, 1, "FLAGS2")

-- The copy, when start-up sets the interrupt vector table (lib.lua).
local ref
tw.at_start(function() ref = tw.mem(0x5B00, 0x200) end)

local function compare(what)
  local now = tw.mem(0x5B00, 0x200)
  local bad = {}
  for i = 1, 0x200 do
    local a = 0x5B00 + i - 1
    if not ignored[a] and now:byte(i) ~= ref:byte(i) then
      bad[#bad + 1] = string.format("%04X %02X>%02X", a, ref:byte(i), now:byte(i))
    end
  end
  tw.check(what .. ": 0x5B00-0x5CFF unchanged", #bad == 0, table.concat(bad, " ", 1, math.min(#bad, 24)))
end

-- Row r of the screen of menus (40x32 tilemap, the 32x24 screen at row 3,
-- column 4), as menu.lua reads it.
local function srow(r)
  local t = tw.tiles(r, 0, 80, 80)
  local s = {}
  for i = 1, 80 do
    local c = t[i]
    s[i] = (c >= 32 and c < 127) and string.char(c) or (c >= 256 and "#" or "?")
  end
  return table.concat(s)
end

local function rowhas(what, r, text)
  local s = srow(r)
  return tw.check(what, s:find(text, 1, true) ~= nil, string.format("row %d is %q", r, s))
end

local function name(n)
  tw.type(n)
  tw.enter()
end

-- The end of the browser: the area as NextZXOS leaves it.
local function browser_end()
  tw.browser_gone()
  ref = tw.mem(0x5B00, 0x200)
end

tw.run(function()
  tw.check("editor ready", tw.ready())
  tw.check("start-up copy taken", ref ~= nil)
  if not ref then return end
  compare("start-up")
  tw.check("capture driver found", cap.find())
  tw.type("alpha beta")
  tw.enter()

  -- Save: SPACE in the browser, then the name.
  tw.chord("SYM", "a")
  tw.chord("s")
  tw.press("ENTER")
  tw.check("save: the browser", tw.browser())
  tw.bkey("SPACE")
  browser_end()
  tw.idle()
  rowhas("save prompt", 19, "Name of text file for saving?")
  name("/tasword/s1.txt")
  rowhas("save: menu again", 0, "TASWORD PLUS THREE")
  compare("browser and save")

  -- Rename s1 to s2 in the browser.
  tw.chord("n")
  tw.press("ENTER")
  tw.check("rename: the browser", tw.browser())
  tw.bpick("tasword")
  tw.bkey("h")
  tw.btype("s1.txt")
  tw.bkey("ENTER")
  tw.bkey("r")
  tw.bkey("CAPS", "1")
  tw.btype("s2.txt")
  tw.bkey("ENTER")
  tw.bkey("SPACE")
  browser_end()
  tw.idle()
  rowhas("rename: menu again", 0, "TASWORD PLUS THREE")
  compare("rename")

  -- Save Tasword.
  tw.chord("t")
  tw.enter()
  rowhas("save Tasword", 5, "save Tasword option")
  tw.enter()
  rowhas("save Tasword: menu again", 0, "TASWORD PLUS THREE")
  compare("save Tasword")

  -- Print the text.
  tw.chord("p")
  tw.chord("ENTER")
  tw.chord("CAPS", "3")
  cap.settle()
  tw.check("printed", cap.count() > 0)
  tw.chord("r")
  tw.chord("ENTER")
  compare("print")
end)
