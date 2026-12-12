# The map editor's batch mode -VRTILEDUMP (Vengeance\VRMapBatch.h): every map of the layers the game reads is loaded,
# none is saved, and for each a line of fingerprints is written: what it draws in each tile layer, the structures
# standing in it, the ground and the cost of every step. Two builds whose tile lists differ must give the same lines.
# Modelled on stock-test\tools\tank_places.ps1, with a stack of its own: vfs_config.VengeanceTileDump.ini is
# vfs_config.VengeanceMapResave.ini written to Profiles\UserProfile_TileDump, which is emptied before a run.
# -Overlay <folder>: its files are copied into that profile first; the editor reads its write profile as the top
# layer, so this puts files in front of the game's data for this run only (the wire's files before the data has them).
# -Detail <file>: maps (a file name a line) whose every tile is also written out in words.
# -Place <map file name>: that map also gets pool tiles put in, is saved as VRPOOL_<map> into the profile and read back
# (a build with the tile pool only); the saved copy is kept in the report folder.
# Compare with a run made WITHOUT -Place: the extra save and load give every structure of the maps after that one
# another serial number, which the comparison reports as a difference in "structures".
# Ja2.ini is put back afterwards. Nothing in gamedir, gamedir-vr or Fixes is written.
# The logs end in <TestDir>\reports\tiledump\<Label>; compare two labels with tile_dump_compare.py.
#
#   & tile_dump.ps1 -Label before -Exe C:\Vengeance\stock-test\vr-build-tiles-baseline\JA2MAPEDITOR.exe
#   & tile_dump.ps1 -Label after  -Exe C:\Vengeance\stock-test\vr-build-tiles\JA2MAPEDITOR.exe -Overlay <folder>
# Run it under pwsh 7. Exit code: 0 done; 1 still running at the give-up time; 2 an editor or game is already
# running; 5 it stalled.
param(
  [Parameter(Mandatory)] [string] $Label,
  [Parameter(Mandatory)] [string] $Exe,
  [string] $Overlay = "",
  [string] $Detail = "",
  [string] $Place = "",
  [string] $TestDir = "C:\Vengeance\stock-test",
  [int] $GiveUpSeconds = 2400,
  [int] $MaxStarts = 8,
  [int] $StallSeconds = 120
)
$ErrorActionPreference = 'Stop'
if (Get-Process -Name JA2MAPEDITOR, JA2 -ErrorAction SilentlyContinue) { "an editor or game is already running; not starting"; exit 2 }
if (-not (Test-Path $Exe)) { throw "no editor at $Exe" }

$name = "VengeanceTileDump"
$out = Join-Path $TestDir "Profiles\UserProfile_TileDump"
if (Test-Path $out) { Remove-Item $out -Recurse -Force }
New-Item -ItemType Directory -Force $out | Out-Null
$from = Join-Path $TestDir "Profiles\UserProfile_MapResave"
foreach ($f in 'Ja2_Settings.ini', 'Ja2_Features.ini', 'ja2_mp.ini') { if (Test-Path (Join-Path $from $f)) { Copy-Item (Join-Path $from $f) $out -Force } }
if ($Overlay) { Copy-Item (Join-Path $Overlay '*') $out -Recurse -Force; "overlay: $(@(Get-ChildItem $Overlay -Recurse -File).Count) files from $Overlay" }
$vfs = Get-Content (Join-Path $TestDir "vfs_config.VengeanceMapResave.ini") -Raw
$vfs = $vfs.Replace("Profiles\UserProfile_MapResave", "Profiles\UserProfile_TileDump")
if ($vfs -notmatch "UserProfile_TileDump") { throw "could not point the stack at its own profile" }
Set-Content (Join-Path $TestDir "vfs_config.$name.ini") $vfs -NoNewline
$iniText = Get-Content (Join-Path $TestDir "Ja2.VengeanceMapResave.ini") -Raw
Set-Content (Join-Path $TestDir "Ja2.$name.ini") $iniText.Replace("vfs_config.VengeanceMapResave.ini", "vfs_config.$name.ini") -NoNewline

