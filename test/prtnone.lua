-- Printing with no "P" driver installed: P and D say so after the print
-- options, a key goes back to the main menu, and the text is unchanged.
local pinesy = ...
local tw = dofile(os.getenv("TW_TEST") .. "/lib.lua")(pinesy)

local function srow(r)
  local t = tw.tiles(r, 0, 80, 80)
  local s = {}
  for i = 1, 80 do
    local c = t[i]
    s[i] = (c >= 32 and c < 127) and string.char(c) or "?"
  end
  return table.concat(s)
end

local function rowhas(what, r, text)
  local s = srow(r)
  return tw.check(what, s:find(text, 1, true) ~= nil, string.format("row %d is %q", r, s))
end

tw.run(function()
  tw.check("editor ready", tw.ready())
  tw.type("Hello")
  for _, key in ipairs({ "p", "d" }) do
    tw.chord("SYM", "a")
    tw.chord(key)
    tw.chord("ENTER")
    rowhas(key .. ": print options", 4, "start at line")
    tw.chord("CAPS", "3")       -- TRUE VIDEO: print now
    rowhas(key .. ": no driver", 0, "No printer driver")
    rowhas(key .. ": any key", 1, "Press any key")
    tw.chord("SPACE")
    rowhas(key .. ": the menu again", 0, "TASWORD")
    tw.chord("r")
    tw.chord("ENTER")
    tw.eq(key .. ": the text", tw.lines()[1], "Hello")
  end
end)
