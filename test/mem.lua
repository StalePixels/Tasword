-- The program keeps out of RAM pages that drivers hold: with TWHOG.DRV
-- holding pages 102-221 (test/twcap/mkhog.py), its own pages (own_page) and
-- the text store's (text_page) are others, and after typing and a spooled
-- print every page of TWHOG.DRV and of the capture driver still holds what
-- .install put there. The text store takes every page NextZXOS still has.
local pinesy = ...
local tw = dofile(os.getenv("TW_TEST") .. "/lib.lua")(pinesy)
local cap = dofile(os.getenv("TW_TEST") .. "/twcap.lua")(pinesy, tw)

-- The pages of TWHOG.DRV: page number to the index in its marker.
local function hog_pages()
  local t, n = {}, 0
  for p = 16, 223 do
    local ok, m = pcall(pinesy.ram_read, 0x40000 + p * 0x2000, 7)
    if ok and m:sub(1, 5) == "TWHOG" then
      t[p] = m:byte(6) | (m:byte(7) << 8)
      n = n + 1
    end
  end
  return t, n
end

tw.run(function()
  tw.check("editor ready", tw.ready())
  tw.check("capture driver found", cap.find())
  local hog, n = hog_pages()
  tw.eq("TWHOG pages", n, 120)
  -- own_page (ALL_PAGES in tw.h), and the pages NextZXOS gave the
  -- program's banks: the entries of the dotn page table that are not their
  -- own index.
  local own = { tw.mem(tw.sym("own_page"), 30):byte(1, 30) }
  tw.log("own_page %s", table.concat(own, " "))
  -- text_page: in bank 5 at 0x5414, text_npages of them.
  local nt = tw.rd8("text_npages")
  local txt = { tw.mem(0x5414, nt):byte(1, nt) }
  tw.log("text_page %s", table.concat(txt, " "))
  tw.check("text pages: at least 8", nt >= 8)
  for _, p in ipairs(txt) do own[#own + 1] = p end
  local banks = {}
  for p = 0, 43 do
    local v = tw.page(p)
    if v ~= p then banks[v] = p end
  end
  local seen = {}
  for i, p in ipairs(own) do
    tw.check(string.format("own_page[%d] = %d is not a TWHOG page", i - 1, p), hog[p] == nil)
    tw.check(string.format("own_page[%d] = %d is not a page of the program's banks", i - 1, p), banks[p] == nil)
    tw.check(string.format("own_page[%d] = %d is not used twice", i - 1, p), not seen[p])
    seen[p] = true
  end

  -- Text in every text page: long lines, then a spooled print.
  cap.spool_on()
  for _ = 1, 3 do
    tw.type("The quick brown fox jumps over the lazy dog. ")
  end
  tw.enter()
  tw.eq("typed", tw.lines()[1]:sub(1, 9), "The quick")
  tw.chord("SYM", "a")
  tw.chord("p")
  tw.chord("ENTER")
  tw.chord("CAPS", "3")
  cap.settle()
  tw.check("printed", cap.count() > 100)
  tw.chord("r")
  tw.chord("ENTER")

  -- Every page of TWHOG.DRV unchanged: the marker and its index, then
  -- zeros (.install erases a page before it preloads it).
  local bad = 0
  for p, idx in pairs(hog) do
    local s = pinesy.ram_read(0x40000 + p * 0x2000, 0x2000)
    if s:sub(1, 5) ~= "TWHOG" or (s:byte(6) | (s:byte(7) << 8)) ~= idx or s:sub(8):find("[^%z]") then
      bad = bad + 1
      if bad < 4 then tw.log("TWHOG page %d changed", p) end
    end
  end
  tw.eq("TWHOG pages unchanged", bad, 0)
end)
