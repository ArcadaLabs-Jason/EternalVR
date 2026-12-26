<#
.SYNOPSIS
Automated rig QA: simulator runs of a layer build with scripted input, screenshots and layer-log assertions,
plus the launcher's end-to-end suite; writes <Out>\report.md.

.DESCRIPTION
Each game scenario stages the layer build, starts Route S stereo on OpenXR-Simulator through launch-ht.ps1
(the game window and the mirror on the virtual display), waits until the player is in the map, runs its
timeline (scripted input through ETERNALVR_TEST_INPUT, screenshots at named checkpoints), stops the run
with stop.ps1 (always, also on failure: the local settings restored, the Steam-Cloud files kept as the game
wrote them), checks what the run left in profile.bin for the next scenario (qa-cloud.ps1) and then asserts on
the layer log. Before the first game run the suite holds a cloud restore of the settings as they are
(cleanup.ps1 -HoldCloudRestore, which first finishes one an earlier suite left pending); after the last game
scenario, and before the next one when a run left more than the fields the game rewrites every run, it
finishes that restore (cleanup.ps1 -Run <folder>: the cloud files back, one resync launch); the 100% save is
in GAME-AUTOSAVE0 then (it is copied in before the first run when the slot holds something else). Any other
end leaves the restore pending for the next cleanup; on STOP-RIG it is left so, with the command in qa.log
and the report. See tools\rig\qa\README.md.

A timeline that starts more than 12 s after the layer log's in-map line (launch-ht.ps1 returned late, while the
layer's own timers ran) is a harness timing failure: its timeline and the scenario's checks are skipped and, when
nothing else failed, the scenario runs once more and the rerun's result is its result (the first run's files in
<Out>\<scenario>-try1). The reruns are on the 'QA: N rerun(s) after a late start' line after the summary.

Before every scenario: <workspace>\tmp-vr\STOP-RIG ends the suite at once (the owner is using
the PC; it is also checked during every wait), and a running DOOMEternalx64vk.exe refuses it.

  powershell -NoProfile -ExecutionPolicy Bypass -File tools\rig\qa\qa-suite.ps1 -LayerSrc <build>\src\vkcore
  ... -Only baseline,token-pickup

Exit codes: 0 every scenario run passed, 1 a scenario failed, 2 refused or stopped (STOP-RIG, game running,
the save or the Steam-Cloud files not put back).

.PARAMETER LayerSrc
Folder with EternalVR.dll, VK_LAYER_ETERNALVR.json and openxr_loader.dll (default: the repository's
build\windows-msvc\src\vkcore).

.PARAMETER Out
Report folder (default E:\Code\resources\Testing\QA-<yyyyMMdd-HHmm>): report.md, qa.log, the PNG
screenshots, and per scenario a folder with the layer log copy, launch.txt and stop.txt.

.PARAMETER Only
Scenario names to run (default: all, in order).

.PARAMETER LauncherBin
The launcher's Release bin folder (<launcher>\src\EternalVR.Launcher\bin\Release) for launcher-e2e; without
it the scenario uses the repository's own bin\Release if it exists and is skipped otherwise.

.PARAMETER DlssDll
A newer nvngx_dlss.dll for every game scenario, passed as the launcher passes it (ETERNALVR_DLSS_DLL with
ETERNALVR_DLSS_PRESET=K): the route most players are on, which installs two more inline hooks. Run the
suite once without and once with it before a release or a headset package.

.PARAMETER GameEnv
NAME=VALUE pairs for every game scenario, after -DlssDll's (a test knob such as
ETERNALVR_TEST_HIDE_KHR_MAINTENANCE=1).

.PARAMETER TestMenuTitleTimeout
A test of the menu path's environment skip: the title step of every menu-started scenario waits this many seconds
(one try) for the main menu after its click, short of Bethesda.net's connection, so the scenario is skipped as the
environment's (README, Menu-started scenarios).

