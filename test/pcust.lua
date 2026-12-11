-- Customise I, T and the printing entries of P: the printer table and
-- the settings they change, a print through the changed table compared
-- with the original's (prtsim.py, the case of pcustcases.txt in $TW_PRT),
-- and the settings kept by save Tasword when the program runs again.
local pinesy = ...
local tw = dofile(os.getenv("TW_TEST") .. "/lib.lua")(pinesy)
local cap = dofile(os.getenv("TW_TEST") .. "/twcap.lua")(pinesy, tw)
local case = dofile(os.getenv("TW_PRT"))[1]

-- Row r of the screen of menus (80 columns), as text.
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

-- The printer table in bank prt (gp_table, bank pages 38 and 39), as bytes.
local function table_bytes(n)
  local a = tw.sym("gp_table")
  local off = a & 0x3FFF
  local page = tw.page(38 + (off >> 13))
  return pinesy.ram_read(0x40000 + page * 0x2000 + (off & 0x1FFF), n)
end

-- The record of character c: its bytes, or nil.
local function record(c)
  local t = table_bytes(0x900)
  local p = 2
  for _ = 1, t:byte(1) do
    local ch, len = t:byte(p), t:byte(p + 1)
    if ch == c then return t:sub(p + 2, p + 1 + len) end
    p = p + 2 + len
  end
  return nil
end

local function hex(s)
  if not s then return "none" end
  local t = {}
  for i = 1, #s do t[i] = string.format("%02X", s:byte(i)) end
  return table.concat(t, " ")
end

local function pick(key)
  tw.chord(key)
  tw.chord("ENTER")     -- menu confirmation
end

local function delete(n)
  for _ = 1, n do tw.chord("CAPS", "0") end
end

local function settings(when)
  tw.eq(when .. ": record 0xFE", hex(record(0xFE)), "1B 40 0D")
  tw.eq(when .. ": record A", hex(record(0x41)), "42")
  tw.eq(when .. ": record B", hex(record(0x42)), "07")
  tw.eq(when .. ": record 0x60 gone", hex(record(0x60)), "none")
  tw.eq(when .. ": record LF", hex(record(0x0A)), "0D 0A")
  tw.eq(when .. ": data merge character", tw.rd8("set_mergech"), 35)
  tw.eq(when .. ": file print character", tw.rd8("set_filech"), 37)
  tw.eq(when .. ": print spooling", tw.rd8("fl38") & 8, 8)
end

tw.run(function()
  tw.check("editor ready", tw.ready())
  tw.check("capture driver found", cap.find())
  local count0 = table_bytes(1):byte(1)

  tw.chord("SYM", "a")
  pick("c")
  -- I: the initialisation sequence, empty at first.
  pick("i")
  rowhas("customise I", 4, "Printer initialisation sequence")
  tw.type('ESC,"@",13')
  tw.enter()
  tw.eq("I: record 0xFE", hex(record(0xFE)), "1B 40 0D")

  -- T: A as 66; B as 300 (an error), then 7; the pound sign as itself
  -- (its record goes); SYMBOL SHIFT Q (line feed) as 13,10.
  pick("t")
  rowhas("customise T", 4, "Define character translations")
  tw.type("A")
  tw.enter()
  rowhas("T: A shown as itself", 16, '"A"')
  delete(3)
  tw.type("66")
  tw.enter()
  tw.type("B")
  tw.enter()
  delete(3)
  tw.type("300")
  tw.enter()
  rowhas("T: the error", 26, "Error in numeric value")
  rowhas("T: retry", 27, "ENTER to retry")
  tw.enter()
  delete(3)
  tw.type("7")
  tw.enter()
  tw.chord("SYM", "x")
  tw.enter()
  rowhas("T: the pound sign's record", 16, '"#"')
  delete(3)
  tw.type("96")
  tw.enter()
  tw.chord("SYM", "q")
  rowhas("T: line feed", 9, "LF")
  rowhas("T: line feed's sequence", 16, "10")
  delete(2)
  tw.type("13,10")
  tw.enter()
  tw.enter()
  -- A, B and LF are new; 0xFE was there and the pound sign's record went.
  tw.eq("T: records", table_bytes(1):byte(1), count0 + 2)

  -- P: data merge character 35, file print character 37, spooling on.
  pick("p")
  for _ = 1, 8 do tw.enter() end
  tw.type("35")
  tw.enter()
  tw.type("37")
  tw.enter()
  tw.enter()
  tw.chord("CAPS", "y")
  for _ = 1, 3 do tw.enter() end
  tw.chord("CAPS", "1")
  tw.wait(5)
  settings("customised")

  -- A line printed through the changed table, as the original prints it.
  pick("r")
  for _, c in ipairs(case.text) do tw.chord(table.unpack(c)) end
  tw.chord("SYM", "a")
  local n0 = cap.count()
  pick("p")
  for _, c in ipairs(case.opts) do tw.chord(table.unpack(c)) end
  cap.settle()
  local got = cap.bytes(n0)
  if not tw.check("print through the table", got == case.bytes,
      string.format("port %d bytes, original %d", #got, #case.bytes)) then
    cap.diff(got, case.bytes)
  end

  -- Save Tasword, into BASIC: the dot command ends, and .TASWORD typed at
  -- the command line starts it again; it reads the settings file.
  -- The stack measurement ends here: the second run has other pages.
  pick("t")
  tw.enter()
  cap.stop()
  tw.stack_check()
  tw.chord("b")
  tw.press("ENTER")
  -- The end puts back the screen memory, where the status row was; then
  -- the program draws it again.
  local ended = false
  for _ = 1, 3000 do
    if not tw.rowtext(29):find("Line", 1, true) then ended = true break end
    tw.wait(1)
  end
  tw.check("into BASIC: the program ends", ended)
  tw.wait(50)
  tw.basic(".TASWORD")
  tw.check("editor ready again", tw.ready(30000))
  settings("after the restart")
end)
