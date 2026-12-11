-- The file test's steps (test/files.py runs it): each of the original's text
-- files from /tasword/orig is loaded through the main menu, picked in the
-- NextZXOS file browser, its lines are checked, and it is saved to
-- /tasword/out, the folder picked in the browser and the name typed;
-- TEXT2.TXT is merged into TEXT1.TXT at its fourth line; TEXT1.TXT is
-- saved a second time (the first becomes TEXT1.BAK); the headerless
-- PLAIN.TXT is loaded and checked.
local pinesy = ...
local tw = dofile(os.getenv("TW_TEST") .. "/lib.lua")(pinesy)
local expect = dofile(os.getenv("TW_FILES"))

local function strip(lines)
  while #lines > 0 and lines[#lines] == "" do lines[#lines] = nil end
  return lines
end

local function same(what, want)
  local got = strip(tw.lines())
  local ok = #got == #want
  for i = 1, math.max(#got, #want) do
    if got[i] ~= want[i] then
      ok = false
      tw.log("%s line %d: port %q, file %q", what, i, tostring(got[i]), tostring(want[i]))
    end
  end
  tw.check(what .. ": " .. #want .. " lines", ok)
end

-- The browser opens in the current folder, which each step leaves where
-- it went: at first the root, then /tasword/orig or /tasword/out.
local cur = "root"
local function to(dir)
  if cur == "root" then
    tw.bpick("tasword")
  elseif cur ~= dir then
    tw.bkey("CAPS", "1")
  end
  if cur ~= dir then tw.bpick(dir) end
  cur = dir
end

-- Main menu L or M: the file picked in /tasword/orig.
local function load(key, name)
  tw.chord("SYM", "a")
  tw.chord(key)
  tw.press("ENTER")
  tw.check(key .. " " .. name .. ": the browser", tw.browser())
  to("orig")
  tw.bpath(name)
end

-- Main menu S: SPACE in /tasword/out, then the name; R back to the text.
local function save(name)
  tw.chord("SYM", "a")
  tw.chord("s")
  tw.press("ENTER")
  tw.check("save " .. name .. ": the browser", tw.browser())
  to("out")
  tw.bspace()
  tw.type(name)
  tw.enter()
  tw.chord("r")
  tw.enter()
end

tw.run(function()
  tw.check("editor ready", tw.ready())
  for _, f in ipairs(expect) do
    load("l", f.name)
    same("load " .. f.name, f.lines)
    if f.name ~= "PLAIN.TXT" then save(f.name) end
  end
  load("l", "TEXT1.TXT")
  save("TEXT1.TXT")
  tw.chord("CAPS", "6")
  tw.chord("CAPS", "6")
  tw.chord("CAPS", "6")
  load("m", "TEXT2.TXT")
  same("merge TEXT2.TXT into TEXT1.TXT", expect.merge)
end)
