# The Fortress of Doom's old computer under the motion controllers (features/input/arcade.hpp,
# vkcore/arcade_watch.hpp, docs/rig-findings/arcade-controls.md). By name only. Dot-sourced by qa-suite.ps1 after
# qa-scenarios-padmodel.ps1: added to $script:QaScenarios before the launcher's end-to-end suite.
#
#   fortress-arcade
#       Game Slot 1's Continue Game (the 100% save: the late Fortress of Doom), hand aim with the scripted
#       controllers. The debug schedule puts the player at the computer (teleport mancave_interact_hub_doom_arcade_1,
#       then facing it: docs/rig-findings/fortress-spots.md section 5); Use (the weapon hand's stick click) with the
#       hand pointed down at it opens it (`arcade: closed -> the computer's menus`). In the chooser the left stick
#       right and left moves the selection (the D-pad), A picks the DOOM file and starts classic DOOM (`-> classic
#       DOOM`); A through classic DOOM's title menu (New Game, the episode, the skill), then the left stick walks,
#       the right stick turns and the right trigger fires. The Menu button opens classic DOOM's own menu, the left
#       stick down to Quit Game and A go back to the chooser (`classic DOOM -> the computer's menus`), and the Menu
#       button closes the computer (`-> closed`). Checks: the watch and the pad's first read, the screens and the
#       close, no gameplay action but the pause between the open and the close, the gameplay actions back after it
#       (a jump: `controllers: action jump`), and the monitor's picture changing at each step (the XR shots' mean
#       difference over the monitor, over 4 of 255). Then, with the computer as it was left (its interactable,
#       activator and screen 0 stay set), the weapon wheel's inhibit bits: the watch holds the player as `held ...
#       as it was left` and stays closed while the wheel and a jump go out; a second Use opens it again
#       (`opening 2`) and the Menu button closes it (two close lines).

$script:QaArcadeOpen = 'arcade: closed -> the computer''s menus'
$script:QaArcadeClassic = 'arcade: the computer''s menus -> classic DOOM'
$script:QaArcadeClosed = 'arcade: (the computer''s menus|classic DOOM) -> closed'
$script:QaArcadeLeftClassic = 'arcade: classic DOOM -> (the computer''s menus|closed)'
$script:QaArcadeRest = @('right.aim = 0, -55', 'left.aim = 0, -30')

function Invoke-QaArcadePress($Ctx, [string[]]$Lines, [double]$Seconds = 0.3, [double]$After = 1.2) {
    Write-QaInput $Ctx ($script:QaArcadeRest + $Lines); Wait-QaSeconds $Ctx $Seconds
    Write-QaInput $Ctx $script:QaArcadeRest; Wait-QaSeconds $Ctx $After
}

# The mean difference (0 to 255) of the left eye's monitor area (the middle of the left half of the XR shot, where
# the computer's screen fills the view) between two of the scenario's shots; -1 when either is missing.
function Get-QaArcadeShotChange($Ctx, [string]$A, [string]$B) {
    $fa = Get-ChildItem -LiteralPath $Ctx.Out -Filter "fortress-arcade-$A-xr-*.png" -ErrorAction SilentlyContinue | Select-Object -First 1
    $fb = Get-ChildItem -LiteralPath $Ctx.Out -Filter "fortress-arcade-$B-xr-*.png" -ErrorAction SilentlyContinue | Select-Object -First 1
    if (-not $fa -or -not $fb) { return -1.0 }
    Add-Type -AssemblyName System.Drawing
    $ia = [System.Drawing.Bitmap]::FromFile($fa.FullName); $ib = [System.Drawing.Bitmap]::FromFile($fb.FullName)
    try {
        $w = [int]($ia.Width / 2); $sum = 0.0; $n = 0
        for ($y = [int]($ia.Height * 0.25); $y -lt [int]($ia.Height * 0.6); $y += 4) {
            for ($x = [int]($w * 0.35); $x -lt [int]($w * 0.95); $x += 4) {
                $p = $ia.GetPixel($x, $y); $q = $ib.GetPixel($x, $y)
                $sum += ([math]::Abs($p.R - $q.R) + [math]::Abs($p.G - $q.G) + [math]::Abs($p.B - $q.B)) / 3.0; $n++
            }
        }
        return $sum / [math]::Max(1, $n)
    } finally { $ia.Dispose(); $ib.Dispose() }
}

