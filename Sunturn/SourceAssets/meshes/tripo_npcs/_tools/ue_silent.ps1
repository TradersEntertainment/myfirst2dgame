# Silent Unreal runs for the Tripo diorama round (the project's "silent path", docs/handoff/briefs/pc_silent_path.md):
# hidden, off-screen, no sound, never -log; a watchdog ends the process by its id if any of its windows becomes
# visible, if it takes the foreground, or when -TimeoutSec has passed.
#
# Typed at a PowerShell prompt (PowerShell 7 or Windows PowerShell 5.1), in this folder:
#   .\ue_silent.ps1 -Mode import
#   .\ue_silent.ps1 -Mode import -Only pk_dio_kap,pk_dio_prg
#   .\ue_silent.ps1 -Mode shot -Tag prg_ch4_parted -Probe probe_chapter4 -Extra '-SunturnPartDiorama' -NoHud -ResX 1600 -ResY 900
# As a process of its own, from cmd.exe, a .bat file, Git Bash or a PowerShell prompt, in this folder ("pwsh" in
# place of "powershell" is PowerShell 7):
#   powershell -NoProfile -File ue_silent.ps1 -Mode import -Only pk_dio_kap,pk_dio_prg
#   powershell -NoProfile -File ue_silent.ps1 -Mode shot -Tag prg_ch4_parted -Probe probe_chapter4 -Extra "-SunturnPartDiorama" -NoHud -ResX 1600 -ResY 900
# (cmd.exe does not take single quotes as quotes: they would reach the game as part of the switch and the still
# would be taken without it. An -Extra that arrives with such a quote is refused.)
#
# import: runs _tools\import_tripo_npcs.py in the editor (a copy of the diorama round's runner; only these four lines differ) (off-screen, unattended) and prints its log lines.
# shot:   starts the game off-screen, lets it take one still after <Shot> seconds, copies the PNG to OutDir\<Tag>.png.
#         OutDir\<Tag>.png and .jpg are deleted before the start; the new picture is copied there only when the
#         watchdog, the capture and the report have all been found in order.
#
# Other parameters, each given by its name: -Engine <engine folder> (default D:\Epic Games\UE_5.8); -Project
# <.uproject> (default: the Sunturn.uproject three folders above the round folder; Saved is found beside it);
# -OutDir <folder> (default <round>\verify); -Shot <seconds>; -ResX / -ResY; -Jobs <job file> (import);
# -AllowStandins (shot: slots that are not on the hero buildings only warn); -TimeoutSec (the watchdog's time
# limit, default 900); -BusyWaitSec (how long to wait for another Unreal to end, default 60).
#
# The last line printed starts with OK, FAILED or ABORT and names the exit code:
#    0  clean. import: watchdog clean, the result file is there and its "ok" is true.
#       shot: watchdog clean, the capture of this run copied, the game's own report shows the hero meshes.
#    2  ABORT, nothing started or changed: a wrong argument or a missing file.
#    3  ABORT, nothing started or changed: another Unreal is running (it is never touched).
#    4  ABORT: the run could not be prepared or started (the line says what).
#   10 / 11 / 12   the watchdog ended Unreal: a visible window / it took the foreground / the time limit.
#   20 / 21 / 22   import: no result file / its "ok" is not true / it cannot be read.
#   30 / 31 / 32   shot: no capture of this run / no report of this run / the report does not show the hero meshes.
#   40  shot: Saved\SunturnProgress.json could not be put back.
#   50  an error in this script after the start (the Unreal it started is stopped first).
#
# Around a run: every Saved\Logs\*.log that is not yet in Saved\TripoDiorama\engine_logs_before is copied there
# first (the engine rotates old logs away); the run's own log goes to Saved\TripoDiorama\logs afterwards; a shot
# puts Saved\SunturnProgress.json back as it was (the game rewrites it at every start; while the game runs, a copy
# of the file lies in Saved\TripoDiorama\progress_before).
[CmdletBinding(PositionalBinding = $false)]
param(
  [Parameter(Mandatory = $true)][ValidateSet('import', 'shot')][string]$Mode,
  [string]$Engine = 'D:\Epic Games\UE_5.8',
  [string]$Project = '',
  [string]$Tag = 'shot',
  [string]$Probe = 'probe_feel',
  [string]$Extra = '',
  [int]$Shot = 10,
  [int]$ResX = 1920,
  [int]$ResY = 1080,
  [string]$OutDir = '',
  [string]$Jobs = '',
  [string[]]$Only = @(),
  [switch]$NoHud,
  [switch]$AllowStandins,
  [ValidateRange(1, 86400)][int]$TimeoutSec = 900,
  [ValidateRange(0, 86400)][int]$BusyWaitSec = 60
)
$ErrorActionPreference = 'Stop'

