-- The NextZXOS file browser in place of the catalogue, in a folder with
-- more entries than a screen holds, with long names and a folder: a file
-- in the folder is picked by its long name, and the browser sorts the
-- names (the files were put in reverse order), so the entry after
-- number_01 is number_02. Each pick loads the file; the program has its
-- full name: the current folder, then the long name.
local pinesy = ...
local tw = dofile(os.getenv("TW_TEST") .. "/lib.lua")(pinesy)

local function picked()
  local s = tw.mem(0x5000, 128)
  return s:sub(1, (s:find("\0", 1, true) or 129) - 1)
end

local function load()
  tw.chord("SYM", "a")
  tw.chord("l")
  tw.press("ENTER")
  return tw.browser()
end

tw.run(function()
  tw.check("editor ready", tw.ready())
  tw.check("load: the browser", load())
  tw.bpath("A_folder_with_a_long_name/inside.txt")
  tw.check("a file in a folder: editor", tw.idle())
  -- NextZXOS gives the current folder by its short names.
  local p = picked():lower()
  tw.check("a file in a folder: its full name", p:find("^c:/a_fold") ~= nil and p:find("/inside%.txt$") ~= nil, picked())
  tw.eq("a file in a folder: loaded", tw.lines()[1], "&NAlice Smith")

  -- The browser opens in that folder; EDIT goes up to the one with the
  -- long names.
  tw.check("load again: the browser", load())
  tw.bkey("CAPS", "1")
  tw.bkey("h")
  tw.btype("A_catalogue_entry_with_a_long_name_number_01")
  tw.bkey("ENTER")
  tw.bkey("CAPS", "6")
  tw.bkey("ENTER")
  tw.browser_gone()
  tw.check("sorted: editor", tw.idle())
  tw.eq("sorted: the entry after number_01, a long name in full", picked(),
    "C:/A_catalogue_entry_with_a_long_name_number_02.txt")
end)
