-- Helpers for the Tasword tests in Pinesy. A test's Lua file starts with
--
--   local pinesy = ...
--   local tw = dofile(os.getenv("TW_TEST") .. "/lib.lua")(pinesy)
--   tw.run(function() ... steps ... end)
--
-- The steps run as a coroutine, one resume a frame. They wait for frames,
-- press keys on the Spectrum key matrix, and read the program's memory:
-- its variables by their names in the link map (TW_MAP), the window and
-- the tilemap in bank 5, and the text store in its RAM pages. tw.check
-- records a result; at the end result.txt in the run folder says PASS or
-- FAIL with every failed check, and MAME exits.
--
-- Every test measures the stack. When the program's own code first writes
-- the interrupt vector table (keys_init, in start-up before the settings
-- file is read), main memory from its end (__BSS_END_head) to 64 bytes
-- below the stack pointer is filled with 0xA5. At the end the lowest byte
-- that is no longer 0xA5 is the deepest stack write; mame.log has it with
-- the margin, and a stack that reaches main memory fails the test. A
-- reset ends the measurement, and so does tw.stack_check().
-- tw.at_start(fn) runs fn at the fill too.

return function(pinesy)
  local tw = {}
  local fails, checks = {}, 0
  local co

  -- The link map: _name = $XXXX.
  local sym = {}
  for line in io.lines(os.getenv("TW_MAP")) do
    local name, hex = line:match("^([%w_]+)%s*=%s*%$(%x+)")
    if name then sym[name] = tonumber(hex, 16) end
  end
  function tw.sym(name)
    local a = sym["_" .. name] or sym[name]
    assert(a, "no symbol " .. name)
    return a
  end

  -- n bytes at a Z80 address. Bank 5 (0x4000-0x7FFF) is read in :ram;
  -- main memory (0x8000-0xBFFF) is in the pages NextZXOS gave the dot
  -- command, which stay in MMU4 and MMU5 while it runs, so it is read as
  -- the CPU sees it.
  local space = manager.machine.devices[":maincpu"].spaces["program"]
  function tw.mem(addr, n)
    if addr >= 0x4000 and addr + n <= 0x8000 then
      return pinesy.ram_read(0x40000 + 10 * 0x2000 + (addr - 0x4000), n)
    end
    assert(addr >= 0x8000 and addr + n <= 0xC000, string.format("address %04X is not in bank 5 or main memory", addr))
    local t = {}
    for i = 0, n - 1 do t[#t + 1] = string.char(space:read_u8(addr + i)) end
    return table.concat(t)
  end
  function tw.rd8(name) return tw.mem(tw.sym(name), 1):byte(1) end
  function tw.rd16(name)
    local s = tw.mem(tw.sym(name), 2)
    return s:byte(1) | (s:byte(2) << 8)
  end
  function tw.rd32(name)
    local s = tw.mem(tw.sym(name), 4)
    return s:byte(1) | (s:byte(2) << 8) | (s:byte(3) << 16) | (s:byte(4) << 24)
  end
  -- n bytes of the text store from text address a, through text_page (the
  -- 8K pages mem.c took, in bank 5 at 0x5414: text address a is in page
  -- text_page[a >> 13]).
  function tw.text(a, n)
    local pg, out = tw.mem(0x5414, tw.rd8("text_npages")), {}
    while n > 0 do
      local k = math.min(n, 0x2000 - (a & 0x1FFF))
      out[#out + 1] = pinesy.ram_read(0x40000 + pg:byte((a >> 13) + 1) * 0x2000 + (a & 0x1FFF), k)
      a, n = a + k, n - k
    end
    return table.concat(out)
  end

  -- A window row (0-29), 128 bytes, and its text without trailing spaces.
  function tw.row(r) return tw.mem(0x4000 + r * 128, 128) end
  function tw.rowtext(r) return (tw.row(r):gsub(" +$", "")) end
  -- The tilemap: n cells of row r from column c, tile numbers.
  function tw.tiles(r, c, n, cols)
    local s = tw.mem(0x6000 + (r * cols + c) * 2, n * 2)
    local t = {}
    for i = 1, n do t[i] = s:byte(2 * i - 1) | ((s:byte(2 * i) & 1) << 8) end
    return t
  end

  -- The whole text, as the original saves it: the before-gap text and the
  -- after-gap text with the window flushed is not possible from outside, so
  -- this joins before-gap, the window rows and after-gap, one line each.
  function tw.lines()
    local out = {}
    local ts, glo, ghi, te = tw.rd32("textstart"), tw.rd32("gaplo"), tw.rd32("gaphi"), tw.rd32("textend")
    local function split(s)
      for l in (s):gmatch("([^%z]*)%z") do out[#out + 1] = l end
    end
    if glo > ts then split(tw.text(ts, glo - ts)) end
    local wt, wr = tw.rd16("wintop"), tw.rd8("winrows")
    for r = 0, wr - 1 do
      out[#out + 1] = (tw.mem(wt + r * 128, 128):gsub(" +$", ""))
    end
    if te > ghi then split(tw.text(ghi + 1, te - ghi)) end
    return out
  end

  -- Keys on the matrix, as harness.lua finds them.
  local rows = {
    [0] = {"CAPS", "z", "x", "c", "v"}, {"a", "s", "d", "f", "g"},
    {"q", "w", "e", "r", "t"}, {"1", "2", "3", "4", "5"},
    {"0", "9", "8", "7", "6"}, {"p", "o", "i", "u", "y"},
    {"ENTER", "l", "k", "j", "h"}, {"SPACE", "SYM", "m", "n", "b"},
  }
  local matrix = {}
  local ports = manager.machine.ioport.ports
  for line = 0, 7 do
    local port = ports[":LINE" .. line]
    for bit, name in ipairs(rows[line]) do
      local mask = 1 << (bit - 1)
      for _, field in pairs(port.fields) do
        if field.mask == mask then matrix[name] = field end
      end
    end
  end

  function tw.wait(frames)
    for _ = 1, frames do coroutine.yield() end
  end

  -- Idle: the editor's key reader (getkey) has polled in the last frame and
  -- found no key, and the queue is empty. A read tap on key_ready sees the
  -- polls; the interrupt also reads it, so only reads from getkey count.
  local cpu = manager.machine.devices[":maincpu"]
  local prog = cpu.spaces["program"]
  local polled = false
  local function watch()
    local ga, gb, kr = tw.sym("getkey"), tw.sym("waitkey"), tw.sym("key_ready")
    tw_rtap = prog:install_read_tap(kr, kr, "tw-idle", function()
      local pc = cpu.state["PC"].value
      if pc >= ga and pc < gb then polled = true end
    end)
  end
  function tw.idle(limit)
    local qn = tw.sym("keys_c__keyq_n")
    for _ = 1, limit or 3000 do
      polled = false
      coroutine.yield()
      if polled and tw.rd8("key_ready") == 0 and tw.mem(qn, 1):byte(1) == 0 then return true end
    end
    tw.check("editor idle", false)
    return false
  end

  -- One chord: the keys held for 3 frames, then 7 frames up (the ROM's key
  -- state needs 5 frames free before the same key counts again), then until
  -- the editor is idle.
  function tw.chord(...)
    local keys = {...}
    for _, k in ipairs(keys) do
      assert(matrix[k], "no key " .. k)
      matrix[k]:set_value(1)
    end
    tw.wait(3)
    for _, k in ipairs(keys) do matrix[k]:clear_value() end
    tw.wait(7)
    tw.idle()
  end

  -- One chord, held for 3 frames and let go, with no wait for the editor
  -- (for a key after which the program does not read keys again).
  function tw.press(...)
    local keys = {...}
    for _, k in ipairs(keys) do matrix[k]:set_value(1) end
    tw.wait(3)
    for _, k in ipairs(keys) do matrix[k]:clear_value() end
  end

  local symbol = {
    ["+"] = "k", ['"'] = "p", ["="] = "l", [","] = "n", ["."] = "m",
    [":"] = "z", [";"] = "o", ["-"] = "j", ["_"] = "0", ["?"] = "c",
    ["/"] = "v", ["*"] = "b", ["<"] = "r", [">"] = "t", ["!"] = "1",
    ["@"] = "2", ["#"] = "3", ["$"] = "4", ["%"] = "5", ["&"] = "6",
    ["'"] = "7", ["("] = "8", [")"] = "9", ["^"] = "h", ["~"] = "a",
  }
  -- Plain text: letters, digits, space and the symbol-shifted characters.
  function tw.type(text)
    for c in text:gmatch(".") do
      if c == " " then tw.chord("SPACE")
      elseif symbol[c] then tw.chord("SYM", symbol[c])
      elseif c:match("%u") then tw.chord("CAPS", c:lower())
      else tw.chord(c) end
    end
  end
  function tw.enter() tw.chord("ENTER") end
  -- A line typed at the NextZXOS command line, then ENTER: each key
  -- pressed with no wait for the editor, which is not running.
  function tw.basic(text)
    -- A key first, which the report of the last command takes.
    tw.press("ENTER")
    tw.wait(50)
    for c in text:gmatch(".") do
      if c == " " then tw.press("SPACE")
      elseif symbol[c] then tw.press("SYM", symbol[c])
      elseif c:match("%u") then tw.press("CAPS", c:lower())
      else tw.press(c) end
      tw.wait(7)
    end
    tw.press("ENTER")
  end
  -- The NextZXOS file browser (IDE_BROWSER), which the program shows for
  -- its file screens. It runs with NextZXOS's interrupt mode, so the I
  -- register is not the program's (0x7F, the vector table at VECTAB), and
  -- it takes keys from the ROM's LAST_K: FLAGS bit 5 (0x5C3B) clears when
  -- it has taken one. While it waits for a key it runs a short loop: at
  -- every frame SP is the same and PC within a few bytes. Renaming,
  -- erasing or reading a folder takes frames, so each key waits for that.
  local function browser_waits(limit)
    local pc0, sp0, same = -1, -1, 0
    for _ = 1, limit or 3000 do
      coroutine.yield()
      if cpu.state["I"].value == 0x7F then return true end
      local pc, sp = cpu.state["PC"].value, cpu.state["SP"].value
      if sp == sp0 and math.abs(pc - pc0) < 32 then
        same = same + 1
        if same == 10 then return true end
      else
        pc0, sp0, same = pc, sp, 0
      end
    end
    return tw.check("browser waits for a key", false)
  end
  function tw.browser(limit)
    for _ = 1, limit or 3000 do
      coroutine.yield()
      if cpu.state["I"].value ~= 0x7F then return browser_waits() end
    end
    return tw.check("browser shown", false)
  end
  -- Until the browser has ended: the program's I register again.
  function tw.browser_gone(limit)
    for _ = 1, limit or 3000 do
      if cpu.state["I"].value == 0x7F then return true end
      coroutine.yield()
    end
    return tw.check("browser ended", false)
  end
  -- One chord to the browser: held for 3 frames and let go, then until the
  -- browser has taken it and waits for the next key, or has ended.
  function tw.bkey(...)
    tw.press(...)
    for _ = 1, 3000 do
      if tw.mem(0x5C3B, 1):byte(1) & 0x20 == 0 then break end
      coroutine.yield()
    end
    tw.wait(7)
    browser_waits()
  end
  -- Text typed into the browser: its search or a name it asks for.
  function tw.btype(text)
    for c in text:gmatch(".") do
      if c == " " then tw.bkey("SPACE")
      elseif symbol[c] then tw.bkey("SYM", symbol[c])
      elseif c:match("%u") then tw.bkey("CAPS", c:lower())
      else tw.bkey(c) end
    end
  end
  -- An entry of the folder shown, by its name: the browser's search (H),
  -- the name, ENTER to end the search, then ENTER on the entry: a file is
  -- picked, a folder opened.
  function tw.bpick(name)
    tw.bkey("h")
    tw.btype(name)
    tw.bkey("ENTER")
    tw.bkey("ENTER")
  end
  -- A path from the folder shown: each folder opened, then the file picked.
  -- The browser ends; then until the program waits for a key (tw.idle,
  -- with its limit).
  function tw.bpath(path, limit)
    for part in path:gmatch("[^/]+") do tw.bpick(part) end
    tw.browser_gone()
    tw.idle(limit)
  end
  -- The browser left with SPACE, in the folder it shows; then until the
  -- program waits for a key.
  function tw.bspace(limit)
    tw.bkey("SPACE")
    tw.browser_gone()
    tw.idle(limit)
  end

  -- EXTEND, then a key (a list of matrix names, for example "t" or "SYM", "c").
  function tw.ext(...)
    tw.chord("CAPS", "SYM")
    tw.chord(...)
  end
  function tw.check(what, ok, detail)
    checks = checks + 1
    print(string.format("tw: %s %s%s", ok and "ok  " or "FAIL", what, detail and (" (" .. detail .. ")") or ""))
    if not ok then fails[#fails + 1] = what .. (detail and (": " .. detail) or "") end
    return ok
  end
  function tw.eq(what, got, want)
    return tw.check(what, got == want, string.format("got %q, want %q", tostring(got), tostring(want)))
  end
  function tw.log(...) print("tw: " .. string.format(...)) end
  -- A snapshot, for a question that memory cannot answer.
  function tw.snap() manager.machine.video:snapshot() end

  -- Waits for the editor: the status template copied and the frame count
  -- going.
  function tw.ready(limit)
    local f0
    for _ = 1, limit or 3000 do
      coroutine.yield()
      local ok, line = pcall(tw.rowtext, 29)
      if ok and line:find("Line", 1, true) and tw.rd8("cursorch") ~= 0 then
        local f = tw.rd8("frames")
        if f0 and f ~= f0 then return tw.idle() end
        f0 = f
      end
    end
    return false
  end

  -- The physical RAM page of the program's bank page p (0 to
  -- DOTN_LAST_PAGE): the dotn page table, read when start-up writes the
  -- vector table, as no NextZXOS call has 0x2000-0x3FFF then.
  local zpages = {}
  function tw.page(p)
    assert(zpages[p], "no page table yet")
    return zpages[p]
  end

  -- The stack fill (above).
  local main_end = tw.sym("__BSS_END_head")
  local fill_top, at_start = nil, {}
  function tw.at_start(fn) at_start[#at_start + 1] = fn end
  tw_vtap = prog:install_write_tap(0x7FE0, 0x7FFF, "tw-vectab", function()
    local pc = cpu.state["PC"].value
    if pc < 0x8000 or pc >= main_end then return end
    -- The page table at each start of the program: a test can run it more
    -- than once.
    local zpt = tw.sym("__z_page_table")
    for i = 0, 43 do zpages[i] = prog:read_u8(zpt + i) end
    if fill_top ~= nil then return end
    fill_top = (cpu.state["SP"].value - 64) & 0xFFFF
    for a = main_end, fill_top - 1 do prog:write_u8(a, 0xA5) end
    for _, fn in ipairs(at_start) do fn() end
  end)
  local function stack_check()
    if not fill_top then return end
    local low
    for a = main_end, fill_top - 1 do
      if prog:read_u8(a) ~= 0xA5 then low = a break end
    end
    if low then
      tw.log("stack: main memory ends %04X, deepest stack write %04X, margin %d bytes", main_end, low, low - main_end)
    else
      tw.log("stack: main memory ends %04X, no stack write below %04X", main_end, fill_top)
    end
    tw.check("stack stays above main memory", low == nil or low > main_end)
    fill_top = false
  end
  tw_snot = emu.add_machine_reset_notifier(stack_check)
  -- The measurement ends here too: for a test in which the program ends.
  tw.stack_check = stack_check

  local function finish()
    stack_check()
    local f = io.open("result.txt", "w")
    if #fails == 0 and checks > 0 then
      f:write(string.format("PASS %d checks\n", checks))
    else
      f:write(string.format("FAIL %d of %d checks\n", #fails, checks))
      for _, l in ipairs(fails) do f:write(l .. "\n") end
    end
    f:close()
    manager.machine:exit()
  end

  function tw.run(fn)
    watch()
    co = coroutine.create(function()
      local ok, err = pcall(fn)
      if not ok then tw.check("steps ran", false, tostring(err)) end
      finish()
    end)
    tw_sub = emu.add_machine_frame_notifier(function()
      if co and coroutine.status(co) == "suspended" then
        local ok, err = coroutine.resume(co)
        if not ok then
          print("tw: error " .. tostring(err))
          co = nil
          finish()
        end
      end
    end)
  end

  return tw
end
