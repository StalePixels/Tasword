-- The capture driver's page (twcap/twcap.asm): find it, and collect the
-- bytes it gets. The driver keeps the last 4096 bytes in a ring in its
-- page; each frame the new ones go into cap.buf, so a print can be longer
-- than the ring. Used by the print tests.
--   local cap = dofile(os.getenv("TW_TEST") .. "/twcap.lua")(pinesy, tw)
return function(pinesy, tw)
  local cap = { buf = "" }
  local base, last

  local function w16(o)
    local s = pinesy.ram_read(base + o, 2)
    return s:byte(1) | (s:byte(2) << 8)
  end

  local function poll()
    if not base then return end
    local n = w16(6)
    local new = (n - last) & 0xFFFF
    if new == 0 then return end
    if new > 0x1000 then tw.check("the capture ring keeps up", false) end
    local t = {}
    for i = 0, new - 1 do
      local a = (last + i) & 0x0FFF
      t[#t + 1] = pinesy.ram_read(base + 0x1000 + a, 1)
    end
    cap.buf = cap.buf .. table.concat(t)
    last = n
  end

  function cap.find()
    for p = 16, 223 do
      local ok, m = pcall(pinesy.ram_read, 0x40000 + p * 0x2000, 6)
      if ok and m == "TWCAP\0" then
        base = 0x40000 + p * 0x2000
        last = w16(6)
        tw.log("TWCAP in page %d", p)
        cap_sub = emu.add_machine_frame_notifier(poll)
        return true
      end
    end
    return false
  end

  function cap.count() poll() return #cap.buf end

  -- No more reading, before a reset takes the driver away.
  function cap.stop() base = nil end
  function cap.status_calls() return w16(10) end
  function cap.busy_answers() return w16(12) end

  -- The bytes from number n0 on.
  function cap.bytes(n0)
    poll()
    return cap.buf:sub(n0 + 1)
  end

  -- The spool: empty when its read and write offsets are equal.
  function cap.spool_empty()
    return tw.mem(tw.sym("prtio_c__spool_rd"), 2) == tw.mem(tw.sym("prtio_c__spool_wr"), 2)
  end

  -- Waits until the spool is empty and the driver has had no byte for 25
  -- frames.
  function cap.settle()
    local last, same = cap.count(), 0
    for _ = 1, 30000 do
      tw.wait(1)
      local n = cap.count()
      if n == last and cap.spool_empty() then
        same = same + 1
        if same == 25 then return true end
      else
        same, last = 0, n
      end
    end
    tw.check("printing ends", false)
  end

  -- The first difference, with some bytes around it.
  function cap.diff(got, want)
    local i = 1
    while i <= #got and i <= #want and got:byte(i) == want:byte(i) do i = i + 1 end
    local function show(s)
      local t = {}
      for j = math.max(1, i - 8), math.min(#s, i + 16) do t[#t + 1] = string.format("%02X", s:byte(j)) end
      return table.concat(t, " ")
    end
    tw.log("first difference at byte %d", i)
    tw.log("  port     %s", show(got))
    tw.log("  original %s", show(want))
  end

  -- Print spooling on: customise P, every entry kept (ENTER) except print
  -- spooling, Y.
  function cap.spool_on()
    tw.chord("SYM", "a")
    tw.wait(5)
    tw.chord("c")
    tw.chord("ENTER")
    tw.chord("p")
    tw.chord("ENTER")
    for _ = 1, 11 do tw.chord("ENTER") end
    tw.chord("CAPS", "y")
    for _ = 1, 4 do tw.chord("ENTER") end
    tw.chord("CAPS", "1")
    tw.wait(5)
    tw.chord("r")
    tw.chord("ENTER")
    tw.check("print spooling on", tw.rd8("fl38") & 8 ~= 0)
  end

  return cap
end
