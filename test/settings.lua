-- Start-up reads the settings file (test/mkcfg.py writes it as menu T
-- writes it): the user dictionary's path, the flags, the settings and the
-- default tab stops.
local pinesy = ...
local tw = dofile(os.getenv("TW_TEST") .. "/lib.lua")(pinesy)

tw.run(function()
  tw.check("editor ready", tw.ready())
  -- MOVE_PAGE is own_page[0]; the path is at UPATH_OFS (tw.h).
  local mp = tw.mem(tw.sym("own_page"), 1):byte(1)
  local path, a = {}, 0x40000 + mp * 0x2000 + 0x1980
  while pinesy.ram_read(a, 1) ~= "\0" do
    path[#path + 1] = pinesy.ram_read(a, 1)
    a = a + 1
  end
  tw.eq("user dictionary path", table.concat(path),
    "C:/tasword/MY.DCT")
  tw.eq("0x5C0C: right justify off", tw.rd8("fl0c"), 0x18)
  tw.eq("0x5C76: menu confirmation off", tw.rd8("fl76"), 0x00)
  tw.eq("page length", tw.rd8("set_pagelines"), 40)
  tw.eq("cursor", tw.rd8("set_cursor"), 0x8F)
  tw.eq("border 1", tw.rd8("set_border1"), 1)
  tw.eq("border 2", tw.rd8("set_border2"), 2)
  tw.eq("spaces after full stops", tw.rd8("set_fullstop"), 2)
  tw.eq("gaps", table.concat({ tw.mem(tw.sym("set_gap"), 4):byte(1, 4) }, " "), "1 2 3 4")
  tw.eq("left margin", tw.rd8("lmargin"), 2)
  tw.eq("right margin", tw.rd8("rmargin"), 70)
  tw.eq("tab stops", table.concat({ tw.mem(tw.sym("tabs"), 4):byte(1, 4) }, " "), "5 10 15 255")
  tw.check("status line: R/J off", tw.rowtext(29):find("R/J off", 1, true) ~= nil, tw.rowtext(29))
end)