.PARAMETER TestLateStartSec
A test of the late-start check: each game scenario's first run waits this many seconds in the map before its
timeline, so the check fails it as a harness timing failure and the scenario runs once more (without the wait).
#>
param(
    [string]$LayerSrc = '',
    [string]$Out = '',
    [string[]]$Only = @(),
    [string]$LauncherBin = '',
    [string]$DlssDll = '',
    [string[]]$GameEnv = @(),
    [int]$TestLateStartSec = 0,
    [double]$TestMenuTitleTimeout = 0
)
$ErrorActionPreference = 'Continue'
. (Join-Path $PSScriptRoot 'qa-common.ps1')
. (Join-Path $PSScriptRoot 'qa-menu.ps1')
. (Join-Path $PSScriptRoot 'qa-cloud.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-wheel.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-hud.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-binds.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-controls.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-guard.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-foveation.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-markers.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-demon.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-room.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-fit.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-unseen.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-fxsync.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-pickup.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-depth.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-margin.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-coexist.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-bench.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-sharedsun.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-mapload.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-takeover.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-gkstreaks.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-teleport.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-motion.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-platform.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-meathook.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-weaponcues.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-menu.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-padmodel.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-arcade.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-sweep.ps1')
. (Join-Path $PSScriptRoot 'qa-scenarios-ngx.ps1')

$script:QaTestLateStartSec = $TestLateStartSec
$script:QaMenuTitleTimeout = $TestMenuTitleTimeout
# The game runs started so far (a menu-started scenario after one checks the first slot's save first).
$script:QaGameRuns = 0
if (-not $LayerSrc) { $LayerSrc = Join-Path $script:QaRepo 'build\windows-msvc\src\vkcore' }
if (-not $Out) { $Out = "E:\Code\resources\Testing\QA-$((Get-Date).ToString('yyyyMMdd-HHmm'))" }
New-Item -ItemType Directory -Force $Out | Out-Null
$Out = (Resolve-Path -LiteralPath $Out).Path
$script:QaLogFile = Join-Path $Out 'qa.log'

# -Only from another shell with -File arrives as one comma-joined string.
$Only = @($Only | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim() } | Where-Object { $_ })
$names = @($script:QaScenarios | ForEach-Object { $_.Name })
foreach ($n in $Only) { if ($names -notcontains $n) { throw "unknown scenario '$n' (scenarios: $($names -join ', '))" } }
# A scenario marked OnlyByName (a measurement, not a check of every merge) runs only when -Only names it.
$selected = @($script:QaScenarios | Where-Object { ($Only.Count -eq 0 -and -not $_.OnlyByName) -or $Only -contains $_.Name })

# The stand-in scenario loads the layer build too, without the game.
$needsGame = @($selected | Where-Object { $_.Kind -eq 'game' -or $_.Kind -eq 'standin' }).Count -gt 0
if ($needsGame) {
    foreach ($f in 'EternalVR.dll', 'VK_LAYER_ETERNALVR.json', 'openxr_loader.dll') {
        if (-not (Test-Path -LiteralPath (Join-Path $LayerSrc $f))) { throw "no $f in $LayerSrc (-LayerSrc)" }
    }
    $LayerSrc = (Resolve-Path -LiteralPath $LayerSrc).Path
    # The stand-in needs no headset runtime.
    $needsSim = @($selected | Where-Object { $_.Kind -eq 'game' }).Count -gt 0
    if ($needsSim -and -not (Test-Path -LiteralPath $script:QaSimJson)) { throw "no simulator runtime manifest at $script:QaSimJson" }
    if ($DlssDll) {
        if (-not (Test-Path -LiteralPath $DlssDll)) { throw "no $DlssDll (-DlssDll)" }
        $DlssDll = (Resolve-Path -LiteralPath $DlssDll).Path
        $script:QaExtraEnv = @("ETERNALVR_DLSS_DLL=$DlssDll", 'ETERNALVR_DLSS_PRESET=K')
    }
    # -GameEnv from another shell with -File arrives as one comma-joined string.
    $script:QaExtraEnv += @($GameEnv | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim() } | Where-Object { $_ })
}

