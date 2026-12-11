# The hand HUDs' scenarios (docs/VR_HANDS_HUD.md, "Where the corner blocks are"): the game's HUD Scale held
# at Large in VR (stereo_seq::stereoHudScaleCvar) and kept out of profile.bin (the suite's profile check), and
# the wrist HUD's cuts where the game drew the corner blocks. Dot-sourced by qa-suite.ps1 after
# qa-scenarios-wheel.ps1: added to $script:QaScenarios before the launcher's end-to-end suite.

# GUI captures against the hand HUD's cuts (ui_layer/hud_blocks.hpp): each drawn shape (alpha at least 16,
# 8-connected, the readback's threshold) that has pixels in a cut must have all of them in it. A shape with
# pixels on both sides is a block left partly on the head-locked HUD, or a neighbour cut in two.
if (-not ('QaHandCuts' -as [type])) {
    Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;
public static class QaHandCuts {
    // Per cut (x0, y0, x1, y1 each, flattened): [drawn pixels inside, shapes wholly inside, shapes across its
    // edge, pixels of those outside it].
    public static long[] Check(string path, int[] cuts, out int width, out int height) {
        byte[] a;
        using (var bmp = new Bitmap(path)) {
            width = bmp.Width; height = bmp.Height;
            var data = bmp.LockBits(new Rectangle(0, 0, width, height), ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
            try {
                var bytes = new byte[data.Stride * height];
                Marshal.Copy(data.Scan0, bytes, 0, bytes.Length);
                a = new byte[width * height];
                for (int y = 0; y < height; ++y)
                    for (int x = 0; x < width; ++x) a[y * width + x] = bytes[y * data.Stride + x * 4 + 3];
            } finally { bmp.UnlockBits(data); }
        }
        int n = cuts.Length / 4;
        var result = new long[n * 4];
        var label = new int[width * height];
        var stack = new Stack<int>();
        int next = 0;
        var inside = new long[n];
        var outside = new long[n];
        for (int start = 0; start < a.Length; ++start) {
            if (a[start] < 16 || label[start] != 0) continue;
            ++next;
            Array.Clear(inside, 0, n);
            Array.Clear(outside, 0, n);
            label[start] = next;
            stack.Push(start);
            while (stack.Count > 0) {
                int p = stack.Pop();
                int px = p % width, py = p / width;
                for (int k = 0; k < n; ++k) {
                    bool inCut = px >= cuts[4 * k] && px < cuts[4 * k + 2] && py >= cuts[4 * k + 1] && py < cuts[4 * k + 3];
                    if (inCut) ++inside[k]; else ++outside[k];
                }
                for (int dy = -1; dy <= 1; ++dy)
                    for (int dx = -1; dx <= 1; ++dx) {
                        int qx = px + dx, qy = py + dy;
                        if (qx < 0 || qy < 0 || qx >= width || qy >= height) continue;
                        int q = qy * width + qx;
                        if (a[q] >= 16 && label[q] == 0) { label[q] = next; stack.Push(q); }
                    }
            }
            for (int k = 0; k < n; ++k) {
                if (inside[k] == 0) continue;
                result[4 * k] += inside[k];
                if (outside[k] == 0) ++result[4 * k + 1];
                else { ++result[4 * k + 2]; result[4 * k + 3] += outside[k]; }
            }
        }
        return result;
    }
}
'@
}

# The band of a GUI target (ui_layer::wideContentRect), as x, y, width, height.
function Get-QaBand([int]$Width, [int]$Height) {
    $bh = [math]::Round($Width * 9.0 / 16.0)
    if ($Height -gt $bh * 1.005) { return @(0, [int][math]::Floor(($Height - $bh) / 2), $Width, [int]$bh) }
    $bw = [math]::Round($Height * 16.0 / 9.0)
    if ($Width -gt $bw * 1.005) { return @([int][math]::Floor(($Width - $bw) / 2), 0, [int]$bw, $Height) }
    return @(0, 0, $Width, $Height)
}

# The last cuts the layer logged ("... HUD cuts the corner blocks where the game drew them: health and armor GUI
# rect (x, y) w x h, ammo (x, y) w x h"): Cuts, x0, y0, x1, y1 per non-empty cut; Vitals, the health block's
# cut's right edge (0 when it is not cut); $null when none was logged.
function Get-QaHandCuts($Ctx) {
    $line = @(Get-QaMatches $Ctx 'HUD cuts the corner blocks where the game drew them' | Select-Object -Last 1)
    if ($line.Count -eq 0 -or $line[0] -notmatch 'health and armor GUI rect \((-?\d+), (-?\d+)\) (\d+) x (\d+), ammo \((-?\d+), (-?\d+)\) (\d+) x (\d+)') {
        return $null
    }
    $m = $Matches
    $cuts = @()
    foreach ($i in @(1, 5)) {
        $x = [int]$m[$i]; $y = [int]$m[$i + 1]; $w = [int]$m[$i + 2]; $h = [int]$m[$i + 3]
        if ($w -gt 0 -and $h -gt 0) { $cuts += @($x, $y, ($x + $w), ($y + $h)) }
    }
    $vitals = if ([int]$m[3] -gt 0) { [int]$m[1] + [int]$m[3] } else { 0 }
    return [pscustomobject]@{ Cuts = $cuts; Vitals = $vitals }
}

# The newest GUI captures with the HUD drawn in every cut (not a menu or a loading screen filling them): no
# drawn shape across a cut's edge. $Large: the vitals cut reaches past 0.215 of the band's width, where the
# fixed cut made for Medium ended (the Large HUD drawn).
function Test-QaHandCutCaptures($Ctx, [switch]$Large) {
    $name = 'the GUI captures show no shape across a hand HUD cut'
    $logged = Get-QaHandCuts $Ctx
    if (-not $logged -or $logged.Cuts.Count -eq 0) { Add-QaResult $Ctx $name $false 'no cut logged'; return }
    $cuts = $logged.Cuts
    $files = @(Get-ChildItem -LiteralPath "$($Ctx.Stage)-ui" -Filter 'ui-*.png' -ErrorAction SilentlyContinue | Sort-Object LastWriteTime -Descending)
    $checked = 0; $bad = @(); $w = 0; $h = 0
    foreach ($f in $files) {
        if ($checked -ge 5) { break }
        try { $r = [QaHandCuts]::Check($f.FullName, [int[]]$cuts, [ref]$w, [ref]$h) } catch { continue }
        $k = $cuts.Count / 4
        $full = $false
        for ($i = 0; $i -lt $k; $i++) {
            $area = ($cuts[4 * $i + 2] - $cuts[4 * $i]) * ($cuts[4 * $i + 3] - $cuts[4 * $i + 1])
            if ($r[4 * $i] -eq 0 -or $r[4 * $i] -gt 0.9 * $area) { $full = $true }
        }
        if ($full) { continue }
        ++$checked
        for ($i = 0; $i -lt $k; $i++) {
            if ($r[4 * $i + 2] -gt 0) { $bad += "$($f.Name) cut $i`: $($r[4 * $i + 2]) shape(s) across its edge, $($r[4 * $i + 3]) pixel(s) outside" }
        }
    }
    $detail = "$checked capture(s) checked against $($cuts.Count / 4) cut(s) $($cuts -join ',')"
    Add-QaResult $Ctx $name ($checked -gt 0 -and $bad.Count -eq 0) "$detail$(if ($bad.Count) { '; ' + ($bad -join '; ') })"
    if ($Large -and $w -gt 0) {
        $band = Get-QaBand $w $h
        $edge = ($logged.Vitals - $band[0]) / [double]$band[2]
        Add-QaResult $Ctx 'the health block is drawn at the Large HUD Scale' ($edge -gt 0.215) ("its cut ends at {0:N3} of the band's width" -f $edge)
    }
}

# The in-headset capture (left Menu held, then a trigger), then the text it wrote: what the head-locked HUD
# was composed of.
function Invoke-QaHudCapture($Ctx) {
    Write-QaInput $Ctx @('left.menu = 1'); Wait-QaSeconds $Ctx 0.3
    Write-QaInput $Ctx @('left.menu = 1', 'left.trigger = 1'); Wait-QaSeconds $Ctx 0.3
    Write-QaInput $Ctx @(); Wait-QaSeconds $Ctx 3
}

function Get-QaHudCaptureText($Ctx) {
    $dir = Join-Path $Ctx.LogsDir 'captures'
    $txt = @(Get-ChildItem -LiteralPath $dir -Filter 'capture-*.txt' -ErrorAction SilentlyContinue) | Select-Object -Last 1
    if ($txt) { return Read-QaShared $txt.FullName }
    return ''
}

# The frames table's longest gap of 400 ms or more in the game's images (rows whose `repeat` is not `new`) that
# began on a head-tracked image (a view: the map's load has none and is often longer), with the new rows around
# it; $null without a table or such a gap. The longest, so a real save's shorter stall elsewhere in the run is
# never the one checked.
function Get-QaFramesGap($Ctx) {
    $csv = @(Get-ChildItem -LiteralPath $Ctx.LogsDir -Filter 'eternalvr-frames-*.csv' -ErrorAction SilentlyContinue | Sort-Object Length) | Select-Object -Last 1
    if (-not $csv) { return $null }
    $rows = @(Import-Csv -LiteralPath $csv.FullName)
    $best = $null; $start = -1
    for ($i = 1; $i -lt $rows.Count; $i++) {
        $isNew = $rows[$i].repeat -eq 'new'
        if (-not $isNew -and $start -lt 0) { $start = $i }
        if ($isNew -and $start -gt 0) {
            $ms = ([double]$rows[$i].display_time_ns - [double]$rows[$start - 1].display_time_ns) / 1e6
            if ($ms -ge 400 -and $rows[$start - 1].view -ne '0' -and (-not $best -or $ms -gt $best.Ms)) { $best = [pscustomobject]@{ Ms = $ms; Before = $rows[$start - 1]; Rows = @($rows[$start..($i - 1)]); After = $rows[$i] } }
            $start = -1
        }
    }
    if ($best) { $best | Add-Member -NotePropertyName File -NotePropertyValue $csv.Name }
    return $best
}

# A simulator burst (OpenXR-Simulator's burst_command.json): the next $Frames composed frames (64 at most)
# written as burst_NNN.bmp with a manifest; Save-QaXrBurst moves what it wrote into the scenario's folder.
function Start-QaXrBurst([int]$Frames) {
    $dir = Join-Path $env:LOCALAPPDATA 'OpenXR-Simulator'
    foreach ($f in @(Get-ChildItem -LiteralPath $dir -Filter 'burst_*' -ErrorAction SilentlyContinue)) { Remove-Item -LiteralPath $f.FullName -Force -ErrorAction SilentlyContinue }
    $cmd = Join-Path $dir 'burst_command.json'
    try {
        # Without the simulator's folder (another runtime) there is nothing to ask: Save-QaXrBurst notes it.
        Set-Content -LiteralPath "$cmd.tmp" -Value "{`"frames`": $Frames}" -Encoding ascii -ErrorAction Stop
        Move-Item -LiteralPath "$cmd.tmp" -Destination $cmd -Force -ErrorAction Stop
    } catch {
        Remove-Item -LiteralPath "$cmd.tmp" -Force -ErrorAction SilentlyContinue
    }
}

function Save-QaXrBurst($Ctx) {
    $dir = Join-Path $env:LOCALAPPDATA 'OpenXR-Simulator'
    $end = (Get-Date).AddSeconds(30)
    while ((Get-Date) -lt $end -and -not (Test-Path -LiteralPath (Join-Path $dir 'burst_done.json'))) { Start-Sleep -Milliseconds 250 }
    $files = @(Get-ChildItem -LiteralPath $dir -Filter 'burst_*' -ErrorAction SilentlyContinue)
    if (-not (Test-Path -LiteralPath (Join-Path $dir 'burst_done.json'))) {
        # A command the simulator never took would start a burst in a later run.
        Remove-Item -LiteralPath (Join-Path $dir 'burst_command.json') -Force -ErrorAction SilentlyContinue
        Add-QaNote $Ctx "simulator burst: not done in 30 s ($($files.Count) file(s))"
        return
    }
    $out = Join-Path $Ctx.Dir 'burst'
    New-Item -ItemType Directory -Force $out | Out-Null
    foreach ($f in $files) { Move-Item -LiteralPath $f.FullName -Destination $out -Force }
    Add-QaNote $Ctx "simulator burst: $($files.Count) file(s) in $out"
}

$hudScenarios = @(
    @{
        Name = 'hud-stall'; Kind = 'game'
        Proves = 'A stall of the game (one present held 700 ms 20 s into the map, as a checkpoint save holds the game''s thread) keeps the HUD up: the headset repeats the last image at the head pose it was rendered with, every frame of the gap has the GUI quad (the frames table''s ui_shown), the layer''s gap line counts no frame without it, and the first new image after the gap is head-tracked'
        Map = 'game/sp/e1m3_cult/e1m3_cult -checkpoint cp_03_shoot_gate'
        Env = @('ETERNALVR_TEST_HANG=700ms@20')
        Input = @()
        Timeline = {
            param($c)
            # The hold is due 20 s after the head aim's line. The simulator records at most 64 frames and holds its
            # frame loop while it writes them out, so the burst starts 0.3 s in (past the 250 ms the quad used to
            # go at) and is written after the hold.
            $at = Get-QaLogLineTime (Get-QaLogText $c) 'aim: head aim on'
            if ($at) {
                $wait = ($at.AddSeconds(20.3) - (Get-Date)).TotalSeconds
                if ($wait -gt 0) { Wait-QaSeconds $c $wait }
                Start-QaXrBurst 64
            }
            Wait-QaSeconds $c 6
            Save-QaXrBurst $c
            Save-QaXrShot $c 'after'
        }
        Asserts = {
            param($c)
            Test-QaPresent $c 'hang note: ETERNALVR_TEST_HANG: holding this present 700 ms'
            Test-QaPresent $c 'stall: [\d.]+ ms between game presents' -Regex
            $gap = Get-QaFramesGap $c
            if (-not $gap) { Add-QaResult $c 'the frames table has a gap' $false 'no table or no gap'; return }
            Add-QaResult $c 'the frames table has a gap of 600 ms or more' ($gap.Ms -ge 600) ("{0:N0} ms, {1} frame(s), {2}" -f $gap.Ms, $gap.Rows.Count, $gap.File)
            $b = $gap.Before
            $moved = @($gap.Rows | Where-Object { $_.view -ne $b.view -or $_.head_qx -ne $b.head_qx -or $_.head_qy -ne $b.head_qy -or $_.head_qz -ne $b.head_qz -or $_.head_qw -ne $b.head_qw })
            Add-QaResult $c 'the gap repeats the last image at its rendered head pose' ($b.view -ne '0' -and $moved.Count -eq 0) "view $($b.view); $($moved.Count) frame(s) with another view or head"
            $without = @($gap.Rows | Where-Object { $_.ui_shown -ne '1' })
            $oldest = ($gap.Rows | ForEach-Object { [double]$_.gui_age_ms } | Measure-Object -Maximum).Maximum
            Add-QaResult $c 'the HUD stays up through the gap' ($b.ui_shown -eq '1' -and $without.Count -eq 0) ("{0} of {1} frame(s) without the GUI quad, the GUI image up to {2:N0} ms old" -f $without.Count, $gap.Rows.Count, $oldest)
            Add-QaResult $c 'the first new image after the gap is head-tracked' ($gap.After.view -ne '0') "view $($gap.After.view), ui_shown $($gap.After.ui_shown)"
            # The longest gap's line, as with the table.
            $line = @(Get-QaMatches $c "ui: a \d+ ms gap in the game's images" -Regex) |
                Sort-Object { if ($_ -match 'ui: a (\d+) ms gap') { [int]$Matches[1] } else { 0 } } |
                Select-Object -Last 1
            Add-QaResult $c 'the gap line counts no frame without the GUI quad' ($line -match 'past 250 ms .*, left out of 0') "$line"
        }
    },
    @{
        Name = 'hud-front-wrist'; Kind = 'game'
        Proves = 'The HUD in front kept with the wrist HUD on (launcher: HUD in front of you and HUD on your wrist both ticked): the start-up line says in front on, the corner blocks are measured for the wrist, and the head-locked HUD stays whole (the in-headset capture: one piece, nothing cut for the hand HUD)'
        Map = 'game/sp/e1m3_cult/e1m3_cult -checkpoint cp_03_shoot_gate'
        Env = @('ETERNALVR_HUD=wrist', 'ETERNALVR_HUD_FRONT=1')
        UiCaptures = 10
        Input = @()
        Timeline = {
            param($c)
            Wait-QaSeconds $c 14
            Save-QaXrShot $c 'both'
            Invoke-QaHudCapture $c
        }
        Asserts = {
            param($c)
            Test-QaPresent $c 'ui: HUD wrist (corner blocks on the off hand''s wrist), in front on;'
            Test-QaPresent $c 'HUD cuts the corner blocks where the game drew them'
            Test-QaAbsent $c 'equipment are hidden'
            $text = Get-QaHudCaptureText $c
            Add-QaResult $c 'the head-locked HUD stays whole with the wrist HUD on' ($text -match 'hud as composed.*; 1 piece\(s\):' -and $text -notmatch 'cut for the hand HUD') ''
        }
    },
    @{
        Name = 'hud-hidden'; Kind = 'game'
        Proves = 'The HUD in front off with no hand HUD: the log says the readouts are hidden, the corner blocks are still measured, and the head-locked HUD is cut round them (the in-headset capture: more than one piece)'
        Map = 'game/sp/e1m3_cult/e1m3_cult -checkpoint cp_03_shoot_gate'
        Env = @('ETERNALVR_HUD=panel', 'ETERNALVR_HUD_FRONT=0')
        UiCaptures = 10
        Input = @()
        Timeline = {
            param($c)
            Wait-QaSeconds $c 14
            Save-QaXrShot $c 'hidden'
            Invoke-QaHudCapture $c
        }
        Asserts = {
            param($c)
            Test-QaPresent $c 'ui: HUD panel, in front off (health, armor, ammo and equipment are hidden);'
            Test-QaAbsent $c 'ui: HUD marker swapchain'
            Test-QaPresent $c 'HUD cuts the corner blocks where the game drew them'
            $text = Get-QaHudCaptureText $c
            Add-QaResult $c 'the head-locked HUD is cut round the hidden blocks' ($text -match 'hud as composed.*; ([2-9]|\d\d+) piece\(s\):') ''
        }
    },
    @{
        Name = 'hand-hud-large'; Kind = 'game'
        Proves = 'In VR the game''s HUD Scale is held at Large (swf_anchorProfile 2) and stays out of profile.bin (the profile check); on the wrist HUD the corner blocks of the Large HUD (the extra lives row, the equipment row) are cut where the game drew them: in the last GUI captures no drawn shape lies across a cut''s edge; an in-headset capture names the cuts'
        Map = 'game/sp/e1m3_cult/e1m3_cult -checkpoint cp_03_shoot_gate'
        Env = @('ETERNALVR_HUD=wrist')
        UiCaptures = 10
        Input = @()
        Timeline = {
            param($c)
            Wait-QaSeconds $c 14
            Save-QaShot $c 'hud'; Save-QaXrShot $c 'hud'
            # The in-headset capture (left Menu held, then a trigger): its text names the cuts.
            Write-QaInput $c @('left.menu = 1'); Wait-QaSeconds $c 0.3
            Write-QaInput $c @('left.menu = 1', 'left.trigger = 1'); Wait-QaSeconds $c 0.3
            Write-QaInput $c @(); Wait-QaSeconds $c 3
        }
        Asserts = {
            param($c)
            Test-QaPresent $c 'cvars: held at run time: .*swf_anchorProfile 2' -Regex
            Test-QaPresent $c 'profile cvar serializer hooked at RVA'
            Test-QaPresent $c 'ui: corner blocks: '
            Test-QaPresent $c 'HUD cuts the corner blocks where the game drew them'
            Test-QaHandCutCaptures $c -Large
            $dir = Join-Path $c.LogsDir 'captures'
            $txt = @(Get-ChildItem -LiteralPath $dir -Filter 'capture-*.txt' -ErrorAction SilentlyContinue) | Select-Object -Last 1
            $text = if ($txt) { Read-QaShared $txt.FullName } else { '' }
            Add-QaResult $c 'the in-headset capture names the hand HUD cuts' ($text -match 'cut for the hand HUD: \(\d+, \d+\) \d+ x \d+') "$(if ($txt) { $txt.Name } else { 'no capture' })"
        }
    },
    @{
        # docs/rig-findings/ui-layer.md sections 12 and 13: the hit and low-health vignette the HUD draws into the
        # GUI target is taken off the HUD quad; 0.1.46's rule left squares and orange boxes there. A measurement
        # for a look at the shots, not a check of every merge.
        Name = 'hud-hit'; Kind = 'game'; OnlyByName = $true
        Proves = 'Hits and low health with the launcher''s defaults (the HUD panel, the wash filter on): e1m2''s start, the player teleported into the trenches'' fire hazard (trenches_envhazard_volume_fire_3, no god mode): the wash filter''s start-up line, the first GUI image filtered, no filter off or images not made; XR shots before, during the hits and at low health, and an in-headset capture (its -HUD.png), for a look at the HUD panel (no squares, no orange boxes, no red tint left on the panel)'
        Map = 'game/sp/e1m2_battle/e1m2_battle'
        Env = @('ETERNALVR_DEBUG_COMMANDS=10:g_setting_hud_auto_dismiss_tutorials 1;g_setting_tutorials 0|18:teleport trenches_envhazard_volume_fire_3')
        UiCaptures = 10
        Input = @()
        Timeline = {
            param($c)
            Wait-QaSeconds $c 6
            Save-QaXrShot $c 'before'
            if (-not (Wait-QaLog $c 'debug-commands: [\d.]+ s: teleport trenches_envhazard' 40)) { Add-QaNote $c 'the teleport into the fire never ran'; return }
            foreach ($s in @(1, 1.5, 1.5, 2)) { Wait-QaSeconds $c $s; Save-QaXrShot $c "hit-$s-$((Get-Date).ToString('HHmmss'))" }
            # The in-headset capture (left Menu held, then a trigger) at low health.
            Write-QaInput $c @('left.menu = 1'); Wait-QaSeconds $c 0.3
            Write-QaInput $c @('left.menu = 1', 'left.trigger = 1'); Wait-QaSeconds $c 0.3
            Write-QaInput $c @(); Wait-QaSeconds $c 1
            Save-QaXrShot $c 'low'
            Wait-QaSeconds $c 3
            Save-QaXrShot $c 'end'
        }
        Asserts = {
            param($c)
            Test-QaPresent $c 'ui: the full-screen additive wash (hit and low-health vignette) is removed from the HUD'
            Test-QaPresent $c 'ui: first GUI image filtered for the wash'
            Test-QaAbsent $c 'ui: wash filter off'
            Test-QaAbsent $c 'wash filter images'
            Test-QaPresent $c 'debug-commands: [\d.]+ s: teleport trenches_envhazard_volume_fire_3' -Regex
        }
    },
    @{
        # The same in The Ancient Gods part 2, where the owner saw the squares (0.1.46): its electrical hazard
        # hits far harder than e1m2's fire (ui-layer.md section 13: the hit vignette about 42 of 255 against 6).
        Name = 'hud-hit-tag'; Kind = 'game'; OnlyByName = $true
        Proves = 'Hard hits and low health in The Ancient Gods part 2 with the launcher''s defaults: e5m2''s start, the player teleported into its electrical hazard (game_envhazard_volume_electrical_blue_1, no god mode); the wash filter on and taking the wash; the XR shots and GUI captures for a look at the HUD panel'
        Map = 'game/dlc2/e5m2_earth/e5m2_earth'
        Env = @('ETERNALVR_DEBUG_COMMANDS=10:g_setting_hud_auto_dismiss_tutorials 1;g_setting_tutorials 0|18:teleport game_envhazard_volume_electrical_blue_1')
        UiCaptures = 10
        Input = @()
        Timeline = {
            param($c)
            Wait-QaSeconds $c 6
            Save-QaXrShot $c 'before'
            if (-not (Wait-QaLog $c 'debug-commands: [\d.]+ s: teleport game_envhazard' 40)) { Add-QaNote $c 'the teleport into the hazard never ran'; return }
            foreach ($s in @(0.5, 0.5, 1, 1, 1.5, 2)) { Wait-QaSeconds $c $s; Save-QaXrShot $c "hit-$((Get-Date).ToString('HHmmssfff'))" }
            Wait-QaSeconds $c 3
            Save-QaXrShot $c 'end'
        }
        Asserts = {
            param($c)
            Test-QaPresent $c 'ui: the full-screen additive wash (hit and low-health vignette) is removed from the HUD'
            Test-QaPresent $c 'ui: first GUI image filtered for the wash'
            Test-QaAbsent $c 'ui: wash filter off'
            Test-QaPresent $c 'debug-commands: [\d.]+ s: teleport game_envhazard_volume_electrical_blue_1' -Regex
        }
    }
)

# Before the launcher's end-to-end suite, which stays last.
$e2e = @($script:QaScenarios | Where-Object { $_.Kind -eq 'e2e' })
$script:QaScenarios = @($script:QaScenarios | Where-Object { $_.Kind -ne 'e2e' }) + $hudScenarios + $e2e
