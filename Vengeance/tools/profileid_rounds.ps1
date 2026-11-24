# Repeat "analysis build, then retype what it reports" until a round retypes nothing more.
# Each round's rewriter output is kept as <LogDir>\round<N>.txt. What remains at the end needs manual work.
# usage: profileid_rounds.ps1 -LogDir <folder> [-MaxRounds 12]
param([Parameter(Mandatory)] [string] $LogDir, [int] $MaxRounds = 12)
$tools = $PSScriptRoot
$root = (Resolve-Path (Join-Path $tools '..\..')).Path
New-Item -ItemType Directory -Force $LogDir | Out-Null
for ($i = 1; $i -le $MaxRounds; $i++) {
  & cmd /c "`"$tools\profileid_analysis.cmd`" `"$LogDir`"" | Out-Null
  $errors = (Select-String -Path "$LogDir\build.log" -Pattern '\): (fatal )?error ' | Measure-Object).Count
  $out = "$LogDir\round$i.txt"
  python -I "$tools\profileid_fix.py" $root "$LogDir\build.log" > $out 2>&1
  $head = Get-Content $out -TotalCount 1
  "round ${i}: $head; compile errors: $errors"
  if ($errors -gt 0) { "stopping: the analysis build has compile errors"; break }
  if ($head -match '; 0 declarations retyped') { break }
}
