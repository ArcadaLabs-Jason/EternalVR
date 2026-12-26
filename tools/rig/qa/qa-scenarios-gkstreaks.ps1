# Glory kills where players saw red-orange streaks boxed over the view (docs/rig-findings/gk-streaks.md): the
# game's screen particles, drawn in front of its flat view, hidden in the headset. Dot-sourced by qa-suite.ps1
# after qa-scenarios-takeover.ps1 (it uses that file's glory kill rest pose and wave). All by name only (-Only).
#
#   gk-streaks
#       UAC Atlantica (e4m1_rig), where the streaks show after the first glory kills, under hand aim (the
#       launcher's default), god, a demon staggered by any hit and killed only by a glory kill: the starting
#       platform's first encounter started from the schedule, its demons brought in front of the player in turn
#       until one is glory-killed; the weapon hand turned 30 degrees right as the kill starts (the streaks follow
#       the game's view, which is the hand's under hand aim, and the kill's camera during it). Checks: a glory kill;
#       the screen particle hooks in (`screen-particles: screen particle update hooked`) and every update replaced
#       by the hide (`replaced by the game's hide` over 0, none `drawn as the game places them`); and in the XR
#       shots at the kill's start, its end and 0.5 and 1 s after it no streaks: no cell of the upper four rows of
#       a 16 x 9 grid with more than 15% of its pixels red-orange (red over 140, 70 over blue and 40 over green;
#       the rows below hold the platform's floor, which its red lights colour). On the test PC: the shot before
#       the kill 1% in its fullest cell; the streaks' box at the kill's start 55% with the layer before this
#       change and 49% in the -game control; with the change 0%, and 115 updates hidden, 0 drawn (the -game
#       control 116 drawn).
#   gk-streaks-game
#       gk-streaks with ETERNALVR_SCREEN_PARTICLES=game (the game's screen particles drawn as it places them):
#       the positive control, it must fail the last two checks.
#   gk-streaks-mono
#       gk-streaks under the launcher's Mono (one view for both eyes).
#   gk-streaks-e1m1
#       The same kill on e1m1's barge (the glory scenarios' schedule): the base game, where the streaks were not
#       reported; the screen particle counts and the red-orange cells are noted, the hooks checked.
#   gk-streaks-e1m1-all
#       gk-streaks-e1m1 with the full inventory (`give all`) and ETERNALVR_SCREEN_PARTICLES=game: whether the
#       streaks come with the inventory (the Blood Punch) rather than the DLC's map; counts and cells noted.
#   gk-class-shock, gk-class-shock-game
#       The class check: e5m2's electrical hazard (game_envhazard_volume_electrical_blue_1, no god mode, as
#       hud-hit-tag), whose hits bring the DLC's screen damage particles; the screen particle counts noted, XR
#       shots during the hits. With the defaults, and with ETERNALVR_SCREEN_PARTICLES=game for a look at what the
#       hide takes away.