# One simulator run; the stop and the check of the cloud files it left always happen once the launch was attempted.
function Invoke-QaGameScenario($Scenario, $Ctx) {
    $launched = $false
    # A menu-started scenario picks the first slot's save from the main menu: after an earlier game run's autosave
    # there (the rerun after a late start included), the cloud files go back as the suite started (the 100% save with
    # the profile that lists it) first.
    if ($Scenario.MenuMission -and $script:QaGameRuns -gt 0 -and -not (Test-QaSaveInPlace)) {
        Write-QaLine '  the first slot holds an earlier run''s autosave: the cloud files back as the suite started'
        Invoke-QaCloudBetween $Ctx
        if ($Ctx.Abort) { Add-QaResult $Ctx 'the 100% save in the first slot for the menus' $false 'see cloud-restore.txt'; return }
    }
    $script:QaGameRuns++
    try {
        New-QaStage $Ctx $LayerSrc
        if ($null -ne $Scenario.Input) { Write-QaInput $Ctx @($Scenario.Input) }
        # A scenario's own files (a player's controller data) into its folder: NAME=VALUE pairs for this run.
        if ($Scenario.Prepare) { $Ctx.Env = @(& $Scenario.Prepare $Ctx) }
        Start-QaDumpWatch $Ctx
        $launched = $true
        # A gamepad-mode scenario's virtual pad, plugged in before the game starts (qa-common.ps1 Start-QaPad).
        if ($Scenario.Pad) { Start-QaPad $Ctx }
        Start-QaGame $Ctx $Scenario
        Write-QaLine "  run: $($Ctx.RunDir)"
        # A menu-started scenario goes from the title screen to its mission through the game's menus first
        # (qa-menu.ps1); one that does not get there is not waited for in the map.
        $menu = 'ok'
        if ($Scenario.MenuMission) { $menu = Invoke-QaMenuMission $Ctx $Scenario }
        # The title's click taken and no main menu (Bethesda.net's connection or sign-in): the environment's, a skip.
        if ($menu -eq 'skip') { $Ctx.Skipped = $true }
        $inMap = $menu -eq 'ok' -and (Wait-QaLog $Ctx $script:QaPlayMarker 200)
        if ($menu -ne 'skip') {
            Add-QaResult $Ctx 'in the map' $inMap $(if ($menu -eq 'ok') { "layer log matches '$script:QaPlayMarker' within 200 s" } else { 'the menu path did not load the mission' })
        }
        # A scenario that never gets there keeps what was on screen (a popup nobody asked for kept the aim check
        # waiting in seated-jump, merge QA r60b and r61b, and nothing showed which one).
        if ($inMap) {
            if ($script:QaTestLateStartSec -gt 0 -and $Ctx.Try -eq 1) {
                Write-QaLine "  test: the timeline starts $script:QaTestLateStartSec s late (-TestLateStartSec)"
                Wait-QaSeconds $Ctx $script:QaTestLateStartSec
            }
            # A timeline that starts long after the map runs its input after the layer's own timers: not run.
            if (-not (Test-QaLateStart $Ctx)) { & $Scenario.Timeline $Ctx }
        } elseif ($menu -ne 'skip') { Save-QaShot $Ctx 'not-in-map' }
    } catch [OperationCanceledException] {
        $Ctx.Stopped = $true
        Add-QaResult $Ctx 'not stopped by STOP-RIG' $false $_.Exception.Message
    } catch {
        Add-QaResult $Ctx 'run completed' $false $_.Exception.Message
    } finally {
        if ($launched) {
            try { Stop-QaGame $Ctx } catch { Add-QaResult $Ctx 'stopped and cleaned up' $false $_.Exception.Message }
            Stop-QaPad $Ctx
            try { Test-QaCloudState $Ctx } catch { Add-QaResult $Ctx 'profile.bin: no held value saved' $false $_.Exception.Message; $Ctx.CloudRestore = $true }
            Stop-QaDumpWatch $Ctx
        }
    }
    if (-not $launched) { return }
    $log = Get-QaLayerLog $Ctx
    if ($log) {
        Copy-Item -LiteralPath $log (Join-Path $Ctx.Dir 'eternalvr.log') -ErrorAction SilentlyContinue
        Add-QaNote $Ctx "layer log $log"
        # A late start's checks would only report what its timeline did not do.
        if (-not $Ctx.Timing -and -not $Ctx.Skipped) { & $Scenario.Asserts $Ctx }
        # Every scenario: a full hook pool turns a feature off with only this line to show for it.
        Test-QaAbsent $Ctx 'no free (inline )?hook slot' -Regex
        # Every scenario: the multiplayer guard armed, the map loaded as single-player, and (but for the
        # scenario that trips it on purpose) never tripped or refused in the campaign (REQ-16).
        Test-QaPresent $Ctx 'mp guard: armed'
        Test-QaPresent $Ctx "mp guard: map load '[^']+' \(single-player\)" -Regex
        if (-not $Scenario.GuardTrips) { Test-QaAbsent $Ctx 'mp guard: (TRIPPED|REFUSED)' -Regex -CaseSensitive }
    } else {
        Add-QaResult $Ctx 'layer log found' $false "no eternalvr-2*.log in $($Ctx.LogsDir) or the run folder"
    }
    $dumps = @(Get-ChildItem -LiteralPath "$($Ctx.Stage)-dumps" -Filter '*.dmp' -ErrorAction SilentlyContinue)
    if (Test-Path -LiteralPath $script:QaProcDump) {
        Add-QaResult $Ctx 'no crash dump' ($dumps.Count -eq 0) "$($dumps.Count) in $($Ctx.Stage)-dumps"
    }
}

