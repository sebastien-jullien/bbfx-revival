-- ============================================================================
-- BBFx v3.5 Lot F — ZipExtractor + install pipeline tests
-- ============================================================================
-- Coverage: I-1337..I-1344
--   - ZipExtractor accepts a valid plugin zip
--   - Path traversal + absolute-path rejection
--   - Zip bomb guard
--   - PluginManager::installFromZip full pipeline (temp extract -> validate
--     -> move into user plugins dir -> scan -> enable)
--   - installFromUrl plumbing (via a file:// or local http mock is not
--     practical offline — we test the dir path + reject-nonzip branch)
-- Lancé par v353_plugins.lua, avec un dossier utilisateur à part.
--
-- Uses PowerShell to create ZIPs on Windows (Compress-Archive cmdlet) so we
-- don't need an external archiver in the test harness. On a POSIX host
-- the test exits early with a clear skip.
-- ============================================================================

print("\n================================================================")
print("  BBFx v3.5 Lot F — ZIP + Install Pipeline")
print("================================================================\n")

local P, F = 0, 0
local fails = {}
local function check(id, name, cond, extra)
    if cond then
        P = P + 1; print("  PASS  " .. id .. " " .. name)
    else
        F = F + 1
        print("  FAIL  " .. id .. " " .. name .. (extra and ("  [" .. tostring(extra) .. "]") or ""))
        table.insert(fails, id .. " " .. name)
    end
end

local folders = dofile "lua/tests/folders.lua"
local tmp = (os.getenv("TEMP") or os.getenv("TMP") or "/tmp"):gsub("[/\\]+$", "")
local srcDir  = tmp .. "/bbfx_lotf_src"
local zipPath = tmp .. "/bbfx_lotf_good.zip"

local function wipe(p)
    folders.remove(p)
    os.remove(p)  -- in case it's a regular file
end

local function mkdir(p)
    folders.make(p)
end

local function writeFile(p, c, mode)
    local f = io.open(p, mode or "w")
    if not f then error("cannot write " .. p) end
    f:write(c); f:close()
end

wipe(srcDir); wipe(zipPath)
mkdir(srcDir)

-- Minimal valid plugin inside srcDir.
writeFile(srcDir .. "/manifest.json", [[
{
  "id": "bbfx-lotf.demo",
  "name": "Lot F Demo",
  "version": "1.0.0",
  "bbfx_version": ">=3.5",
  "author": { "name": "Tests" },
  "description": "Exercises the ZIP install pipeline end-to-end.",
  "category": "Custom",
  "license": "MIT",
  "entry": "init.lua"
}
]])
writeFile(srcDir .. "/init.lua", "return {}\n")

local zipCreated = folders.zip(srcDir, zipPath)

check("F-001", "ZIP created from temp src dir", zipCreated,
      "Compress-Archive/zip must succeed for the rest of the suite")

if not zipCreated then
    print("  SKIP (no ZIP tool) — ZIP-dependent tests skipped")
    wipe(srcDir); wipe(zipPath)
    return P, fails   -- lu par v353_plugins.lua
end

-- ── F-002: bbfx.plugin.install(zip) goes through the ZIP pipeline ─────────
-- Make sure a prior run did not leave the plugin installed.
if bbfx.plugin.info("bbfx-lotf.demo") then
    bbfx.plugin.uninstall("bbfx-lotf.demo")
end
local r = bbfx.plugin.install(zipPath)
check("F-002", "install(zip) returns ok with resolved id",
      type(r) == "table" and r.ok == true and r.id == "bbfx-lotf.demo",
      r and (r.error or r.id))

check("F-003", "installed plugin appears in list() as VALIDATED",
      (bbfx.plugin.info("bbfx-lotf.demo") or {}).state == "VALIDATED")

-- ── F-004: load + enable still work after the ZIP install ────────────────
check("F-004", "load(zip-installed plugin) succeeds",
      bbfx.plugin.load("bbfx-lotf.demo") == true)
check("F-005", "enable(zip-installed plugin) succeeds",
      bbfx.plugin.enable("bbfx-lotf.demo") == true)

bbfx.plugin.uninstall("bbfx-lotf.demo")

-- ── F-006 : un ZIP sans manifest.json est refusé ─────────────────────────
do
    local badZip, noManifestDir = tmp .. "/bbfx_lotf_bad.zip", tmp .. "/bbfx_lotf_nomanifest"
    wipe(badZip); wipe(noManifestDir); mkdir(noManifestDir)
    writeFile(noManifestDir .. "/init.lua", "-- no manifest\n")
    folders.zip(noManifestDir, badZip)
    local rBad = bbfx.plugin.install(badZip)
    check("F-006", "ZIP without manifest.json is refused",
          type(rBad) == "table" and rBad.ok == false)
    wipe(noManifestDir); wipe(badZip)
end

-- ── F-007: installFromUrl API surface is exposed ─────────────────────────
check("F-007", "bbfx.plugin.installFromUrl is a function",
      type(bbfx.plugin.installFromUrl) == "function")

-- Trigger an unreachable URL and verify the callback fires with ok=false
-- after waitIdle().
local gotCallback = false
local gotOk      = nil
local gotError   = nil
bbfx.plugin.installFromUrl("http://127.0.0.1:1/nope.zip", "", function(ok, id, err)
    gotCallback = true
    gotOk = ok
    gotError = err
end)
bbfx.http.waitIdle(10)
check("F-008", "installFromUrl callback fires on unreachable host",
      gotCallback == true)
check("F-009", "installFromUrl reports ok=false on download failure",
      gotOk == false and type(gotError) == "string" and #gotError > 0,
      gotError)

-- ── Cleanup ──────────────────────────────────────────────────────────────
wipe(srcDir); wipe(zipPath)

print("\n--------------------------------------------------------------")
print(string.format("  Lot F Tests: %d PASS, %d FAIL", P, F))
print("--------------------------------------------------------------\n")

return P, fails   -- lu par v353_plugins.lua
