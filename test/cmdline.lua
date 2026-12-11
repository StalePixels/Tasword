-- .TASWORD with a file name: the file is loaded at start as main menu L
-- loads it; a missing one shows "File not found", and EDIT goes on to the
-- editor with no text. Then a file renamed and erased in the browser, each
-- checked from the command line, and a NextZXOS error's message.
local pinesy = ...
local tw = dofile(os.getenv("TW_TEST") .. "/lib.lua")(pinesy)

local function srow(r)
  local t, s = tw.tiles(r, 0, 80, 80), {}
  for i = 1, 80 do s[i] = (t[i] >= 32 and t[i] < 127) and string.char(t[i]) or "?" end
  return table.concat(s)
end
local function shows(what, text)
  local all = {}
  for r = 0, 29 do all[#all + 1] = srow(r) end
  local s = table.concat(all, "|")
  return tw.check(what, s:find(text, 1, true) ~= nil, s)
end
local function first() return tw.lines()[1] end
-- Into BASIC, then a command line typed. The stack measurement ends at
-- the first: the next run has other pages.
local function restart(cmd)
  tw.stack_check()
  tw.chord("SYM", "a")
  tw.press("b")
  tw.wait(100)
  tw.basic(cmd)
end

tw.run(function()
  if not tw.check("editor ready: quoted long name", tw.ready(30000)) then
    for r = 0, 29 do tw.log("%2d |%s|", r, srow(r)) end
  end
  tw.eq("quoted long name loaded", first(), "Long name with spaces")
  restart(".TASWORD short.txt")
  tw.check("editor ready: short name", tw.ready(30000))
  tw.eq("short name loaded", first(), "Short name")
  restart(".TASWORD missing.txt")
  for _ = 1, 3000 do
    if srow(23):find("File not found", 1, true) then break end
    tw.wait(1)
  end
  shows("missing name: File not found", "File not found")
  tw.press("CAPS", "1")
  tw.check("missing name: the editor after EDIT", tw.ready(30000))
  tw.eq("missing name: no text", first() or "", "")

  -- Rename in the browser, short.txt to other.txt: the command line then
  -- loads other.txt.
  tw.chord("SYM", "a")
  tw.chord("n")
  tw.press("ENTER")
  tw.check("rename: the browser", tw.browser())
  tw.bkey("h")
  tw.btype("short.txt")
  tw.bkey("ENTER")
  tw.bkey("r")
  tw.bkey("CAPS", "1")
  tw.btype("other.txt")
  tw.bkey("ENTER")
  tw.bspace()
  restart(".TASWORD other.txt")
  tw.check("renamed: editor ready", tw.ready(30000))
  tw.eq("renamed: other.txt loaded", first(), "Short name")

  -- Erase other.txt in the browser: the command line then does not find
  -- it.
  tw.chord("SYM", "a")
  tw.chord("e")
  tw.press("ENTER")
  tw.check("erase: the browser", tw.browser())
  tw.bkey("h")
  tw.btype("other.txt")
  tw.bkey("ENTER")
  tw.bkey("e")
  tw.bkey("y")
  tw.bspace()
  restart(".TASWORD other.txt")
  for _ = 1, 3000 do
    if srow(23):find("File not found", 1, true) then break end
    tw.wait(1)
  end
  shows("erased: File not found", "File not found")
  tw.press("CAPS", "1")
  tw.check("erased: the editor after EDIT", tw.ready(30000))

  -- A NextZXOS error shows NextZXOS's own message (M_GETERR), not an
  -- error number: a save into a folder that is not there.
  tw.chord("SYM", "a")
  tw.chord("s")
  tw.press("ENTER")
  tw.check("save: the browser", tw.browser())
  tw.bspace()
  tw.type("nodir/x.txt")
  tw.enter()
  local msg = (srow(0):gsub(" +$", ""))
  tw.check("error: NextZXOS's message", msg ~= "" and not msg:find("^Error ") and not msg:find("%d"), msg)
  shows("error: then a key", "Press any key")
end)