function Get-FullPath([string]$path) {
  # The full path of a typed one, also when nothing is there yet.
  try { return $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($path) } catch { return $path }
}

function Get-Stamp([string]$path) {
  # Size and write time of a file, '' when there is none: tells a file this run wrote from one that lay there before.
  if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { return '' }
  $item = Get-Item -LiteralPath $path -Force
  return ('{0}:{1}' -f $item.Length, $item.LastWriteTimeUtc.Ticks)
}

function Write-OlderPictures {
  # Where nothing was started an older picture of this tag may still lie in OutDir: say so, it is not this run's.
  if ($Mode -ne 'shot' -or $Tag -cnotmatch '^[A-Za-z0-9_]+$') { return }
  foreach ($ext in '.png', '.jpg') {
    $older = Join-Path $OutDir ($Tag + $ext)
    if (Test-Path -LiteralPath $older -PathType Leaf) { Write-Output "note: the older picture $older is still there (nothing was started)" }
  }
}

function Stop-Unstarted([int]$number, [string]$why) {
  # For whatever is found before Unreal is started: one line and the exit code. Nothing has been touched by then.
  Write-OlderPictures
  Write-Output "ABORT (exit $number): $why"
  exit $number
}

function Copy-LogsAside([string]$from, [string]$to) {
  # Copies every *.log of $from that is not yet in $to (same name and size) and returns how many it copied.
  # A log that meets another log of its name there does not replace it: it is stored with its write time in the name.
  $copied = 0
  if (-not (Test-Path -LiteralPath $from -PathType Container)) { return $copied }
  foreach ($file in @(Get-ChildItem -LiteralPath $from -File | Where-Object { $_.Extension -eq '.log' })) {
    $name = $file.Name
    $turn = 0
    while ($true) {
      $target = Join-Path $to $name
      if (-not (Test-Path -LiteralPath $target)) {
        Copy-Item -LiteralPath $file.FullName -Destination $target
        $copied++
        break
      }
      if ((Get-Item -LiteralPath $target -Force).Length -eq $file.Length) { break }
      $turn++
      $name = $file.BaseName + '.' + $file.LastWriteTimeUtc.ToString('yyyyMMdd_HHmmss', [Globalization.CultureInfo]::InvariantCulture)
      if ($turn -gt 1) { $name += "_$turn" }
      $name += $file.Extension
    }
  }
  return $copied
}

function Test-Png([string]$path) {
  # True for a whole PNG file: the signature at its start and the IEND chunk at its end (a save that was cut off
  # leaves an empty or a shortened file).
  $head = 137, 80, 78, 71, 13, 10, 26, 10
  $tail = 0, 0, 0, 0, 73, 69, 78, 68, 174, 66, 96, 130
  $first = New-Object byte[] 8
  $last = New-Object byte[] 12
  $stream = [IO.File]::OpenRead($path)
  try {
    if ($stream.Length -lt 20) { return $false }
    $null = $stream.Read($first, 0, 8)
    $null = $stream.Seek(-12, [IO.SeekOrigin]::End)
    $null = $stream.Read($last, 0, 12)
  }
  finally { $stream.Dispose() }
  for ($i = 0; $i -lt 8; $i++) { if ($first[$i] -ne $head[$i]) { return $false } }
  for ($i = 0; $i -lt 12; $i++) { if ($last[$i] -ne $tail[$i]) { return $false } }
  return $true
}