$ini = Join-Path $TestDir "Ja2.ini"
$bak = Join-Path $TestDir "Ja2.ini.before-tile-dump"
$batchLog = Join-Path $TestDir "vr_map_batch.log"
$dumpLog = Join-Path $TestDir "vr_tiledump.log"
$detailHere = Join-Path $TestDir "vr_tiledump_detail.txt"
$placeHere = Join-Path $TestDir "vr_tiledump_place.txt"
Remove-Item $batchLog, $dumpLog, $detailHere, $placeHere -ErrorAction SilentlyContinue
Remove-Item (Join-Path $TestDir "vr_tiledump_*.txt") -ErrorAction SilentlyContinue
if ($Detail) { Copy-Item $Detail $detailHere -Force }
if ($Place) { Set-Content $placeHere $Place }
Copy-Item $ini $bak -Force
Copy-Item (Join-Path $TestDir "Ja2.$name.ini") $ini -Force
$code = 0
$peak = 0
$lines = { if (Test-Path $batchLog) { @(Get-Content $batchLog) } else { @() } }
try {
  $passStart = Get-Date
  $stalls = 0
  for ($run = 1; $run -le $MaxStarts; $run++) {
    $start = Get-Date
    $before = @(& $lines).Count
    $p = Start-Process -FilePath $Exe -WorkingDirectory $TestDir -ArgumentList "-VRTILEDUMP" -PassThru
    "== $Exe -VRTILEDUMP (start $run) pid $($p.Id) at $($start.ToString('HH:mm:ss')), $before maps done before"
    $lastCount = $before; $lastChange = Get-Date; $stalled = $false
    while (-not $p.HasExited) {
      Start-Sleep -Seconds 2
      $p.Refresh()
      if (-not $p.HasExited -and $p.PeakWorkingSet64 -gt $peak) { $peak = $p.PeakWorkingSet64 }
      $now = @(& $lines)
      if ($now.Count -ne $lastCount) { $lastCount = $now.Count; $lastChange = Get-Date }
      if (((Get-Date) - $lastChange).TotalSeconds -gt $StallSeconds) {
        "STALLED for ${StallSeconds}s after $($now.Count) maps: stopping this start"
        Stop-Process -Id $p.Id -Force
        $stalled = $true
        break
      }
      if (((Get-Date) - $passStart).TotalSeconds -gt $GiveUpSeconds) { "STILL RUNNING after ${GiveUpSeconds}s: not stopped; close the editor by hand"; $code = 1; break }
    }
    if ($code) { break }
    $p.WaitForExit(5000) | Out-Null
    $now = @(& $lines)
    "== start $run closed after $([int]((Get-Date) - $start).TotalSeconds)s: $($now.Count - $before) maps more"
    $last = if ($now.Count) { $now[-1] } else { '' }
    if ($stalled) {
      $stalls++
      if ($now.Count -eq $before -or $stalls -ge 3) { "it stalled without getting further: giving up"; $code = 5; break }
      continue
    }
    if ($last -match "`tRESTART`t") { continue }
    break
  }
  "== finished after $([int]((Get-Date) - $passStart).TotalSeconds)s; the editor's largest working set: $([int]($peak / 1MB)) MB"
} finally {
  Copy-Item $bak $ini -Force
  Remove-Item $bak -Force
  "Ja2.ini put back"
}
$rep = Join-Path $TestDir "reports\tiledump\$Label"
if (Test-Path $rep) { Remove-Item $rep -Recurse -Force }
New-Item -ItemType Directory -Force $rep | Out-Null
if (Test-Path $batchLog) { Move-Item $batchLog (Join-Path $rep "batch.log") -Force }
if (Test-Path $detailHere) { Remove-Item $detailHere -Force }
if (Test-Path $placeHere) { Remove-Item $placeHere -Force }
Get-ChildItem (Join-Path $out "MAPS") -Filter "VRPOOL_*" -ErrorAction SilentlyContinue | Copy-Item -Destination $rep -Force
Get-ChildItem (Join-Path $TestDir "vr_tiledump_*.txt") -ErrorAction SilentlyContinue | Move-Item -Destination $rep -Force
if (Test-Path $dumpLog) {
  Move-Item $dumpLog (Join-Path $rep "tiledump.log") -Force
  "maps dumped: $(@(Get-Content (Join-Path $rep 'tiledump.log')).Count) -> $rep\tiledump.log"
}
Set-Content (Join-Path $rep "run.txt") "exe $Exe`noverlay $Overlay`nlargest working set MB $([int]($peak / 1MB))`nseconds $([int]((Get-Date) - $passStart).TotalSeconds)"
exit $code