$arcadeScenarios = @(
    @{
        Name = 'fortress-arcade'; Kind = 'game'; OnlyByName = $true
        MenuMission = 'continue'; MenuSlot = 1; MenuMap = 'game/hub/hub'
        MenuSaveNote = 'the 100% save (a finished campaign: Continue Game loads the late Fortress of Doom)'
        Proves = 'The Fortress''s old computer under the motion controllers: Use opens it, the controllers act as a pad there (the chooser, classic DOOM: walk, turn, fire) with their gameplay actions held back, the Menu button closes it and the gameplay actions come back'
        Env = @('ETERNALVR_AIM=hand',
                'ETERNALVR_DEBUG_COMMANDS=5:god;g_setting_hud_auto_dismiss_tutorials 1;g_setting_tutorials 0|8:teleport mancave_interact_hub_doom_arcade_1|9:setviewpos 7.47 45.59 -9.7 34.5')
        Input = $script:QaArcadeRest
        Timeline = {
            param($c)
            if (-not (Wait-QaLog $c 'debug-commands: [\d.]+ s: setviewpos 7\.47 45\.59' 40)) { Add-QaNote $c 'the setviewpos to the computer never ran'; return }
            Wait-QaSeconds $c 3
            Save-QaXrShot $c 'at-computer'
            $opened = $false
            foreach ($pitch in -55, -60, -50, -65) {
                $script:QaArcadeRest = @("right.aim = 0, $pitch", 'left.aim = 0, -30')
                Invoke-QaArcadePress $c @('right.click = 1') 0.3 0.5
                if (Wait-QaLog $c ([regex]::Escape($script:QaArcadeOpen)) 4) { Add-QaNote $c "opened with the hand $pitch deg"; $opened = $true; break }
            }
            if (-not $opened) { Save-QaXrShot $c 'not-opened'; return }
            Wait-QaSeconds $c 3
            Save-QaXrShot $c 'chooser'
            Invoke-QaArcadePress $c @('left.stick = 1, 0') 0.4 1.0
            Save-QaXrShot $c 'chooser-right'
            Invoke-QaArcadePress $c @('left.stick = -1, 0') 0.4 1.0
            Save-QaXrShot $c 'chooser-left'
            Invoke-QaArcadePress $c @('right.primary = 1') 0.3 1.0
            if (-not (Wait-QaLog $c ([regex]::Escape($script:QaArcadeClassic)) 8)) {
                Add-QaNote $c 'A did not start classic DOOM within 8 s'
                Save-QaXrShot $c 'no-classic'
            } else {
                Wait-QaSeconds $c 4
                Save-QaXrShot $c 'classic-title'
                # Classic DOOM's title menu: A opens it and picks New Game, the episode and the skill.
                for ($k = 1; $k -le 4; $k++) { Invoke-QaArcadePress $c @('right.primary = 1') 0.3 1.5; Save-QaXrShot $c "classic-a$k" }
                Wait-QaSeconds $c 3
                Save-QaXrShot $c 'classic-start'
                Invoke-QaArcadePress $c @('left.stick = 0, 1') 2.0 0.5
                Save-QaXrShot $c 'classic-walked'
                Invoke-QaArcadePress $c @('right.stick = 1, 0') 1.0 0.5
                Save-QaXrShot $c 'classic-turned'
                # The shot while the trigger is held: the gun's flash and recoil.
                Write-QaInput $c ($script:QaArcadeRest + 'right.trigger = 1'); Wait-QaSeconds $c 0.6
                Save-QaXrShot $c 'classic-fired'
                Write-QaInput $c $script:QaArcadeRest; Wait-QaSeconds $c 1.0
                # Leaving classic DOOM as with a pad: the Menu button (Escape) opens its own menu, the left stick
                # down to Quit Game, and A there goes back to the computer's file chooser (no question).
                Invoke-QaArcadePress $c @('left.menu = 1') 0.3 1.5
                Save-QaXrShot $c 'classic-menu'
                for ($k = 1; $k -le 3; $k++) { Invoke-QaArcadePress $c @('left.stick = 0, -1') 0.3 0.8 }
                Save-QaXrShot $c 'classic-quit-row'
                Invoke-QaArcadePress $c @('right.primary = 1') 0.3 0.5
                if (-not (Wait-QaLog $c $script:QaArcadeLeftClassic 5)) { Add-QaNote $c 'Quit Game did not leave classic DOOM within 5 s' }
                Wait-QaSeconds $c 2
                Save-QaXrShot $c 'after-classic'
            }
            Invoke-QaArcadePress $c @('left.menu = 1') 0.3 2.0
            if (-not (Wait-QaLog $c $script:QaArcadeClosed 5)) {
                Add-QaNote $c 'the Menu button did not close the computer within 5 s; B then the Menu button again'
                Save-QaXrShot $c 'menu-pressed'
                Invoke-QaArcadePress $c @('right.secondary = 1') 0.3 1.5
                Invoke-QaArcadePress $c @('left.menu = 1') 0.3 2.0
                [void](Wait-QaLog $c $script:QaArcadeClosed 5)
            }
            Wait-QaSeconds $c 2
            Save-QaXrShot $c 'closed'
            Invoke-QaArcadePress $c @('right.primary = 1') 0.3 1.5
            # Another source of inhibit bits with the computer as it was left (the last used interactable, its
            # activator and screen 0 stay set): the weapon wheel (0x18), held 1.8 s, then a jump (no walk: the
            # second Use needs the player where the schedule put him).
            Invoke-QaArcadePress $c @('right.stick = 0, -1') 1.8 1.0
            Save-QaXrShot $c 'wheel-after-close'
            Invoke-QaArcadePress $c @('right.primary = 1') 0.3 2.0
            # A fresh Use opens it again (its screen goes from 0 to the chooser's 1), and the Menu button closes it.
            # The close leaves the player standing back from the computer, facing it: the hand goes down in steps.
            $reopened = $false
            foreach ($pitch in -20, -30, -40, -50, -60) {
                $script:QaArcadeRest = @("right.aim = 0, $pitch", 'left.aim = 0, -30')
                Invoke-QaArcadePress $c @('right.click = 1') 0.3 0.5
                if (Wait-QaLog $c 'arcade: closed -> the computer''s menus \(screen \d+, opening 2\)' 3) { Add-QaNote $c "opened again with the hand $pitch deg"; $reopened = $true; break }
            }
            if (-not $reopened) { Add-QaNote $c 'the second Use did not open the computer' }
            Wait-QaSeconds $c 2
            Save-QaXrShot $c 'reopened'
            Invoke-QaArcadePress $c @('left.menu = 1') 0.3 2.0
            Save-QaXrShot $c 'closed-again'
        }
        Asserts = {
            param($c)
            Test-QaPresent $c 'arcade: on: while the Fortress''s old computer is up'
            Test-QaPresent $c $script:QaArcadeOpen
            Test-QaPresent $c 'the old computer: the controllers'' pad answers the game''s first read'
            Test-QaPresent $c $script:QaArcadeClassic
            Test-QaPresent $c 'arcade: classic DOOM -> the computer''s menus'
            Test-QaPresent $c $script:QaArcadeClosed -Regex
            foreach ($step in @(@('chooser', 'chooser-right', 'the left stick right moved the chooser''s selection'),
                                @('classic-title', 'classic-a1', 'A picked in classic DOOM''s menu'),
                                @('classic-start', 'classic-walked', 'the left stick walked in classic DOOM'),
                                @('classic-walked', 'classic-turned', 'the right stick turned in classic DOOM'),
                                @('classic-turned', 'classic-fired', 'the right trigger fired in classic DOOM'),
                                @('classic-fired', 'classic-menu', 'the Menu button opened classic DOOM''s menu'))) {
                $d = Get-QaArcadeShotChange $c $step[0] $step[1]
                Add-QaResult $c "$($step[2]) (the monitor's picture changed)" ($d -gt 4.0) ('mean difference {0:N1} of 255, {1} to {2}' -f $d, $step[0], $step[1])
            }
            $span = @(Get-QaLogSpan $c ([regex]::Escape($script:QaArcadeOpen)) $script:QaArcadeClosed)
            $actions = @($span | Where-Object { $_ -match 'controllers: action (\S+)' -and $Matches[1] -ne 'pause' })
            Add-QaResult $c 'no gameplay action but the pause while the computer is up' ($span.Count -gt 0 -and $actions.Count -eq 0) (($actions | Select-Object -First 5) -join ' | ')
            $after = @(Get-QaLogSpan $c $script:QaArcadeClosed 'a line no log has')
            $jump = @($after | Where-Object { $_ -match 'controllers: action jump' })
            Add-QaResult $c 'the gameplay actions back after the close (A jumps)' ($jump.Count -gt 0) ''
            $firstClose = @(Get-QaLogSpan $c $script:QaArcadeClosed 'opening 2\)')
            $held = @($firstClose | Where-Object { $_ -match 'arcade: the player is held \(inhibit 0x[0-9A-F]+\) with the old computer as it was left' })
            $wheel = @($firstClose | Where-Object { $_ -match 'controllers: action weapon_wheel' })
            $reopen = @($firstClose | Where-Object { $_ -match 'arcade: closed -> ' })
            Add-QaResult $c 'after the close the weapon wheel''s inhibit bits held the player with the computer as it was left, and it stayed closed' ($held.Count -gt 0 -and $reopen.Count -eq 0) "$($held.Count) held line(s), $($reopen.Count) open line(s) before the second Use"
            Add-QaResult $c 'the gameplay actions went out meanwhile (the wheel, a jump)' ($wheel.Count -gt 0 -and @($firstClose | Where-Object { $_ -match 'controllers: action jump' }).Count -gt 0) ''
            Test-QaPresent $c 'arcade: closed -> the computer''s menus \(screen \d+, opening 2\)' -Regex
            $closes = @(Get-QaMatches $c $script:QaArcadeClosed -Regex)
            Add-QaResult $c 'the computer closed twice (after the first Use and after the second)' ($closes.Count -eq 2) "$($closes.Count) close line(s)"
        }
    }
)

# Before the launcher's end-to-end suite, which stays last.
$e2e = @($script:QaScenarios | Where-Object { $_.Kind -eq 'e2e' })
$script:QaScenarios = @($script:QaScenarios | Where-Object { $_.Kind -ne 'e2e' }) + $arcadeScenarios + $e2e