function Read-ImportResult([string]$path) {
  # What _work\ue_import_result.json says: Readable (it is JSON), Ok (its "ok" is a real true, not a missing one
  # and not the text "true"), Errors (the texts of its "errors" list).
  $answer = $null
  try { $answer = Get-Content -LiteralPath $path -Raw -Encoding UTF8 | ConvertFrom-Json } catch { }
  $said = New-Object psobject -Property @{ Readable = ($null -ne $answer); Ok = $false; Errors = @() }
  if ($null -ne $answer) {
    $ok = $answer.PSObject.Properties['ok']
    $listed = $answer.PSObject.Properties['errors']
    $said.Ok = [bool]($ok -and ($ok.Value -is [bool]) -and $ok.Value)
    if ($listed) { $said.Errors = @($listed.Value | Where-Object { $_ }) }
  }
  return $said
}

function Get-DioramaMeshes([string]$reportPath) {
  # The lines "mesh pk_dio_<cc>_L: <source> <object path> size_m (...)" of the game's own report (written by
  # DescribeForReport in SunturnAssetLibrary.cpp): where each half of a living diorama came from in that run.
  # A hero building reads "manifest /Game/Sunturn/Gen/TripoDiorama/..."; a stand-in comes from Gen/Kit; a slot whose
  # manifest path did not load reads "convention ..." or "placeholder /Engine/BasicShapes/Cube.Cube".
  foreach ($line in [IO.File]::ReadAllLines($reportPath)) {
    if ($line -cmatch '^mesh (pk_dio_\w+_[LR]): (\S+) (\S+)') {
      $hero = ($Matches[2] -ceq 'manifest') -and $Matches[3].StartsWith('/Game/Sunturn/Gen/TripoDiorama/', [StringComparison]::Ordinal)
      New-Object psobject -Property @{ Id = $Matches[1]; Source = $Matches[2]; Path = $Matches[3]; Hero = $hero }
    }
  }
}