# A run that left more than the fields the game rewrites every run: the next game run starts from the cloud files as
# they were before the suite, as the first one did (the restore finished, then held again).
function Invoke-QaCloudBetween($Ctx) {
    $r = Invoke-QaCloudRestore (Join-Path $Ctx.Dir 'cloud-restore.txt')
    Add-QaResult $Ctx 'Steam Cloud files back as before the suite for the next scenario' $r.Ok $r.Detail
    if ($r.Ok) {
        $hold = Start-QaCloudHold (Join-Path $Ctx.Dir 'cloud-restore.txt')
        if (-not $hold.Ok) { Add-QaResult $Ctx 'Steam Cloud files held again' $false $hold.Detail; $Ctx.Abort = $true }
    } else { $Ctx.Abort = $true }
}

# The one rerun of a scenario whose first run started late (Test-QaTimingRerun): the first run's folder moves to
# <scenario>-try1 and the rerun's result is the scenario's. Returns the context that counts.
function Invoke-QaRerun($Scenario, $First) {
    try { Assert-QaCanStart } catch [OperationCanceledException] {
        $First.Stopped = $true
        return $First
    } catch {
        Add-QaResult $First 'the rerun after the late start can begin' $false $_.Exception.Message
        return $First
    }
    $tryDir = "$($First.Dir)-try1"
    # The first run's files are the late start's evidence: when they cannot be kept apart, there is no rerun
    # (it would write over them) and the scenario fails on the late start.
    try {
        if (Test-Path -LiteralPath $tryDir) { Remove-Item -LiteralPath $tryDir -Recurse -Force -ErrorAction Stop }
        Move-Item -LiteralPath $First.Dir -Destination $tryDir -ErrorAction Stop
    } catch {
        Add-QaResult $First "the first run's files kept in $tryDir for the rerun" $false $_.Exception.Message
        return $First
    }
    foreach ($s in @($First.Shots)) { Move-Item -LiteralPath $s -Destination $tryDir -ErrorAction SilentlyContinue }
    Write-QaLine "scenario $($Scenario.Name): $($First.Timing); its files are in $tryDir; running it once more"
    $ctx = New-QaContext $Scenario $Out
    $ctx.Try = 2
    Add-QaNote $ctx "rerun after a late start: the first run ($($First.RunDir)) started its timeline $($First.LateBy) s after the game was in the map; its files are in $tryDir"
    # Whatever a timeline leaves in the output stream must not become part of the context returned.
    $null = Invoke-QaGameScenario $Scenario $ctx
    return $ctx
}

