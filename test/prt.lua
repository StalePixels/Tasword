-- The print cases of prtcases.txt, compared with the bytes the original
-- sent to its printer in SkoolKit's simulator (prtsim.py writes them to
-- $TW_PRT). The capture driver TWCAP.DRV (test/twcap) keeps every byte the
-- port sends to the "P" driver in its RAM page. Each case starts on a
-- cleared text, types its text, prints from the main menu (P, or D with
-- its data file picked in the NextZXOS file browser), and compares the bytes the driver got with the
-- original's. With TW_SPOOL set, print spooling is on (customise P) and
-- the bytes come through the spool.
local pinesy = ...
local tw = dofile(os.getenv("TW_TEST") .. "/lib.lua")(pinesy)
local cases = dofile(os.getenv("TW_PRT"))
local cap = dofile(os.getenv("TW_TEST") .. "/twcap.lua")(pinesy, tw)

-- The current folder is /tasword once the browser has gone there.
local in_tasword = false

local function menu()
  tw.chord("SYM", "a")
  tw.wait(5)
end

local function pick(key)
  tw.chord(key)
  tw.chord("ENTER")     -- menu confirmation
end

tw.run(function()
  tw.check("editor ready", tw.ready())
  tw.check("capture driver found", cap.find())
  if (os.getenv("TW_SPOOL") or "") ~= "" then cap.spool_on() end
  for _, case in ipairs(cases) do
    local mode = tw.mem(0x5C41, 1):byte(1)
    if mode & 1 ~= 0 then tw.chord("CAPS", "SYM") end
    if mode & 2 ~= 0 then tw.chord("CAPS", "9") end
    tw.ext("x")
    tw.chord("y")
    tw.wait(10)
    for _, c in ipairs(case.text) do tw.chord(table.unpack(c)) end
    tw.idle()
    menu()
    local n0 = cap.count()
    pick(case.merge and "d" or "p")
    if case.merge then
      -- The last option's key goes on to the browser, where the data file
      -- is picked in /tasword; the browser opens in the root the first time.
      for i = 1, #case.opts - 1 do tw.chord(table.unpack(case.opts[i])) end
      tw.press(table.unpack(case.opts[#case.opts]))
      tw.check(case.name .. ": the browser", tw.browser())
      if not in_tasword then
        tw.bpick("tasword")
        in_tasword = true
      end
      tw.bpick(case.merge:upper())
      tw.browser_gone()
    else
      for _, c in ipairs(case.opts) do tw.chord(table.unpack(c)) end
    end
    -- The print loop takes the keys pressed while it prints: each key
    -- after the options waits until the printer has had no byte for a
    -- while.
    for _, c in ipairs(case.after) do
      cap.settle()
      tw.chord(table.unpack(c))
    end
    cap.settle()
    local got = cap.bytes(n0)
    if not tw.check(case.name .. ": bytes", got == case.bytes,
        string.format("port %d bytes, original %d", #got, #case.bytes)) then
      cap.diff(got, case.bytes)
      if os.getenv("TW_SNAP") then tw.snap() end
    end
    pick("r")
    tw.wait(10)
  end
  tw.log("status calls %d, busy answers %d", cap.status_calls(), cap.busy_answers())
  tw.check("the driver said busy", cap.busy_answers() > 0)
  if (os.getenv("TW_SPOOL") or "") ~= "" then
    -- SYMBOL SHIFT with BREAK empties the spool while the interrupt sends
    -- it: 20 copies of one line, and fewer bytes than that come out.
    tw.ext("x")
    tw.chord("y")
    tw.type("Break test")
    menu()
    local n0 = cap.count()
    pick("p")
    for _, k in ipairs({ {"ENTER"}, {"ENTER"}, {"2"}, {"0"}, {"ENTER"}, {"1"}, {"ENTER"},
        {"c"}, {"n"}, {"n"}, {"n"}, {"n"}, {"0"}, {"ENTER"}, {"n"} }) do
      tw.chord(table.unpack(k))
    end
    tw.wait(5)
    tw.check("the spool holds the print", not cap.spool_empty())
    tw.chord("CAPS", "SYM", "SPACE")
    tw.check("SYMBOL SHIFT BREAK empties the spool", cap.spool_empty())
    cap.settle()
    local n = cap.count() - n0
    tw.log("break test: %d of %d bytes printed", n, 20 * 12)
    tw.check("the rest of the spool is not printed", n < 20 * 12)
    pick("r")
  end
end)
