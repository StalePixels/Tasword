-- The program starts: editor state, the status line, the help rows, typing.
local pinesy = ...
local tw = dofile(os.getenv("TW_TEST") .. "/lib.lua")(pinesy)

tw.run(function()
  tw.check("editor ready", tw.ready())
  tw.eq("help rows", tw.rd8("helprows"), 7)
  tw.eq("window rows", tw.rd8("winrows"), 21)
  tw.log("status [%s]", tw.rowtext(29))
  tw.log("ruler  [%s]", tw.rowtext(28))
  tw.log("help0  [%s]", tw.rowtext(0))
  tw.type("Hello")
  tw.idle()
  tw.eq("typed", tw.rowtext(7), "Hello")
  tw.eq("cursor column", tw.rd8("curcol"), 5)
  local t = tw.tiles(7, 0, 5, 80)
  tw.eq("tiles", string.char(t[1], t[2], t[3], t[4], t[5]), "Hello")
  tw.log("status [%s]", tw.rowtext(29))
  if os.getenv("TW_SNAP") then tw.wait(20) tw.snap() end
end)