# The launcher's end-to-end suite against a Release build (no game; nothing outside -Root is written).
function Invoke-QaE2eScenario($Ctx) {
    $bin = $LauncherBin
    if (-not $bin) {
        $bin = Join-Path $script:QaRepo 'launcher\src\EternalVR.Launcher\bin\Release'
        if (-not (Test-Path -LiteralPath $bin)) { $Ctx.Skipped = $true; Add-QaNote $Ctx "skipped: no $bin and no -LauncherBin"; return }
    }
    if (-not (Test-Path -LiteralPath $bin)) { Add-QaResult $Ctx 'launcher bin folder' $false "no $bin"; return }
    $bin = (Resolve-Path -LiteralPath $bin).Path
    # e2e.ps1 finds the launcher and the stand-in game from its own folder: <launcher>\tests\e2e.ps1 for
    # <launcher>\src\EternalVR.Launcher\bin\<Configuration>.
    $launcherDir = Split-Path -Parent (Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $bin)))
    $e2e = Join-Path $launcherDir 'tests\e2e.ps1'
    if (-not (Test-Path -LiteralPath $e2e)) { Add-QaResult $Ctx 'e2e.ps1 found' $false "no $e2e for $bin"; return }
    $root = Join-Path $Ctx.Out 'e2e'
    Write-QaLine "  $e2e -Root $root"
    $text = & powershell -NoProfile -ExecutionPolicy Bypass -File $e2e -Root $root -Runtime $script:QaSimJson `
        -Configuration (Split-Path -Leaf $bin) 2>&1 | ForEach-Object { "$_" }
    Set-Content -LiteralPath (Join-Path $Ctx.Dir 'e2e.txt') -Value $text -Encoding utf8
    $failed = @($text | Where-Object { $_ -match '^\s*FAIL ' })
    Add-QaResult $Ctx 'E2E OK' ([bool]($text | Where-Object { $_ -match 'E2E OK' })) "$($failed.Count) failed check(s); e2e.txt"
}

function Format-QaCell([string]$Text) { return ($Text -replace '\|', '\|' -replace "`r?`n", ' ') }

# The suite's own checks (the cloud files and the save after the last game run), for the report.
$script:QaSuiteResults = New-Object System.Collections.ArrayList
# The scenarios run once more after a late start (Invoke-QaRerun).
$script:QaReruns = New-Object System.Collections.ArrayList

# The held cloud restore finished (qa-cloud.ps1 Complete-QaCloud), its results in qa.log.
function Complete-QaSuiteCloud {
    $before = $script:QaSuiteResults.Count
    Complete-QaCloud $script:QaSuiteResults (Join-Path $Out 'cloud-restore.txt')
    foreach ($s in @($script:QaSuiteResults | Select-Object -Skip $before)) {
        Write-QaLine ("suite: {0} {1} ({2})" -f $(if ($s.Ok) { 'ok  ' } else { 'FAIL' }), $s.Name, $s.Detail)
    }
}

function Write-QaReport($Records, $Pending) {
    $ran = @($Records | Where-Object { -not $_.Skipped })
    $passed = @($ran | Where-Object { $_.Pass }).Count
    $md = New-Object System.Collections.Generic.List[string]
    $md.Add("# EternalVR rig QA $((Split-Path -Leaf $Out))")
    $md.Add('')
    $md.Add("Layer: ``$LayerSrc``  ")
    if ($DlssDll) { $md.Add("DLSS DLL: ``$DlssDll`` (preset K)  ") }
    $md.Add("Started: $($script:QaStarted.ToString('yyyy-MM-dd HH:mm')); repository: ``$script:QaRepo`` ($script:QaCommit)")
    $md.Add('')
    $md.Add('| Scenario | Result | Duration | Run folder | Screenshots |')
    $md.Add('|---|---|---|---|---|')
    foreach ($r in $Records) {
        $result = if ($r.Skipped -and $r.Ctx.SkipReason) { 'SKIP (environment)' } elseif ($r.Skipped) { 'SKIP' } elseif ($r.Pass) { 'PASS' } else { 'FAIL' }
        if ($r.Ctx.Try -gt 1) { $result += ' (rerun)' }
        $shots = (@($r.Ctx.Shots) | ForEach-Object { Split-Path -Leaf $_ }) -join ', '
        $run = if ($r.Ctx.RunDir) { Split-Path -Leaf $r.Ctx.RunDir } else { '' }
        $md.Add("| $($r.Ctx.Name) | $result | $([int]$r.Seconds) s | $run | $shots |")
    }
    foreach ($p in $Pending) { $md.Add("| $($p.Name) | NOT RUN | | | |") }
    if ($script:QaSuiteResults.Count -gt 0) {
        $md.Add('')
        $md.Add('## Suite')
        $md.Add('')
        foreach ($a in $script:QaSuiteResults) { $md.Add("- $(if ($a.Ok) { 'PASS' } else { 'FAIL' }) $(Format-QaCell $a.Name): $(Format-QaCell $a.Detail)") }
    }
    foreach ($r in $Records) {
        $md.Add('')
        $md.Add("## $($r.Ctx.Name)")
        $md.Add('')
        $md.Add($r.Proves)
        $md.Add('')
        foreach ($a in $r.Ctx.Results) {
            $md.Add("- $(if ($a.Ok) { 'PASS' } else { 'FAIL' }) $(Format-QaCell $a.Name)$(if ($a.Detail) { ': ' + (Format-QaCell $a.Detail) })")
        }
        foreach ($n in $r.Ctx.Notes) { $md.Add("- note: $(Format-QaCell $n)") }
        foreach ($s in $r.Ctx.Shots) { $md.Add("- screenshot: ``$s``") }
        if ($r.Ctx.RunDir) { $md.Add("- run folder: ``$($r.Ctx.RunDir)``") }
    }
    $md.Add('')
    $md.Add("QA: $passed of $($ran.Count) scenarios passed$(if (@($Records | Where-Object { $_.Skipped -and $_.Ctx.SkipReason }).Count) { ", $(@($Records | Where-Object { $_.Skipped -and $_.Ctx.SkipReason }).Count) skipped (environment)" })")
    $skipped = @($Records | Where-Object { $_.Skipped }).Count
    if ($skipped -or @($Pending).Count) { $md.Add("($skipped skipped, $(@($Pending).Count) not run)") }
    $md.Add('')
    $md.Add((Format-QaRerunLine $script:QaReruns))
    Set-Content -LiteralPath (Join-Path $Out 'report.md') -Value $md -Encoding utf8
    # Scenarios not run are in the line, so '0 of 0' after a suite that ended early never reads as all passed.
    # An environment skip (the menus' Bethesda.net connection) is named after the count, which leaves it out.
    $environment = @($Records | Where-Object { $_.Skipped -and $_.Ctx.SkipReason }).Count
    return "QA: $passed of $($ran.Count) scenarios passed$(if ($environment) { ", $environment skipped (environment)" })$(if (@($Pending).Count) { "; $(@($Pending).Count) not run" })"
}

$script:QaStarted = Get-Date
$script:QaCommit = (& git -C $script:QaRepo rev-parse --short HEAD 2>$null)
Write-QaLine "QA suite: $($selected.Count) scenario(s) into $Out; layer $LayerSrc$(if ($DlssDll) { "; DLSS DLL $DlssDll" })"
$records = New-Object System.Collections.ArrayList
$exitCode = 0
$lastGame = -1
for ($i = 0; $i -lt $selected.Count; ++$i) { if ($selected[$i].Kind -eq 'game') { $lastGame = $i } }
if ($lastGame -ge 0) {
    if ((Test-QaStopRequested) -or (Test-QaGameRunning)) {
        Write-QaLine 'suite ends before the first scenario: STOP-RIG or a running game'
        exit 2
    }
    # The save the suite's cloud restore returns to: the 100% save, copied in first when the slot holds another.
    if (-not (Test-QaSaveInPlace)) {
        $save = Restore-QaSave
        Write-QaLine "the 100% save copied from $($script:QaSaveSource) into $($script:QaSaveTarget) before the first game run: $($save.Detail)"
        if (-not $save.Ok) { Write-QaLine 'suite ends: the save restore failed; check GAME-AUTOSAVE0 by hand'; exit 2 }
    }
    # The cloud restore held before any game run: what an earlier suite left pending is finished first, and any
    # way this suite ends leaves its own pending for the next cleanup.
    $hold = Start-QaCloudHold (Join-Path $Out 'cloud-restore.txt')
    if (-not $hold.Ok) {
        Write-QaLine "suite ends before the first scenario: the Steam Cloud files could not be held ($($hold.Detail)); finish what is pending first: powershell -NoProfile -ExecutionPolicy Bypass -File tools\rig\cleanup.ps1"
        exit 2
    }
}
try {
for ($i = 0; $i -lt $selected.Count; ++$i) {
    $sc = $selected[$i]
    # The stand-in is a process named DOOMEternalx64vk.exe: it waits like a game run (and, run from the rig's package QA,
    # under C:\Code\RIG-LOCK), so no other rig user sees a game process during it.
    if ($sc.Kind -eq 'game' -or $sc.Kind -eq 'standin') {
        try { Assert-QaCanStart } catch {
            Write-QaLine "suite ends before '$($sc.Name)': $($_.Exception.Message)"
            $exitCode = 2
            break
        }
    } elseif (Test-QaStopRequested) {
        Write-QaLine "suite ends before '$($sc.Name)': STOP-RIG"
        $exitCode = 2
        break
    }
    Write-QaLine "scenario $($sc.Name)"
    $ctx = New-QaContext $sc $Out
    $watch = [Diagnostics.Stopwatch]::StartNew()
    if ($sc.Kind -eq 'game') {
        Invoke-QaGameScenario $sc $ctx
        # An environment skip whose run failed a check of its own (the stop, the cloud files, the guard) is a failure.
        if ($ctx.Skipped -and @($ctx.Results | Where-Object { -not $_.Ok }).Count -gt 0) {
            Add-QaNote $ctx 'not skipped: a check of the run failed'
            $ctx.Skipped = $false
            Add-QaResult $ctx "skip: $($ctx.SkipReason)" $false ''
        }
        $cloudDone = $false
        # A late start and nothing else failed: run once more (the rerun is the next game run for the cloud files).
        if ((Test-QaTimingRerun $ctx) -and -not (Test-QaStopRequested)) {
            if ($ctx.CloudRestore) { Invoke-QaCloudBetween $ctx; $cloudDone = $true }
            if (Test-QaTimingRerun $ctx) {
                $first = $ctx
                $ctx = Invoke-QaRerun $sc $first
                if (-not [object]::ReferenceEquals($ctx, $first)) { $cloudDone = $false; [void]$script:QaReruns.Add([pscustomobject]@{ Name = $sc.Name; LateBy = $first.LateBy }) }
            }
        }
        if (-not $cloudDone -and $ctx.CloudRestore -and $i -ne $lastGame -and -not $ctx.Stopped -and -not (Test-QaStopRequested)) {
            Invoke-QaCloudBetween $ctx
        }
    }
    elseif ($sc.Kind -eq 'standin') { Invoke-QaStandInScenario $sc $ctx $LayerSrc }
    else { Invoke-QaE2eScenario $ctx }
    $pass = -not $ctx.Skipped -and $ctx.Results.Count -gt 0 -and @($ctx.Results | Where-Object { -not $_.Ok }).Count -eq 0
    [void]$records.Add([pscustomobject]@{ Ctx = $ctx; Pass = $pass; Skipped = $ctx.Skipped; Seconds = $watch.Elapsed.TotalSeconds; Proves = $sc.Proves })
    # An environment skip names its reason on the scenario's line (no PASS or FAIL in it).
    $skipText = if ($ctx.SkipReason) { "SKIP (environment: $(($ctx.SkipReason -split ';')[0]))" } else { 'SKIP' }
    Write-QaLine ("scenario {0}: {1} in {2:N0} s{3}" -f $sc.Name, $(if ($ctx.Skipped) { $skipText } elseif ($pass) { 'PASS' } else { 'FAIL' }), $watch.Elapsed.TotalSeconds,
        $(if ($ctx.Try -gt 1) { ' (the rerun after a late start)' } else { '' }))
    if ($i -eq $lastGame) { Complete-QaSuiteCloud }
    [void](Write-QaReport $records @($selected | Select-Object -Skip ($i + 1)))
    if ($ctx.Stopped -or $ctx.Abort) {
        Write-QaLine $(if ($ctx.Stopped) { 'suite ends: STOP-RIG' } else { 'suite ends: the Steam Cloud files were not put back or held; see cloud-restore.txt' })
        $exitCode = 2
        break
    }
}
} catch {
    # An error out of a scenario's checks (not its run) ended the loop silently before: name it and fail the suite.
    Write-QaLine "suite ends: FAIL $($_.Exception.Message) ($($_.InvocationInfo.ScriptName):$($_.InvocationInfo.ScriptLineNumber))"
    $exitCode = 2
} finally {
    # Any other end (STOP-RIG, an error, Ctrl+C): the held restore finished, or on STOP-RIG left pending for the
    # next cleanup with the command named.
    Complete-QaSuiteCloud
}
if (@($script:QaSuiteResults | Where-Object { -not $_.Ok }).Count -gt 0) { $exitCode = 2 }
$summary = Write-QaReport $records @($selected | Where-Object { $n = $_.Name; -not ($records | Where-Object { $_.Ctx.Name -eq $n }) })
Write-QaLine $summary
Write-QaLine (Format-QaRerunLine $script:QaReruns)
Write-QaLine "report: $(Join-Path $Out 'report.md')"
if ($exitCode -eq 0 -and @($records | Where-Object { -not $_.Skipped -and -not $_.Pass }).Count -gt 0) { $exitCode = 1 }
exit $exitCode
