-- The editing cases of cases.txt, compared with what the original did in
-- SkoolKit's simulator (simcmp.py writes them to $TW_CASES). Each case
-- starts on a cleared text (EXT X, Y), types its keys, and checks every text
-- line and the cursor's line and column; then its undo keys put the
-- settings back.
local pinesy = ...
local tw = dofile(os.getenv("TW_TEST") .. "/lib.lua")(pinesy)
local cases = dofile(os.getenv("TW_CASES"))

local function strip(lines)
  while #lines > 0 and lines[#lines] == "" do lines[#lines] = nil end
  return lines
end

tw.run(function()
  tw.check("editor ready", tw.ready())
  for _, case in ipairs(cases) do
    -- A case can end in extend or graphics mode; the clear needs neither.
    local mode = tw.mem(0x5C41, 1):byte(1)
    if mode & 1 ~= 0 then tw.chord("CAPS", "SYM") end
    if mode & 2 ~= 0 then tw.chord("CAPS", "9") end
    tw.ext("x")
    tw.chord("y")
    tw.wait(10)
    for _, c in ipairs(case.chords) do tw.chord(table.unpack(c)) end
    tw.idle()
    local got = strip(tw.lines())
    local same = #got == #case.lines
    for i = 1, math.max(#got, #case.lines) do
      if got[i] ~= case.lines[i] then
        same = false
        tw.log("%s line %d: port %q, original %q", case.name, i, tostring(got[i]), tostring(case.lines[i]))
      end
    end
    tw.check(case.name .. ": text", same)
    tw.eq(case.name .. ": cursor line", tw.rd32("topline") + tw.rd8("currow"), case.line)
    tw.eq(case.name .. ": cursor column", tw.rd8("curcol"), case.col)
    for _, c in ipairs(case.undo) do tw.chord(table.unpack(c)) end
    tw.wait(10)
  end
end)
