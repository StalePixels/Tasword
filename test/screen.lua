-- The screen and the keys that move the window: the tilemap in the 80- and
-- 40-column modes, panning, the help area and the help page, the page-break
-- line, goto line and page, scrolling, pages, CAPS LOCK and extend mode.
-- What is checked is the tilemap and the editor's variables; where the
-- port's 21 text rows change a number, the original's rule is applied to 21.
local pinesy = ...
local tw = dofile(os.getenv("TW_TEST") .. "/lib.lua")(pinesy)
local regs = manager.machine.devices[":regs_map"].spaces["program"]

local function reg(n) return regs:read_u8(n) end
local function line() return tw.rd32("topline") + tw.rd8("currow") end
local function text()
  local l = tw.lines()
  while #l > 0 and l[#l] == "" do l[#l] = nil end
  return table.concat(l, "|")
end
local function str(t, from, n)
  local s = {}
  for i = from, from + n - 1 do s[#s + 1] = string.char(t[i] & 0xFF) end
  return table.concat(s)
end
local function rowchars(r, cols) return tw.tiles(r, 0, cols, cols) end
local function tiledef(base, t) return pinesy.ram_read(0x40000 + 14 * 0x2000 + base + t * 8, 8) end
local font4 = function(c) return tw.mem(0x7400 + c * 8, 8) end
-- The help text: 36 rows of 80 in its own page, own_page[29] (HELP_PAGE).
local function help(row, n)
  local hp = tw.mem(tw.sym("own_page") + 29, 1):byte(1)
  return pinesy.ram_read(0x40000 + hp * 0x2000 + row * 80, n)
end

tw.run(function()
  tw.check("editor ready", tw.ready())

  -- 80 columns: help rows, bar, ruler and status line, in rows 0-29 with
  -- the tilemap one text line down (Y offset 0xF8); rows 30 and 31 blank.
  tw.eq("tilemap control, 80x32", reg(0x6B), 0xCA)
  tw.eq("tilemap Y offset", reg(0x31), 0xF8)
  -- The font: tile n is glyph n of the CP437 font (build/gen/font.bin) for
  -- a letter and a box line code, in both column modes.
  local font = io.open(os.getenv("TW_TEST") .. "/../build/gen/font.bin", "rb"):read("a")
  for _, c in ipairs({ 0x41, 0x67, 0xC4 }) do
    tw.eq(string.format("font: tile %02X, 80 columns", c), tiledef(0x0000, c), font:sub(c * 8 + 1, c * 8 + 8))
    tw.eq(string.format("font: tile %02X, 40 columns", c), tiledef(0x1000, c), font:sub(c * 8 + 1, c * 8 + 8))
  end
  -- Tasword's box code 0x83 (the help's lines) is CP437's line 0xC4.
  tw.eq("font: Tasword's 0x83 is CP437 0xC4", tiledef(0x0000, 0x83), font:sub(0xC4 * 8 + 1, 0xC4 * 8 + 8))
  -- Text pixels show: the global transparent colour (NextReg 0x14), which
  -- the text mode compares its pixels with, is not the ink or the paper.
  tw.check("transparent colour is not the ink", reg(0x14) ~= tw.rd8("pal_ink"),
    string.format("0x14 = %02X, ink %02X", reg(0x14), tw.rd8("pal_ink")))
  tw.check("transparent colour is not the paper", reg(0x14) ~= tw.rd8("pal_paper"),
    string.format("0x14 = %02X, paper %02X", reg(0x14), tw.rd8("pal_paper")))
  tw.eq("rows 30 and 31 blank", str(tw.tiles(30, 0, 160, 80), 1, 160), string.rep(" ", 160))
  local t = rowchars(0, 80)
  tw.eq("help row 0, 80 columns", str(t, 1, 80), help(0, 80))
  tw.eq("help row 5, 80 columns", str(rowchars(5, 80), 1, 80), help(5, 80))
  tw.eq("bar row, 80 columns", str(rowchars(6, 80), 1, 80), tw.row(6):sub(1, 80))
  tw.check("bar row: no blank columns", not tw.row(6):sub(1, 80):find(" ", 1, true))
  local st = rowchars(29, 80)
  tw.check("status row", str(st, 1, 64):find("Line", 1, true) ~= nil, str(st, 1, 64))

  -- Panning over a 128-column line.
  for _ = 1, 127 do tw.chord("CAPS", "8") end
  tw.ext("SYM", "9")
  tw.eq("right margin", tw.rd8("rmargin"), 128)
  tw.ext("CAPS", "5")
  tw.type(string.rep("abcdefghij", 10))
  tw.eq("cursor column", tw.rd8("curcol"), 100)
  tw.eq("pan in 80 columns", tw.rd8("pan80"), 21)
  -- the last cell is the cursor's, blinking
  tw.eq("panned row", str(rowchars(7, 80), 1, 79), tw.row(7):sub(22, 100))

  -- 40 columns.
  tw.ext("SYM", "c")
  tw.eq("tilemap control, 40x32", reg(0x6B), 0x8A)
  tw.eq("rows 30 and 31 blank, 40", str(tw.tiles(30, 0, 80, 40), 1, 80), string.rep(" ", 80))
  tw.eq("pan in 40 columns", tw.rd8("pan40"), 61)
  tw.eq("panned row, 40", str(rowchars(7, 40), 1, 39), tw.row(7):sub(62, 100))
  -- The help in 40 columns: each page in two halves of six rows of 40
  -- (HELP40_OFS in HELP_PAGE), one character to a cell, readable text.
  local function help40(row)
    local hp = tw.mem(tw.sym("own_page") + 29, 1):byte(1)
    return pinesy.ram_read(0x40000 + hp * 0x2000 + 36 * 80 + row * 40, 40)
  end
  local function helprows40()
    local t = {}
    for r = 0, 5 do t[#t + 1] = str(rowchars(r, 40), 1, 40) end
    return t
  end
  local rows = helprows40()
  for r = 0, 5 do tw.eq("40 columns: help row " .. r, rows[r + 1], help40(r)) end
  tw.check("40 columns: help text, first half", rows[2]:find("start of text", 1, true) ~= nil
    and rows[2]:find("scroll up", 1, true) ~= nil, rows[2])
  tw.chord("CAPS", "4")       -- INV VIDEO: the second half
  rows = helprows40()
  tw.check("40 columns: help text, second half", rows[2]:find("goto line", 1, true) ~= nil, rows[2])
  tw.chord("CAPS", "4")       -- the next page
  rows = helprows40()
  tw.check("40 columns: help text, next page", rows[2]:find("set left margin", 1, true) ~= nil, rows[2])
  tw.chord("CAPS", "3")
  tw.chord("CAPS", "3")       -- TRUE VIDEO twice: back to the first
  rows = helprows40()
  tw.check("40 columns: help text, back", rows[2]:find("start of text", 1, true) ~= nil, rows[2])
  -- The bar: one of the two bars of 40, plain characters.
  tw.eq("40 columns: help bar", str(rowchars(6, 40), 1, 40), tw.mem(0x5790, 40))
  tw.ext("SYM", "c")
  tw.eq("back to 80x32", reg(0x6B), 0xCA)
  tw.ext("SYM", "0")

  -- Help area off and on.
  tw.chord("ENTER")
  tw.type("second line")
  local before = text()
  tw.ext("1")
  tw.eq("help off: rows", tw.rd8("winrows"), 28)
  tw.eq("help off: wintop", tw.rd16("wintop"), 0x4000)
  tw.eq("help off: text kept", text(), before)
  tw.ext("1")
  tw.eq("help on: rows", tw.rd8("winrows"), 21)
  tw.eq("help on: wintop", tw.rd16("wintop"), 0x4380)

  -- The help page: EDIT, EDIT for its second half, ENTER back.
  -- 28 of the 36 rows: rows 0-27, then rows 8-35.
  tw.chord("CAPS", "1")
  tw.eq("help page row 0", str(rowchars(0, 80), 1, 80), help(0, 80))
  tw.eq("help page row 27", str(rowchars(27, 80), 1, 80), help(27, 80))
  tw.chord("CAPS", "1")
  tw.eq("help page, second half: row 0", str(rowchars(0, 80), 1, 80), help(8, 80))
  tw.eq("help page, second half: row 27", str(rowchars(27, 80), 1, 80), help(35, 80))
  tw.chord("ENTER")
  tw.eq("help page left", text(), before)

  -- 60 lines, then goto line, the page-break line, scrolling and pages.
  tw.ext("x") tw.chord("y")
  for i = 1, 60 do tw.type(tostring(i)) tw.enter() end
  tw.ext("l") tw.type("40") tw.enter()
  tw.eq("goto line 40: line", line(), 39)
  tw.eq("goto line 40: row", tw.rd8("currow"), 10)
  tw.eq("goto line 40: text", tw.rowtext(7 + 10), "40")
  tw.ext("SYM", "b")
  tw.eq("page-break display on", tw.rd8("pgbrk"), 1)
  local pr = 7 + 50 - tw.rd32("topline") - 1
  local cells = tw.tiles(pr, 0, 2, 80)
  tw.check("page-break row has made tiles", cells[1] >= 256, tostring(cells[1]))
  if cells[1] >= 256 then
    local def = tiledef(0x0800, cells[1] - 256)
    tw.eq("dotted bottom row", def:byte(8), 0xCC)
  end
  tw.ext("SYM", "b")
  tw.ext("p") tw.type("2") tw.enter()
  tw.eq("goto page 2", line(), 50)
  local top, row = tw.rd32("topline"), tw.rd8("currow")
  tw.chord("SYM", "g")
  tw.eq("scroll up: top", tw.rd32("topline"), top - 1)
  tw.eq("scroll up: same line", line(), 50)
  tw.chord("SYM", "f")
  tw.eq("scroll down: top", tw.rd32("topline"), top)
  tw.ext("g")
  tw.eq("fast up: top", tw.rd32("topline"), top - 21)
  tw.chord("CAPS", "SYM") -- extend stays on after EXT G; this ends it
  tw.ext("f")
  tw.eq("fast down: top", tw.rd32("topline"), top)
  tw.chord("CAPS", "SYM")
  tw.ext("q")
  tw.eq("start of page", line(), 50)
  tw.chord("CAPS", "6")
  tw.ext("q")
  tw.eq("start of page from below", line(), 50)
  tw.ext("a")
  tw.eq("next page", line(), 100)
  tw.chord("CAPS", "SYM")

  -- CAPS LOCK makes the status line capitals; EXTEND flashes it.
  tw.chord("CAPS", "2")
  tw.check("caps lock status", str(rowchars(29, 80), 1, 64):find("LINE", 1, true) ~= nil)
  tw.chord("CAPS", "2")
  tw.chord("CAPS", "SYM")
  tw.eq("extend mode flash", tw.rd8("flash_rows") & 2, 2)
  tw.chord("CAPS", "SYM")
  tw.eq("extend mode off", tw.rd8("flash_rows") & 2, 0)
end)