if (-not ('GkWarmCells' -as [type])) {
    Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;
public static class GkWarmCells {
    // The largest share (0..1) of red-orange pixels in any cell of a gx x gy grid over the image, in the grid's
    // first `rows` rows (from the top).
    public static double Max(string path, int gx, int gy, int rows) {
        using (var bmp = new Bitmap(path)) {
            int w = bmp.Width, h = bmp.Height;
            var data = bmp.LockBits(new Rectangle(0, 0, w, h), ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
            try {
                var row = new byte[data.Stride];
                var hit = new int[gx * gy];
                var all = new int[gx * gy];
                for (int y = 0; y < h * rows / gy; y++) {
                    Marshal.Copy(IntPtr.Add(data.Scan0, y * data.Stride), row, 0, data.Stride);
                    int cy = y * gy / h;
                    for (int x = 0; x < w; x++) {
                        int b = row[x * 4], g = row[x * 4 + 1], r = row[x * 4 + 2];
                        int c = cy * gx + x * gx / w;
                        all[c]++;
                        if (r > 140 && r - b > 70 && r - g > 40) hit[c]++;
                    }
                }
                double best = 0;
                for (int i = 0; i < hit.Length; i++) if (all[i] > 0) best = Math.Max(best, (double)hit[i] / all[i]);
                return best;
            } finally { bmp.UnlockBits(data); }
        }
    }
}
'@
}

$script:GkSetup = '3:god;g_setting_hud_auto_dismiss_tutorials 1;g_setting_tutorials 0;ai_alwaysStagger 1;ai_sync_onlyDieFromGK 1'
# The starting platform's first encounter (its commit trigger, then a relay and its manager for more demons),
# a demon brought in front of the player after each (entity names from the map's g_dumpSpawnedEntities).
$script:GkAtlantica = @{
    Map = 'game/dlc/e4m1_rig/e4m1_rig'
    Steps = @($script:GkSetup, '8:activatetargets starting_platform_encounter_trigger_commit_1', '12:nextActiveAI;ai_teleportToPlayer trace',
        '22:trigger starting_platform_trigger_trigger_2', '26:nextActiveAI;ai_teleportToPlayer trace',
        '36:activatetargets starting_platform_encounter_manager_1', '40:nextActiveAI;ai_teleportToPlayer trace')
    Teleports = @(12, 26, 40)
}
# e1m1's barge: the glory scenarios' first wave (qa-scenarios-takeover.ps1).
$script:GkBarge = @{
    Map = 'game/sp/e1m1_intro/e1m1_intro'
    Steps = @(($script:QaGloryWave -f 20, 21, 24, 25), '35:nextActiveAI;ai_teleportToPlayer trace', '51:nextActiveAI;ai_teleportToPlayer trace',
        '67:nextActiveAI;ai_teleportToPlayer trace')
    Teleports = @(35, 51, 67)
}
# The same with the full inventory (`give all`, as the Meathook scenarios): the base game's glory kill with what
# the DLC's start gives (the Blood Punch among it).
$script:GkBargeAll = $script:GkBarge.Clone()
$script:GkBargeAll.Steps = @($script:GkBarge.Steps[0], '27:give all') + $script:GkBarge.Steps[1..3]
$script:GkMaxWarm = 0.15
$script:GkTurn = 'right.aim = 30, 0'

# Each teleport: shots at the demon, then a melee, until a glory kill starts (four tries); as it starts the weapon
# hand turns 30 degrees right, and XR shots follow at once, at the kill's end and 0.5, 1, 3 and 6 s after it.
$script:GkTimeline = {
    param($c)
    $rest = $script:QaGloryRest
    Write-QaInput $c @('right.aim = 0, -25', $rest)
    Wait-QaSeconds $c 2
    Save-QaXrShot $c 'before'
    $k = 0
    $got = $false
    foreach ($at in $c.Scenario.Place.Teleports) {
        $k++
        if (-not (Wait-QaLog $c ('debug-commands: {0}\.0 s: nextActiveAI' -f $at) 150)) { Add-QaNote $c "teleport $k : the one at $at s was not logged"; continue }
        Wait-QaSeconds $c 1
        for ($t = 1; $t -le 4 -and -not $got; $t++) {
            foreach ($p in -10, -18) {
                Write-QaInput $c @("right.aim = 0, $p", $rest, 'right.trigger = 1'); Wait-QaSeconds $c 0.15
                Write-QaInput $c @("right.aim = 0, $p", $rest); Wait-QaSeconds $c 0.6
            }
            Write-QaInput $c @('right.aim = 0, -15', $rest, 'right.click = 1'); Wait-QaSeconds $c 0.3
            Write-QaInput $c @('right.aim = 0, -15', $rest)
            Wait-QaSeconds $c 0.5
            $got = (Get-QaLogText $c) -match 'glory: kill 1 starts'
        }
        if ($got) { break }
        Add-QaNote $c "teleport $k : no glory kill after 4 tries"
        Write-QaInput $c @('right.aim = 0, -25', $rest)
    }
    if (-not $got) { return }
    Write-QaInput $c @($script:GkTurn, $rest)
    Save-QaXrShot $c 'in'
    [void](Wait-QaLog $c 'glory: kill 1 ends' 8)
    Save-QaXrShot $c 'kill-end'
    Wait-QaSeconds $c 0.5; Save-QaXrShot $c 'after05s'
    Wait-QaSeconds $c 0.5; Save-QaXrShot $c 'after1s'
    Wait-QaSeconds $c 2; Save-QaXrShot $c 'after3s'
    Wait-QaSeconds $c 3; Save-QaXrShot $c 'after6s'
    Wait-QaSeconds $c 2
}

function Test-GkStreaks($Ctx, [bool]$Strict) {
    if ($Ctx.Scenario.Place) { Test-QaPresent $Ctx 'glory: kill 1 starts' }
    Test-QaPresent $Ctx 'screen-particles: screen particle update hooked at RVA'
    $hidden = 0; $drawn = 0
    foreach ($m in [regex]::Matches((Get-QaLogText $Ctx), 'screen-particles: since the last report: (\d+) screen particle update\(s\) replaced by the game''s hide, (\d+) drawn')) {
        $hidden += [int]$m.Groups[1].Value; $drawn += [int]$m.Groups[2].Value
    }
    $cells = @()
    $worst = -1.0
    $shots = if ($Ctx.Scenario.Shots) { $Ctx.Scenario.Shots } else { @('before', 'in', 'kill-end', 'after05s', 'after1s') }
    foreach ($shot in $shots) {
        $png = Join-Path $Ctx.Out "$($Ctx.Name)-$shot-xr-both.png"
        if (-not (Test-Path -LiteralPath $png)) { $cells += "$shot none"; if ($shot -ne 'before') { $worst = [double]::PositiveInfinity }; continue }
        $v = [GkWarmCells]::Max($png, 16, 9, 4)
        $cells += ('{0} {1:P0}' -f $shot, $v)
        if ($shot -ne 'before') { $worst = [Math]::Max($worst, $v) }
    }
    $detail = 'fullest red-orange cell: ' + ($cells -join ', ')
    if ($Strict) {
        Add-QaResult $Ctx 'screen-particles: every update after the kill replaced by the hide (over 0 hidden, 0 drawn)' ($hidden -gt 0 -and $drawn -eq 0) "$hidden hidden, $drawn drawn"
        Add-QaResult $Ctx ('XR shots from the kill to 1 s after it: no streaks (no cell of the upper four grid rows over {0:P0} red-orange)' -f $script:GkMaxWarm) ($worst -ge 0 -and $worst -le $script:GkMaxWarm) $detail
    } else {
        Add-QaNote $Ctx "screen-particles: $hidden hidden, $drawn drawn; $detail"
    }
}

function New-GkScenario([string]$Name, [string]$Proves, $Place, [string[]]$Env = @(), [bool]$Strict = $true) {
    return @{
        Name = $Name; Kind = 'game'; OnlyByName = $true
        Proves = $Proves
        Map = $Place.Map
        Env = @('ETERNALVR_AIM=hand', "ETERNALVR_DEBUG_COMMANDS=$($Place.Steps -join '|')") + $Env
        Input = @('right.aim = 0, -25', $script:QaGloryRest)
        Place = $Place; Strict = $Strict
        Timeline = $script:GkTimeline
        Asserts = { param($c) Test-GkStreaks $c $c.Scenario.Strict }
    }
}

$gkScenarios = @(
    (New-GkScenario 'gk-streaks' 'A glory kill in UAC Atlantica under the defaults leaves no screen particle streaks (no box) in the eyes' $script:GkAtlantica),
    (New-GkScenario 'gk-streaks-game' 'gk-streaks with the game''s screen particles kept (ETERNALVR_SCREEN_PARTICLES=game): the positive control, fails' $script:GkAtlantica @('ETERNALVR_SCREEN_PARTICLES=game')),
    (New-GkScenario 'gk-streaks-mono' 'gk-streaks under the launcher''s Mono' $script:GkAtlantica @('ETERNALVR_MODE=mono')),
    (New-GkScenario 'gk-streaks-e1m1' 'The same glory kill on e1m1''s barge (base game): the screen particles counted and the red-orange cells noted' $script:GkBarge @() $false),
    (New-GkScenario 'gk-streaks-e1m1-all' 'gk-streaks-e1m1 with the full inventory and the game''s screen particles kept: are the streaks the base game''s too' $script:GkBargeAll @('ETERNALVR_SCREEN_PARTICLES=game') $false)
)

function New-GkShockScenario([string]$Name, [string[]]$Env = @()) {
    return @{
        Name = $Name; Kind = 'game'; OnlyByName = $true
        Proves = 'Electrical hazard hits in e5m2 (the DLC''s screen damage): the screen particles counted, XR shots during the hits'
        Shots = @('before', 'hit1', 'hit2', 'hit3', 'hit4')
        Map = 'game/dlc2/e5m2_earth/e5m2_earth'
        Env = @('ETERNALVR_DEBUG_COMMANDS=10:g_setting_hud_auto_dismiss_tutorials 1;g_setting_tutorials 0|18:teleport game_envhazard_volume_electrical_blue_1') + $Env
        Input = @()
        Timeline = {
            param($c)
            Wait-QaSeconds $c 6
            Save-QaXrShot $c 'before'
            if (-not (Wait-QaLog $c 'debug-commands: [\d.]+ s: teleport game_envhazard' 40)) { Add-QaNote $c 'the teleport into the hazard never ran'; return }
            foreach ($s in 'hit1', 'hit2', 'hit3', 'hit4') { Wait-QaSeconds $c 0.7; Save-QaXrShot $c $s }
            Wait-QaSeconds $c 12
        }
        Asserts = {
            param($c)
            Test-QaPresent $c 'debug-commands: [\d.]+ s: teleport game_envhazard_volume_electrical_blue_1' -Regex
            Test-GkStreaks $c $false
        }
    }
}
$gkScenarios += @((New-GkShockScenario 'gk-class-shock'), (New-GkShockScenario 'gk-class-shock-game' @('ETERNALVR_SCREEN_PARTICLES=game')))

$e2e = @($script:QaScenarios | Where-Object { $_.Kind -eq 'e2e' })
$script:QaScenarios = @($script:QaScenarios | Where-Object { $_.Kind -ne 'e2e' }) + $gkScenarios + $e2e