$tools = $PSScriptRoot
$round = Split-Path -Parent $tools
# The default project is worked out here and not in the param block: under "powershell -File" Windows PowerShell 5.1
# does not know $PSScriptRoot yet while it fills in parameter defaults.
if ($Project) { $Project = Get-FullPath $Project }
else { $Project = Join-Path (Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $round))) 'Sunturn.uproject' }
$Engine = Get-FullPath $Engine
$bin = Join-Path $Engine 'Engine\Binaries\Win64'
$saved = Join-Path (Split-Path -Parent $Project) 'Saved'
if ($OutDir) { $OutDir = Get-FullPath $OutDir } else { $OutDir = Join-Path $round 'verify' }
$log = Join-Path $saved ('Logs\' + [IO.Path]::GetFileNameWithoutExtension($Project) + '.log')
$keep = Join-Path $saved 'TripoDiorama\logs'                       # under Saved (git-ignored): engine logs carry machine and user paths
$keepBefore = Join-Path $saved 'TripoDiorama\engine_logs_before'   # the logs that lay in Saved\Logs before a run of this script
$held = Join-Path $saved 'TripoDiorama\progress_before'            # the owner's progress file while a shot runs

Add-Type @"
using System; using System.Runtime.InteropServices;
public static class SunturnSilentWatch { public delegate bool EnumProc(IntPtr h, IntPtr p);
 [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc f, IntPtr p);
 [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
 [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
 [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
 public static int VisibleFor(uint pid){ int n=0; EnumWindows((h,p)=>{ uint q; GetWindowThreadProcessId(h,out q); if(q==pid && IsWindowVisible(h)) n++; return true; }, IntPtr.Zero); return n; }
 public static uint FgPid(){ uint q; GetWindowThreadProcessId(GetForegroundWindow(), out q); return q; } }
"@ -ErrorAction SilentlyContinue

function Wait-Silently($proc, [int]$timeout) {
  # Only the process this script started is ever stopped, by its id. The stop itself never throws: the process
  # may have ended by itself between the look and the stop.
  $clock = [Diagnostics.Stopwatch]::StartNew()
  $id = [uint32]$proc.Id
  while (-not $proc.HasExited -and $clock.Elapsed.TotalSeconds -lt $timeout) {
    Start-Sleep -Milliseconds 100
    if ([SunturnSilentWatch]::VisibleFor($id) -gt 0) { Stop-Process -Id $proc.Id -Force -ErrorAction SilentlyContinue; return 'KILLED (visible window)' }
    if ([SunturnSilentWatch]::FgPid() -eq $id) { Stop-Process -Id $proc.Id -Force -ErrorAction SilentlyContinue; return 'KILLED (took foreground)' }
  }
  if (-not $proc.HasExited) { Stop-Process -Id $proc.Id -Force -ErrorAction SilentlyContinue; return "KILLED (timeout ${timeout}s)" }
  return 'clean'
}

# --- Nothing is started or changed before all of this holds --------------------------------------------------
if (-not ('SunturnSilentWatch' -as [type])) { Stop-Unstarted 2 'the watchdog helper did not compile; nothing is started without it.' }
$exe = Join-Path $bin 'UnrealEditor.exe'
if ($Mode -eq 'import') { $exe = Join-Path $bin 'UnrealEditor-Cmd.exe' }
if (-not (Test-Path -LiteralPath $exe -PathType Leaf)) { Stop-Unstarted 2 "$exe is not there (-Engine names the engine folder, the one that holds Engine\Binaries)." }
if (-not (Test-Path -LiteralPath $Project -PathType Leaf)) { Stop-Unstarted 2 "$Project is not there (-Project names the .uproject file)." }
if ($Mode -eq 'import') {
  $script = Join-Path $tools 'import_tripo_npcs.py'
  $result = Join-Path $round '_work\ue_import_result.json'
  if (-not (Test-Path -LiteralPath $script -PathType Leaf)) { Stop-Unstarted 2 "$script is not there." }
  if ($Jobs) {
    $Jobs = Get-FullPath $Jobs      # the editor runs in a folder of its own: it would not find a relative path
    if (-not (Test-Path -LiteralPath $Jobs -PathType Leaf)) { Stop-Unstarted 2 "the job file $Jobs is not there." }
  }
  # "-Only a,b" arrives as two strings when it is typed at a PowerShell prompt and as one ("a,b") through -File.
  $ids = @($Only | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim() } | Where-Object { $_ })
}
else {
  # The game checks both names itself (SunturnDirector.cpp) and silently goes on without one it does not like.
  if ($Tag -cnotmatch '^[A-Za-z0-9_]+$') { Stop-Unstarted 2 "-Tag '$Tag': the game takes only A-Z, a-z, 0-9 and _ in a shot name; it would ignore this one and write no report for it." }
  if ($Probe -cnotmatch '^[a-z0-9_]+$') { Stop-Unstarted 2 "-Probe '$Probe': the game takes only a-z, 0-9 and _ in a probe name; it would ignore this one and load probe.json." }
  if ($Extra.Contains("'") -or $Extra.TrimStart().StartsWith('"', [StringComparison]::Ordinal)) {
    Stop-Unstarted 2 "-Extra arrived with a quote character in it ($Extra): Unreal would not see the switch. In cmd.exe write the value in double quotes or without quotes."
  }
  if ($Extra -match '(^|\s)-log(\s|$)') { Stop-Unstarted 2 '-Extra asks for -log: its console window is visible and takes the focus (the silent path forbids it). Read the kept log instead.' }
}

# One Unreal at a time. A run that has just ended can linger for a few seconds while it shuts down.
# Another Unreal is never touched: wait for it, then give up.
$waited = 0
while ((Get-Process -Name 'UnrealEditor', 'UnrealEditor-Cmd' -ErrorAction SilentlyContinue) -and $waited -lt $BusyWaitSec) {
  Start-Sleep -Seconds 1
  $waited++
}
if (Get-Process -Name 'UnrealEditor', 'UnrealEditor-Cmd' -ErrorAction SilentlyContinue) {
  Stop-Unstarted 3 'an Unreal process is already running; not starting another one.'
}

# --- The run -------------------------------------------------------------------------------------------------
$problems = New-Object System.Collections.Generic.List[object]   # what makes this run a failed one; the first names the exit code
$warnings = New-Object System.Collections.Generic.List[string]
$facts = New-Object System.Collections.Generic.List[string]      # what the last line of a clean run says
function Add-Problem([int]$number, [string]$text) {
  $problems.Add((New-Object psobject -Property @{ Code = $number; Text = $text }))
}

$p = $null
$envBefore = @{}
$progress = Join-Path $saved 'SunturnProgress.json'
$progressKnown = $false      # true once this run knows what the file was before it
$progressExisted = $false
$progressBytes = $null
$progressTime = $null
$progressCopy = ''
$progressNote = ''
$progressError = ''
$clock = [Diagnostics.Stopwatch]::StartNew()
try {
  # The engine keeps only its newest logs: what lies in Saved\Logs now (other people's runs too) is copied aside first.
  New-Item -ItemType Directory -Force -Path $keep, $keepBefore | Out-Null
  $aside = Copy-LogsAside (Join-Path $saved 'Logs') $keepBefore
  if ($aside -gt 0) { Write-Output "engine logs: $aside file(s) of Saved\Logs copied to $keepBefore before the run" }
  $logBefore = Get-Stamp $log

  if ($Mode -eq 'import') {
    foreach ($name in 'SUNTURN_SETUP_DISABLE', 'SUNTURN_TRIPO_DIORAMA_JOBS', 'SUNTURN_TRIPO_NPCS_ONLY') {
      $envBefore[$name] = [Environment]::GetEnvironmentVariable($name, 'Process')
    }
    $env:SUNTURN_SETUP_DISABLE = '1'
    $env:SUNTURN_TRIPO_DIORAMA_JOBS = $Jobs
    $env:SUNTURN_TRIPO_NPCS_ONLY = ($ids -join ',')
    if (Test-Path -LiteralPath $result) { Remove-Item -LiteralPath $result -Force }
    # The editor proper (not the -run=pythonscript commandlet): only there does the StaticMeshEditorSubsystem exist,
    # which the script needs to switch Nanite off.  Same line as the project's other import scripts.
    $argLine = '"' + $project + '" -ExecutePythonScript="' + $script + '" -nop4 -nosplash -unattended -nosound -RenderOffScreen'
    $p = Start-Process -FilePath $exe -ArgumentList $argLine -WindowStyle Hidden -PassThru
  }
  else {
    $shotDir = Join-Path $saved 'Screenshots\WindowsEditor'
    $report = Join-Path $saved "SunturnDiagnostics-$Tag.txt"
    $target = Join-Path $OutDir "$Tag.png"
    $reportBefore = Get-Stamp $report
    $shotsBefore = @{}
    if (Test-Path -LiteralPath $shotDir -PathType Container) {
      Get-ChildItem -LiteralPath $shotDir -File | Where-Object { $_.Extension -eq '.png' } | ForEach-Object { $shotsBefore[$_.Name] = Get-Stamp $_.FullName }
    }
    # The game rewrites Saved\SunturnProgress.json at every start (the chapter it shows becomes "last_chapter").
    # A verification still must not change which chapter the owner's title screen offers: the file is kept in
    # memory and, in case this script is cut off, as a copy under Saved\TripoDiorama\progress_before.
    $left = @(Get-ChildItem -LiteralPath $held -File -ErrorAction SilentlyContinue)
    if ($left.Count -gt 0) { Write-Output "note: $held still holds $($left.Count) progress file(s) of runs that were cut off (the owner's file as it was before each of them)" }
    $progressExisted = Test-Path -LiteralPath $progress -PathType Leaf
    if ($progressExisted) {
      $progressBytes = [IO.File]::ReadAllBytes($progress)
      $progressTime = (Get-Item -LiteralPath $progress -Force).LastWriteTimeUtc
      New-Item -ItemType Directory -Force -Path $held | Out-Null
      $progressCopy = Join-Path $held ('SunturnProgress.' + (Get-Date).ToString('yyyyMMdd_HHmmss', [Globalization.CultureInfo]::InvariantCulture) + ".$PID.json")
      Copy-Item -LiteralPath $progress -Destination $progressCopy -Force
    }
    $progressKnown = $true
    # A run that fails must not leave an older picture behind to be taken for its own.
    New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
    foreach ($ext in '.png', '.jpg') {
      $old = Join-Path $OutDir ($Tag + $ext)
      if (Test-Path -LiteralPath $old) { Remove-Item -LiteralPath $old -Force }
    }
    $hud = if ($NoHud) { ' -SunturnNoHud' } else { '' }
    $argLine = '"' + $project + '" -game -windowed -ResX=' + $ResX + ' -ResY=' + $ResY + ' -ForceRes -RenderOffScreen -nosplash -nosound' +
               ' -ExecCmds="r.SetRes ' + $ResX + 'x' + $ResY + 'w" -SunturnProbeFile=' + $Probe + ' ' + $Extra + $hud +
               ' -SunturnShot=' + $Shot + ' -SunturnShotName=' + $Tag + ' -SunturnShotQuit'
    $p = Start-Process -FilePath $exe -ArgumentList $argLine -WindowStyle Hidden -PassThru
  }
  try { $null = $p.Handle } catch { }   # an open handle keeps the id ours: Windows does not hand it out again meanwhile
  $state = Wait-Silently $p $TimeoutSec
  try { $null = $p.WaitForExit(10000) } catch { }
  $secs = [int]$clock.Elapsed.TotalSeconds
  $engineExit = 'unknown'
  try { if ($p.HasExited) { $engineExit = [string]$p.ExitCode } } catch { }
  if ($state -ne 'clean') {
    $number = 12
    if ($state -like '*visible window*') { $number = 10 } elseif ($state -like '*took foreground*') { $number = 11 }
    Add-Problem $number "the watchdog ended Unreal: $state"
  }
  # The engine's log belongs to this run only if it changed since the start (the engine moves the old one away
  # and writes a new one); an unchanged log is some earlier run's.
  $logMine = $false
  $logNow = Get-Stamp $log
  if ($logNow -and $logNow -ne $logBefore) { $logMine = $true }

  if ($Mode -eq 'import') {
    Write-Output "import: watchdog $state, $secs s, exit code $engineExit"
    if ($logMine) {
      $kept = Join-Path $keep ('import_' + (Get-Date).ToString('yyyyMMdd_HHmmss', [Globalization.CultureInfo]::InvariantCulture) + '.log')
      Copy-Item -LiteralPath $log -Destination $kept -Force
      Write-Output "engine log of this run: $kept"
      Select-String -LiteralPath $log -Pattern '\[tripo_npcs\]|Traceback|Error: |LogPython: Error|LogInterchange.*(Warning|Error)|missing usage flag' |
        Select-Object -First 80 | ForEach-Object { $_.Line.Substring(0, [Math]::Min(400, $_.Line.Length)) }
    }
    else { Write-Output "no engine log of this run at $log" }
    $facts.Add("watchdog clean, $secs s")
    if (-not (Test-Path -LiteralPath $result -PathType Leaf)) { Add-Problem 20 'NO RESULT FILE: the import script did not finish' }
    else {
      Write-Output "result file: $result"
      $answer = Read-ImportResult $result
      if (-not $answer.Readable) { Add-Problem 22 "the result file cannot be read as JSON ($result)" }
      elseif ($answer.Ok) { $facts.Add('the result file says "ok": true') }
      else {
        foreach ($item in ($answer.Errors | Select-Object -First 10)) {
          $text = [string]$item
          Write-Output ('  error: ' + $text.Substring(0, [Math]::Min(400, $text.Length)))
        }
        Add-Problem 21 ('the result file says "ok" is not true (' + $answer.Errors.Count + ' error(s) listed in it)')
      }
    }
  }
  else {
    # Two runs must never trade pictures: the log also has to name this shot on its command line.
    $logWhy = "the engine wrote no log of this run to $log"
    if ($logMine -and -not (Select-String -LiteralPath $log -CaseSensitive -List -Pattern ('Command Line:.*-SunturnShotName=' + $Tag + '(\s|$)'))) {
      $logMine = $false
      $logWhy = "$log changed during the run but does not name this shot on its command line"
    }
    Write-Output "shot $Tag : watchdog $state, $secs s, exit code $engineExit"
    if ($logMine) {
      $kept = Join-Path $keep "$Tag.log"
      Copy-Item -LiteralPath $log -Destination $kept -Force
      Write-Output "engine log of this run: $kept"
    }
    $facts.Add("watchdog clean, $secs s")

    # 1. The capture: the file the engine itself names in this run's log, never "the newest file in the folder".
    $capture = ''
    $leaf = ''
    $why = ''
    if (-not $logMine) { $why = $logWhy }
    else {
      $lines = @(Select-String -LiteralPath $log -CaseSensitive -Pattern 'Tracing Screenshot "([^"]+)" taken with size: (\d{1,6}) x (\d{1,6})')
      if ($lines.Count -eq 0) { $why = "the engine log has no 'Tracing Screenshot' line" }
      else {
        if ($lines.Count -gt 1) { Write-Output "note: the log names $($lines.Count) captures; the last one is this shot" }
        $groups = $lines[$lines.Count - 1].Matches[0].Groups
        $shotW = [int]$groups[2].Value
        $shotH = [int]$groups[3].Value
        $leaf = $groups[1].Value
        if ($leaf -notlike '*.png') { $leaf += '.png' }
        if ($leaf -cnotmatch '^[A-Za-z0-9_.-]+$') { $why = "the log names a capture this script does not take for a file name ($leaf)" }
        else {
          $capture = Join-Path $shotDir $leaf
          $stamp = Get-Stamp $capture
          if (-not $stamp) { $why = "the log names $leaf, but that file is not in $shotDir" }
          elseif ($shotsBefore.ContainsKey($leaf) -and $shotsBefore[$leaf] -eq $stamp) { $why = "the log names $leaf, but that file lay there unchanged before this run" }
          elseif (-not (Test-Png $capture)) { $why = "$leaf is not a whole PNG file" }
        }
      }
    }
    if ($why) {
      $capture = ''
      Add-Problem 30 "no capture of this run ($why)"
    }
    else {
      Write-Output "capture: $leaf, $shotW x $shotH"
      if ($shotW -ne $ResX -or $shotH -ne $ResY) { $warnings.Add("the capture is $shotW x $shotH, asked for was $ResX x $ResY") }
    }

    # 2. The positive check: the game's own report of this run has to show both halves on the hero buildings.
    $reportNow = Get-Stamp $report
    if (-not $reportNow -or $reportNow -eq $reportBefore) { Add-Problem 31 "no report of this run (the game did not write $report)" }
    else {
      $meshes = @(Get-DioramaMeshes $report)
      foreach ($mesh in $meshes) { Write-Output "report: $($mesh.Id) <- $($mesh.Source) $($mesh.Path)" }
      $others = @($meshes | Where-Object { -not $_.Hero })
      $lefts = @($meshes | Where-Object { $_.Hero -and $_.Id -clike '*_L' })
      $rights = @($meshes | Where-Object { $_.Hero -and $_.Id -clike '*_R' })
      $trouble = ''
      if ($others.Count -gt 0) {
        $trouble = 'not on the hero buildings: ' + (($others | ForEach-Object { "$($_.Id) <- $($_.Source) $($_.Path)" }) -join ', ')
      }
      elseif ($lefts.Count -eq 0 -or $rights.Count -eq 0) { $trouble = "the report names no pk_dio_*_L / _R pair from /Game/Sunturn/Gen/TripoDiorama/ ($report)" }
      if (-not $trouble) { $facts.Add('hero meshes ' + (($meshes | ForEach-Object { $_.Id }) -join ' ')) }
      elseif ($AllowStandins) { $warnings.Add($trouble) }
      else { Add-Problem 32 $trouble }
    }

    # 3. Lines of the log that deserve a look (counted and shown; the two checks above decide).
    $count = 'unknown'
    if ($logMine) {
      $suspect = @(Select-String -LiteralPath $log -Pattern 'TripoDiorama.*missing usage flag|Failed to load.*TripoDiorama|pk_dio.*(not found|missing)|manifest path did not load')
      $count = [string]$suspect.Count
      Write-Output "suspicious log lines: $count"
      $suspect | Select-Object -First 10 | ForEach-Object { '  ' + $_.Line.Substring(0, [Math]::Min(400, $_.Line.Length)) }
    }
    $facts.Add("suspicious log lines: $count")

    # 4. Only a run without a fault puts its picture into OutDir.
    if ($capture) {
      if ($problems.Count -eq 0) {
        try {
          Copy-Item -LiteralPath $capture -Destination $target -Force
          $facts.Insert(1, "capture $leaf $shotW x $shotH -> $target")
        }
        catch { Add-Problem 30 ("the capture $capture could not be copied to ${target}: " + $_.Exception.Message) }
      }
      else { Write-Output "the picture of this failed run was not copied to $OutDir; the engine's own file is $capture" }
    }
  }
}
catch {
  if ($null -eq $p) { Add-Problem 4 ('the run could not be prepared or started: ' + $_.Exception.Message) }
  else { Add-Problem 50 ('an error in this script after the start (line ' + $_.InvocationInfo.ScriptLineNumber + '): ' + $_.Exception.Message) }
}
finally {
  # Whatever happened above: the Unreal this script started does not outlive it. Nothing in here throws.
  if ($null -ne $p) {
    try {
      if (-not $p.HasExited) {
        Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
        $null = $p.WaitForExit(10000)
      }
    }
    catch { }
  }
  foreach ($name in @($envBefore.Keys)) {
    try { [Environment]::SetEnvironmentVariable($name, $envBefore[$name], 'Process') } catch { }
  }
  if ($progressKnown) {
    try {
      if ($progressExisted) {
        $same = (Test-Path -LiteralPath $progress -PathType Leaf) -and
                ([BitConverter]::ToString([IO.File]::ReadAllBytes($progress)) -ceq [BitConverter]::ToString($progressBytes))
        if ($same) { $progressNote = 'as before the run' }
        else {
          [IO.File]::WriteAllBytes($progress, $progressBytes)
          $progressNote = 'put back as it was before the run'
        }
        try { [IO.File]::SetLastWriteTimeUtc($progress, $progressTime) } catch { }
        if ($progressCopy) { Remove-Item -LiteralPath $progressCopy -Force -ErrorAction SilentlyContinue }
      }
      elseif (Test-Path -LiteralPath $progress) {
        Remove-Item -LiteralPath $progress -Force
        $progressNote = 'removed again (there was none before the run)'
      }
      else { $progressNote = 'none before the run, none after it' }
    }
    catch { $progressError = $_.Exception.Message }
  }
}

if ($progressNote) { Write-Output "Saved\SunturnProgress.json: $progressNote" }
if ($progressError) {
  $where = ''
  if ($progressCopy) { $where = "; its copy from before the run is $progressCopy" }
  Add-Problem 40 "Saved\SunturnProgress.json could not be put back ($progressError)$where"
}
$subject = 'import'
if ($Mode -eq 'shot') { $subject = "shot $Tag" }
$number = 0
if ($problems.Count -eq 0) { $line = "OK (exit 0): $subject - " + ($facts -join ', ') }
else {
  $number = $problems[0].Code
  $word = 'FAILED'
  if ($null -eq $p) {
    $word = 'ABORT'
    Write-OlderPictures
  }
  $line = "$word (exit $number): $subject - " + (($problems | ForEach-Object { $_.Text }) -join '; ')
}
foreach ($warning in $warnings) { $line += "; WARNING: $warning" }
Write-Output $line
exit $number
