-- The real-use test's steps (test/real.py runs it and checks the files
-- the steps save): a text larger than 64K, loaded, moved through, typed
-- into, saved and loaded again; files in deep folders with long names at
-- the path length limit through every file option, picked in the NextZXOS
-- file browser, a print list and data merge; Tas-Spell with a user
-- dictionary of many words and one at a long path; the two Tas-Spell
-- searches that hung.
local pinesy = ...
local tw = dofile(os.getenv("TW_TEST") .. "/lib.lua")(pinesy)
local cap = dofile(os.getenv("TW_TEST") .. "/twcap.lua")(pinesy, tw)
local X = dofile(os.getenv("TW_REAL"))

-- Row r of the 80-column screen as text: a made tile shows as its
-- character (kinds 4 and 5, the left half of an 8x8 character; the right
-- half is left out), "#" for a line.
local function srow(r)
  local t, s = tw.tiles(r, 0, 80, 80), {}
  for i = 1, 80 do
    local c = t[i]
    if c >= 256 then
      local h = c - 256
      local kind = tw.mem(0x7C80 + h, 1):byte(1)
      local a, b = tw.mem(0x7C80 + 256 + h, 1):byte(1), tw.mem(0x7C80 + 512 + h, 1):byte(1)
      if kind == 3 then s[#s + 1] = "#"
      elseif kind == 4 or (kind == 5 and b == 0) then s[#s + 1] = string.char(a)
      elseif kind ~= 5 then s[#s + 1] = "?" end
    else
      s[#s + 1] = (c >= 32 and c < 127) and string.char(c) or "?"
    end
  end
  return table.concat(s)
end
local function screen()
  local t = {}
  for r = 0, 29 do t[#t + 1] = srow(r) end
  return table.concat(t, "|")
end
local function shows(what, text)
  local s = screen()
  return tw.check(what, s:find(text, 1, true) ~= nil, s)
end
local function count(text)
  local n = 0
  for _ in screen():gmatch(text) do n = n + 1 end
  return n
end

-- Tas-Spell waits for a key (spell.h: SH->spw).
local function spwait()
  for _ = 1, 30000 do
    coroutine.yield()
    if tw.mem(0x7C64, 1):byte(1) == 1 and tw.rd8("key_ready") == 0 then
      tw.wait(2)
      return true
    end
  end
  return tw.check("Tas-Spell waits for a key", false)
end
local function sp(...) tw.press(...) tw.wait(7) spwait() end
local function sptype(s)
  for c in s:gmatch(".") do
    if c == "/" then sp("SYM", "v")
    elseif c == "_" then sp("SYM", "0")
    elseif c == "." then sp("SYM", "m")
    elseif c:match("%u") then sp("CAPS", c:lower())
    else sp(c) end
  end
end

-- An option of the main menu, with menu confirmation; menu() goes to the
-- menu from the editor first.
local function pick(key)
  tw.chord(key)
  tw.enter()
end
local function menu(key)
  tw.chord("SYM", "a")
  pick(key)
end
local function name(n)
  tw.type(n)
  tw.enter()
end
-- An option that shows the browser: from the menu, and from the editor.
local function bpick(key)
  tw.chord(key)
  tw.press("ENTER")
  return tw.check("the browser for " .. key, tw.browser())
end
local function bmenu(key)
  tw.chord("SYM", "a")
  return bpick(key)
end
-- The browser's search for an entry by the start of its name, then ENTER
-- on it.
local function bfind(start)
  tw.bkey("h")
  tw.btype(start)
  tw.bkey("ENTER")
end
-- A folder from the root in the browser, by the starts of its folders'
-- names: EDIT goes up a folder, and does nothing at the root.
local function from_root(...)
  for _ = 1, 8 do tw.bkey("CAPS", "1") end
  for _, part in ipairs({...}) do tw.bpick(part) end
end
local function limdir() from_root("tasword", "lim", "Level_0", "Level_1", "Level_2") end
-- ENTER on the entry the search finds: a file there ends the browser. With
-- no such file the browser goes on, and SPACE leaves it.
local cpu = manager.machine.devices[":maincpu"]
local function bopen(start, limit)
  bfind(start)
  tw.bkey("ENTER")
  if cpu.state["I"].value ~= 0x7F then tw.bkey("SPACE") end
  tw.browser_gone()
  tw.idle(limit)
end
-- After a save: NextZXOS's error message and "Press any key", when it
-- failed, takes a key. 1 when the save went.
local function saved()
  if screen():find("Press any key", 1, true) then
    tw.chord("SPACE")
    return false
  end
  return true
end
local function first() return tw.lines()[1] end
local function clear() tw.ext("x") tw.chord("y") end

tw.run(function()
  tw.check("editor ready", tw.ready())
  tw.check("capture driver", cap.find())
  tw.log("text pages %d", tw.rd8("text_npages"))

  -- A text larger than 64K: 12000 lines.
  bmenu("l")
  tw.bpick("big")
  bopen("BIG.TXT", 60000)
  tw.eq("big text: lines", tw.rd32("textlines"), X.big_lines)
  tw.eq("big text: characters", tw.rd32("textchars"), X.big_chars)
  tw.check("big text: more than 64K", tw.rd32("textchars") > 65535)
  -- To the end, and a line typed there.
  tw.ext("CAPS", "6")
  tw.idle(60000)
  tw.eq("big text: end line", tw.rd32("topline") + tw.rd8("currow") + 1, X.big_lines)
  tw.eq("big text: the last line", tw.rowtext(tw.rd8("currow") + tw.rd8("helprows")), X.big_last)
  tw.enter()
  tw.type("THE END")
  -- Goto line 11000: five digits.
  tw.ext("l")
  tw.type("11000")
  tw.enter()
  tw.idle(60000)
  tw.eq("goto line 11000", tw.rd32("topline") + tw.rd8("currow") + 1, 11000)
  tw.eq("goto line 11000: the line", tw.rowtext(tw.rd8("currow") + tw.rd8("helprows")), X.line_11000)
  -- The status line's line number.
  tw.check("status line: line 11000", tw.rowtext(29):find("11000", 1, true) ~= nil, tw.rowtext(29))
  -- Saved in big, where the browser is, the counts on the menu, loaded
  -- again.
  bmenu("s")
  tw.bspace()
  name("OUT.TXT")
  tw.idle(60000)
  shows("menu: the characters", tostring(X.big_chars + 8 - (X.big_lines + 1)) .. " chars")
  shows("menu: the lines", tostring(X.big_lines + 1) .. " lines")
  shows("menu: the words", tostring(X.big_words + 2) .. " words")
  bpick("l")
  bopen("OUT.TXT", 60000)
  tw.eq("big text again: lines", tw.rd32("textlines"), X.big_lines + 1)
  tw.eq("big text again: characters", tw.rd32("textchars"), X.big_chars + 8)
  clear()

  -- A file whose full path is at the limit (real.py), in folders that
  -- NextZXOS made (MKDIR): saved by Tasword with its name typed after
  -- SPACE in its folder in the browser, loaded, saved again, renamed,
  -- viewed, erased in the browser. Each step logs the path's length and
  -- what the screen shows.
  local lim = X.limdir .. "/"
  local function step(what, path)
    tw.log("%s: path of %d characters; row 0 %q, row 23 %q", what, #path,
      (srow(0):gsub(" +$", "")), (srow(23):gsub(" +$", "")))
  end
  tw.type("Found at the limit.")
  bmenu("s")
  limdir()
  tw.bspace()
  name(X.namelim)
  step("save at the limit", lim .. X.namelim)
  local ok1 = saved()
  tw.check("save at the limit: saved", ok1)
  shows("save at the limit: the menu again", "TASWORD PLUS THREE")
  tw.chord("r")
  tw.enter()
  clear()
  bmenu("l")
  limdir()
  bopen("Text_at_the_limit")
  step("load at the limit", lim .. X.namelim)
  tw.eq("loaded at the limit", first(), "Found at the limit.")
  bmenu("s")
  limdir()
  tw.bspace()
  name(X.namelim_new)
  step("save again at the limit", lim .. X.namelim_new)
  local ok2 = saved()
  tw.check("save again at the limit: saved", ok2)
  -- Rename and erase act on the entry the search highlights: with no file
  -- saved there, the keys would act on another entry, so the checks fail
  -- with no keys sent.
  bpick("n")
  if ok2 then
    limdir()
    bfind("Saved_at_the_limit")
    tw.bkey("r")
    tw.bkey("CAPS", "1")
    tw.btype(X.namelim_ren)
    tw.bkey("ENTER")
  else
    tw.check("rename at the limit: a file to rename", false)
  end
  tw.bspace()
  step("rename at the limit", lim .. X.namelim_ren)
  shows("rename: the menu again", "TASWORD PLUS THREE")
  bpick("v")
  limdir()
  bopen("Renamed_at_the_limit")
  tw.wait(50)
  step("view at the limit", lim .. X.namelim_ren)
  shows("view at the limit: the line", "Found at the limit.")
  tw.chord("SPACE")
  bpick("s")
  limdir()
  tw.bspace()
  name(X.namelim_new)
  local ok3 = saved()
  bpick("e")
  if ok3 then
    limdir()
    bfind("Saved_at_the_limit")
    tw.bkey("e")
    tw.bkey("y")
  else
    tw.check("erase at the limit: a file to erase", false)
  end
  tw.bspace()
  step("erase at the limit", lim .. X.namelim_new)
  tw.chord("r")
  tw.enter()
  clear()

  -- Into the deep folder in the browser, then a long name in it.
  bmenu("l")
  from_root("tasword", "deep", "Folder_0", "Folder_1", "Folder_2")
  bopen("A_long_name_reached")
  tw.eq("loaded from inside the folder", first(), "Found from inside its folder.")

  -- Block save by a long name, in the current folder.
  clear()
  tw.ext("b")
  tw.chord("CAPS", "6")
  tw.type("Found from inside its folder.")
  tw.ext("v")
  tw.chord("CAPS", "6")
  tw.chord("CAPS", "SYM")
  tw.press("s")
  tw.check("block save: the browser", tw.browser())
  tw.bspace()
  name((X.rel_long:gsub("%.txt$", ".blk")))
  tw.check("block save: editor", tw.idle())

  -- A print list of two files with long names.
  clear()
  tw.type("$")
  tw.enter()
  tw.type(X.list1)
  tw.enter()
  tw.type(X.list2)
  cap.buf = ""
  menu("p")
  tw.chord("CAPS", "3")
  cap.settle()
  tw.check("print list: first file", cap.buf:find("First file of the print list.", 1, true) ~= nil, cap.buf)
  tw.check("print list: second file", cap.buf:find("Second file of the print list.", 1, true) ~= nil, cap.buf)
  tw.chord("r")
  tw.enter()

  -- Data merge with a data file of a long name.
  clear()
  tw.type("Name: &N")
  cap.buf = ""
  menu("d")
  tw.press("CAPS", "3")
  tw.check("data merge: the browser", tw.browser())
  tw.bpick("Data_merge_file")
  tw.browser_gone()
  tw.chord("a")
  cap.settle()
  tw.check("data merge: first record", cap.buf:find("Name: Alice", 1, true) ~= nil, cap.buf)
  tw.check("data merge: second record", cap.buf:find("Name: Bob", 1, true) ~= nil, cap.buf)
  tw.chord("r")
  tw.enter()

  -- Back to the start folder in the browser, for Tas-Spell's files.
  bmenu("l")
  from_root("tasword")
  tw.bspace()

  -- Tas-Spell, with USER.DCT of 300 words: check text finds words past the
  -- 24th; add and delete; view, page by page.
  tw.chord("r")
  tw.enter()
  clear()
  tw.type("qxlaw qxkzw zzqqxj")
  tw.chord("SYM", "a")
  tw.chord("k")
  tw.press("ENTER")
  tw.wait(7)
  spwait()
  sp("t")
  sp("n")
  sp("n")
  -- Row 0 shows each word as it is checked; the list under it has the
  -- unknown words.
  tw.eq("check text: the unknown word listed", count("ZZQQXJ"), 2)
  tw.eq("check text: QXLAW, word 287 of the user dictionary, known", count("QXLAW"), 1)
  tw.eq("check text: QXKZW, word 286, known", count("QXKZW"), 1)
  sp("ENTER")
  sp("u")
  sp("a")
  sptype("QXMMMW")
  sp("ENTER")
  sp("d")
  sptype("QXAKW")
  sp("ENTER")
  sp("v")
  local pages = 0
  for _ = 1, 20 do
    if screen():find("USER DICTIONARY", 1, true) then break end
    pages = pages + 1
    sp("ENTER")
  end
  tw.check("view: page by page", pages >= 11, tostring(pages))
  -- A new user dictionary whose full path is at the limit: its name typed
  -- after SPACE in its folder in the browser.
  tw.press("c")
  tw.check("user dictionary: the browser", tw.browser())
  limdir()
  tw.bkey("SPACE")
  tw.browser_gone()
  spwait()
  sptype(X.udict)
  sp("ENTER")
  sp("y")
  sp("a")
  sptype("LONGPATH")
  sp("ENTER")
  sp("CAPS", "1")             -- EDIT: out of the user dictionary
  tw.press("CAPS", "1")       -- EDIT: out of Tas-Spell
  tw.wait(30)
  tw.check("main menu after Tas-Spell", screen():find("TASWORD PLUS THREE", 1, true) ~= nil)

  -- The searches that hung, each the first dictionary read of a session:
  -- wild characters with two letters that have no index entry, and view
  -- dictionary from a word after the last one.
  tw.chord("k")
  tw.press("ENTER")
  tw.wait(7)
  spwait()
  sp("w")
  sptype("ZQ")
  sp("ENTER")
  shows("wild ZQ: asks for another word", "Do you want to match another word?")
  sp("n")
  sp("v")
  sptype("ZWZ")
  sp("ENTER")
  shows("view from ZWZ: the end of the dictionary", "end of dictionary")
  sp("ENTER")
  tw.press("CAPS", "1")
  tw.wait(30)
  tw.check("main menu after the searches", screen():find("TASWORD PLUS THREE", 1, true) ~= nil)
end)
