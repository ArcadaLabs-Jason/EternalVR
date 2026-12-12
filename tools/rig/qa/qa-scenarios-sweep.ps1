# Known issues the test PC can check (docs/rig-findings/ki-rig-sweep.md, Round 3): measurements by name only (-Only),
# for a look at the shots and the notes. Dot-sourced by qa-suite.ps1 after qa-scenarios-arcade.ps1.
#
#   settings-restore    e1m2: the pause menu's Settings (the Game tab), then X (the left controller's primary) tapped
#                       and held with the pointer off the items: the hint bar's restore defaults (a hold button, R in
#                       the pad's X place) named X and sent; the hold restores the tab's defaults. B three times.
#   pause-new-game      from the title screen: Campaign, Game Slot 3's save deleted (X held, then the confirmation's
#                       YES), a New Game in that slot (the welcome popup, Hurt Me Plenty), then in e1m1_intro the left
#                       Menu button, B, the Menu button and B, and the death screen's LOAD CHECKPOINT (the intro's
#                       demons kill the idle player). Game Slot 3 only: slots 1 and 2 hold the saves other scenarios
#                       need, and the suite's cloud restore puts slot 3's save back after the run.
#   pe-resize-limit     Parallel Eye Rendering with ray tracing turned off and on 34 times (r_useRayTracing, as the
#                       Video menu's Apply writes it): the build count and the line that turns view 1's clones off;
#                       XR shots before and after.
#   res-scaling, res-scaling-mono
#                       the cvars the Video menu's Resolution Scaling Mode writes (rs_enable, rs_forceResolution;
#                       docs/rig-findings/engine-facts.md section 7a), written from the console in play as the menu
#                       writes them: Static 50% at 20 s, Dynamic at 45 s, Off at 70 s; the game settings line's
#                       read-backs and the 10 s GPU lines (ETERNALVR_GPU_TIMING=1) show which choice holds. Stereo
#                       (the default, with eye captures) and head-tracked mono as the launcher's Mono passes it.
#   entity-dump, entity-dump-2
#                       g_dumpSpawnedEntities 1 in four maps each, for entity names (a Berserk pickup, Mars Core's pod).
#   mars-core-pod       Mars Core's escape pod's start relay activated at the Slayer Gate checkpoint.

# The pause menu's rows (the main menu's: qa-menu.ps1), Settings the third.
$script:QaSweepSettingsY = $script:QaMenuRowY + 2 * $script:QaMenuRowStep
# A point on the frame with no item under it (the right edge, half way down).
$script:QaSweepEmptyX = 1250
$script:QaSweepEmptyY = 360

# A press of `$Lines` (input lines with the aim kept), held `$Hold` seconds (the restore defaults and delete buttons
# are hold buttons: a circle fills while the key is down), then `$Settle` seconds; a note with the layer's menu and
# prompt lines since the press.
function Invoke-QaSweepPress($Ctx, [string]$What, [string[]]$Aim, [string[]]$Lines, [double]$Settle = 2.5, [double]$Hold = 0.25) {
    $mark = Get-QaLogMark $Ctx
    Write-QaInput $Ctx (@($Aim) + $Lines); Wait-QaSeconds $Ctx $Hold
    Write-QaInput $Ctx @($Aim); Wait-QaSeconds $Ctx $Settle
    $seen = @((Get-QaLogAfter $Ctx $mark) -split "`r?`n" | Where-Object { $_ -match 'menu:|prompts:|mp guard: main menu|map load' } |
        ForEach-Object { ($_ -replace '^\S+\s+', '').Trim() } | Select-Object -First 10)
    Add-QaNote $Ctx "$What`: $(if ($seen.Count) { $seen -join ' / ' } else { 'no menu line' })"
    Save-QaGameWindowShot $Ctx $What; Save-QaXrShot $Ctx $What
}

# A trigger click at pixel ($X, $Y) of the frame on the newest menu panel, then `$Settle` seconds; a note with the
# layer's menu lines since the click, and shots.
function Invoke-QaSweepClick($Ctx, [string]$What, [double]$X, [double]$Y, [double]$Settle = 2.5) {
    $mark = Get-QaLogMark $Ctx
    $click = Invoke-QaMenuClick $Ctx (Get-QaMenuPanel $Ctx) $X $Y $mark '(?!)' $null
    Wait-QaSeconds $Ctx $Settle
    $seen = @((Get-QaLogAfter $Ctx $mark) -split "`r?`n" | Where-Object { $_ -match 'menu:|prompts:|mp guard: main menu|map load' } |
        Where-Object { $_ -notmatch 'test input' } | ForEach-Object { ($_ -replace '^\S+\s+', '').Trim() } | Select-Object -First 10)
    Add-QaNote $Ctx "$What ($click at $X, $Y): $(if ($seen.Count) { $seen -join ' / ' } else { 'no menu line' })"
    Save-QaGameWindowShot $Ctx $What; Save-QaXrShot $Ctx $What
}

# The death screen's LOAD CHECKPOINT (its first row, low on the left of the frame) clicked with the trigger, then up
# to 30 s for the player to be back: a note says what came (the checkpoint's load, the player alive again).
function Invoke-QaSweepLoadCheckpoint($Ctx) {
    $mark = Get-QaLogMark $Ctx
    Invoke-QaSweepClick $Ctx 'load-checkpoint' 194 573 2
    $back = Wait-QaLogAfter $Ctx $mark "mp guard: map load '[^']+'|forced view ends|aim: head aim on" 30
    Wait-QaSeconds $Ctx 3
    $after = @((Get-QaLogAfter $Ctx $mark) -split "`r?`n" | Where-Object { $_ -match 'map load|died|forced view ends|cutscene|menu: the cursor is gone' } |
        ForEach-Object { ($_ -replace '^\S+\s+', '').Trim() } | Select-Object -First 6)
    Add-QaNote $Ctx "load checkpoint: $(if ($back) { $back.Value } else { 'nothing within 30 s' }); $($after -join ' / ')"
    Save-QaGameWindowShot $Ctx 'after-load-checkpoint'; Save-QaXrShot $Ctx 'after-load-checkpoint'
}

# r_useRayTracing off and on `$Count` times from `$From` s, every `$Every` s.
function Get-QaSweepRtToggles([int]$From, [int]$Count, [int]$Every) {
    return @(for ($i = 0; $i -lt $Count; $i++) { '{0}:r_useRayTracing {1}' -f ($From + $i * $Every), (($i + 1) % 2) }) -join '|'
}

$script:QaSweepResSchedule = '20:rs_enable 0;rs_forceResolution 0.5|45:rs_forceResolution 0;rs_enable 1|70:rs_enable 0;rs_forceResolution 0'

function New-QaResScalingScenario([string]$Name, [string[]]$ModeEnv, [string]$Mode, [int]$EyeCaptures = 0) {
    return @{
        Name = $Name; Kind = 'game'; OnlyByName = $true; EyeCaptures = $EyeCaptures
        Proves = "The Video menu's Resolution Scaling Mode in $Mode`: its cvars written from the console in play as the menu writes them (Static 50% at 20 s, Dynamic at 45 s, Off at 70 s); the game settings line's read-backs and the GPU's 10 s lines say which choice holds"
        Env = @($ModeEnv) + @('ETERNALVR_GPU_TIMING=1', "ETERNALVR_DEBUG_COMMANDS=$script:QaSweepResSchedule")
        Timeline = {
            param($c)
            # Shots at 15, 40, 65 and 88 s: each choice 20 s after its write.
            foreach ($s in @(@('default', 15), @('static', 25), @('dynamic', 25), @('off', 23))) {
                Wait-QaSeconds $c $s[1]
                Save-QaXrShot $c $s[0]
            }
        }
        Asserts = {
            param($c)
            foreach ($l in @(Get-QaMatches $c 'game settings: ' | Select-Object -First 12)) {
                if ($l -match '^(\S+).*?(r_enableResolutionScale [^,]+, rs_enable [^,]+, rs_forceResolution [^,]+, rs_dropMilliseconds [^,]+)') {
                    Add-QaNote $c "game settings at $($Matches[1]): $($Matches[2])"
                }
            }
            foreach ($l in @(Get-QaMatches $c 'rs_enable' | Where-Object { $_ -notmatch 'game settings: ' } | Select-Object -First 12)) {
                Add-QaNote $c ($l.Trim() -replace '^(.{0,200}).*$', '$1')
            }
            Test-QaPresent $c 'debug-commands: [\d.]+ s: rs_forceResolution 0.5' -Regex
        }
    }
}

$script:QaScenarios = @(
    @{
        Name = 'pause-new-game'; Kind = 'game'; OnlyByName = $true; MenuMission = 'steps'
        Proves = 'A New Game in Game Slot 3 (its save deleted first with X and the confirmation), then e1m1_intro''s pause menu: the left Menu button, B and the Menu button again, with notes and shots after each'
        Env = @()
        Input = @()
        MenuSteps = {
            param($c)
            $panel = Get-QaMenuPanel $c
            $slot3 = @(Get-QaMenuAim $panel $script:QaMenuRowX ($script:QaMenuRowY + 2 * $script:QaMenuRowStep))
            Write-QaInput $c $slot3; Wait-QaSeconds $c 1.5
            Save-QaGameWindowShot $c 'slots'
            Invoke-QaSweepPress $c 'slot3-x' $slot3 @('left.primary = 1') -Hold 2.5
            # The confirmation's YES (NO is highlighted first).
            Invoke-QaSweepClick $c 'delete-yes' 530 454 3
            # NEW SLOT: Difficulty Select with the WELCOME TO DOOM ETERNAL! popup over it; its OK, then Hurt Me Plenty.
            Invoke-QaSweepClick $c 'new-slot' $script:QaMenuRowX ($script:QaMenuRowY + 2 * $script:QaMenuRowStep) 3
            Invoke-QaSweepClick $c 'welcome-ok' 640 594 2
            $mark = Get-QaLogMark $c
            Invoke-QaSweepClick $c 'hurt-me-plenty' 150 192 2
            for ($i = 1; $i -le 10; $i++) {
                $load = [regex]::Match((Get-QaLogAfter $c $mark), "mp guard: map load '([^']+)'")
                if ($load.Success) {
                    Add-QaResult $c "menu: the New Game loads e1m1_intro" ($load.Groups[1].Value -eq 'game/sp/e1m1_intro/e1m1_intro') $load.Value
                    return 'ok'
                }
                Save-QaGameWindowShot $c "after-difficulty-$i"
                Wait-QaSeconds $c 4
            }
            Add-QaResult $c 'menu: the New Game loads e1m1_intro' $false 'no map load within 40 s of the difficulty'
            return 'fail'
        }
        Timeline = {
            param($c)
            Wait-QaSeconds $c 12
            foreach ($p in @(@('menu-opened', 'left.menu = 1'), @('after-b', 'right.secondary = 1'), @('after-menu', 'left.menu = 1'),
                             @('after-menu-b', 'right.secondary = 1'))) {
                $mark = Get-QaLogMark $c
                Invoke-QaSweepPress $c $p[0] @() @($p[1])
                $back = [regex]::IsMatch((Get-QaLogAfter $c $mark), 'gameplay input back on')
                Add-QaNote $c "$($p[0]): $(if ($back) { 'the game took gameplay input back (the menu closed)' } else { 'no gameplay input back on line' })"
            }
            Invoke-QaSweepLoadCheckpoint $c
        }
        Asserts = { param($c) Test-QaPresent $c 'controllers: action pause' }
    },
    @{
        Name = 'settings-restore'; Kind = 'game'; OnlyByName = $true
        Proves = 'The pause menu''s Settings (the Game tab): the hint bar''s restore defaults (a hold button) named X and sent by it, a tap and then a hold; shots of the settings, after each press and after B'
        Env = @()
        Input = @()
        Timeline = {
            param($c)
            Wait-QaSeconds $c 8
            Invoke-QaSweepPress $c 'paused' @() @('left.menu = 1')
            $mark = Get-QaLogMark $c
            $click = Invoke-QaMenuClick $c (Get-QaMenuPanel $c) $script:QaMenuRowX $script:QaSweepSettingsY $mark '(?!)' $null
            Add-QaNote $c "settings: the click $click"
            Wait-QaSeconds $c 3
            Save-QaGameWindowShot $c 'settings'; Save-QaXrShot $c 'settings'
            $away = @(Get-QaMenuAim (Get-QaMenuPanel $c) $script:QaSweepEmptyX $script:QaSweepEmptyY)
            Write-QaInput $c $away; Wait-QaSeconds $c 1
            # A tap first (the game's restore is a hold), then a hold.
            Invoke-QaSweepPress $c 'after-x-tap' $away @('left.primary = 1') -Hold 0.3
            Invoke-QaSweepPress $c 'after-x' $away @('left.primary = 1') -Hold 2.5
            Invoke-QaSweepPress $c 'after-b' $away @('right.secondary = 1')
            Invoke-QaSweepPress $c 'after-b2' $away @('right.secondary = 1')
            Invoke-QaSweepPress $c 'after-b3' $away @('right.secondary = 1')
        }
        Asserts = {
            param($c)
            Test-QaPresent $c "prompts: the hint bar's hold button names R"
            Test-QaPresent $c 'menu: hint bar: R down'
        }
    },
    @{
        Name = 'pe-resize-limit'; Kind = 'game'; OnlyByName = $true
        Proves = 'Parallel Eye Rendering with ray tracing turned off and on 34 times: the clone builds counted and the line that turns view 1''s clones off; XR shots before and after'
        Env = @('ETERNALVR_PARALLEL_EYES=1', "ETERNALVR_DEBUG_COMMANDS=$(Get-QaSweepRtToggles 12 34 2)")
        Input = @()
        Timeline = {
            param($c)
            Wait-QaSeconds $c 9; Save-QaXrShot $c 'before'
            Wait-QaSeconds $c 75; Save-QaXrShot $c 'after'
            Wait-QaSeconds $c 5; Save-QaXrShot $c 'after2'
        }
        Asserts = {
            param($c)
            $builds = @(Get-QaMatches $c 'view-clones: build \d+: \d+ image' -Regex)
            Add-QaNote $c "clone builds logged: $($builds.Count)"
            foreach ($l in @(Get-QaMatches $c 'clones off|parallel eyes: (on|off)' -Regex | Select-Object -First 6)) { Add-QaNote $c ($l.Trim() -replace '^(.{0,220}).*$', '$1') }
            Test-QaPresent $c 'clones off, view 0 alone from now on'
        }
    },
    @{
        Name = 'entity-dump'; Kind = 'game'; OnlyByName = $true
        Proves = 'The spawned entities of Exultia, Cultist Base, Super Gore Nest and Mars Core (g_dumpSpawnedEntities 1 in each, the console log kept in the run folder), to find a Berserk pickup and Mars Core''s escape pod and Ion Catapult'
        Env = @('ETERNALVR_DEBUG_COMMANDS=3:god|5:g_dumpSpawnedEntities 1|10:map game/sp/e1m3_cult/e1m3_cult|50:g_dumpSpawnedEntities 1|55:map game/sp/e2m1_nest/e2m1_nest|95:g_dumpSpawnedEntities 1|100:map game/sp/e2m3_core/e2m3_core|140:g_dumpSpawnedEntities 1')
        Input = @()
        Timeline = { param($c) Wait-QaSeconds $c 150 }
        Asserts = { param($c) Test-QaPresent $c 'debug-commands: [\d.]+ s: g_dumpSpawnedEntities 1' -Regex }
    },
    @{
        Name = 'entity-dump-2'; Kind = 'game'; OnlyByName = $true; Map = 'game/sp/e1m1_intro/e1m1_intro'
        Proves = 'entity-dump''s list for Hell on Earth, Doom Hunter Base, Taras Nabad and Nekravol (part one), to find a Berserk pickup'
        Env = @('ETERNALVR_DEBUG_COMMANDS=3:god|5:g_dumpSpawnedEntities 1|10:map game/sp/e2m2_base/e2m2_base|50:g_dumpSpawnedEntities 1|55:map game/sp/e3m1_slayer/e3m1_slayer|95:g_dumpSpawnedEntities 1|100:map game/sp/e3m2_hell/e3m2_hell|140:g_dumpSpawnedEntities 1')
        Input = @()
        Timeline = { param($c) Wait-QaSeconds $c 150 }
        Asserts = { param($c) Test-QaPresent $c 'debug-commands: [\d.]+ s: g_dumpSpawnedEntities 1' -Regex }
    },
    @{
        Name = 'berserk-fists'; Kind = 'game'; OnlyByName = $true; Map = 'game/sp/e1m1_intro/e1m1_intro'
        Proves = 'The Berserk fists in the hand: Hell on Earth''s Berserk pickup (pickups_pickup_powerup_berserk_2, from entity-dump-2) taken by teleport under hand aim, the right hand ahead; the held item lines, XR shots at rest and 0.15 s into three punches (the right stick''s click)'
        Env = @('ETERNALVR_AIM=hand', 'ETERNALVR_DEBUG_COMMANDS=3:god;g_setting_hud_auto_dismiss_tutorials 1;g_setting_tutorials 0|6:teleport pickups_pickup_powerup_berserk_2')
        Input = @('right.aim = 0, 0', 'right.position = 0.2, -0.3, -0.35', 'left.aim = 0, 0', 'left.position = -0.2, -0.3, -0.35')
        Timeline = {
            param($c)
            Wait-QaSeconds $c 12
            Save-QaXrShot $c 'rest'
            $pose = @('right.aim = 0, 0', 'right.position = 0.2, -0.3, -0.35', 'left.aim = 0, 0', 'left.position = -0.2, -0.3, -0.35')
            for ($i = 1; $i -le 3; $i++) {
                Write-QaInput $c ($pose + 'right.click = 1'); Wait-QaSeconds $c 0.15
                Save-QaXrShot $c "punch-$i"
                Write-QaInput $c $pose; Wait-QaSeconds $c 1.5
            }
            Wait-QaSeconds $c 2; Save-QaXrShot $c 'after'
        }
        Asserts = {
            param($c)
            foreach ($l in @(Get-QaMatches $c "held item '|berserk|powerup|debug-commands: [\d.]+ s: teleport" -Regex | Select-Object -First 12)) {
                Add-QaNote $c ($l.Trim() -replace '^(.{0,220}).*$', '$1')
            }
            Test-QaPresent $c "held item 'weapon/player/fists_berserk" -Regex
        }
    },
    @{
        Name = 'mars-core-pod'; Kind = 'game'; OnlyByName = $true; Map = 'game/sp/e2m3_core/e2m3_core'
        Proves = 'Mars Core''s escape pod: the player at the Slayer Gate checkpoint, the pod''s start relay activated (entity names from entity-dump); notes say whether a cutscene or a ride came, XR shots every 5 s'
        Env = @('ETERNALVR_VIGNETTE=light', 'ETERNALVR_DEBUG_COMMANDS=3:god|5:teleport slayer_gate_player_start_slayer_checkpoint|10:activatetargets slayer_gate_escape_pod_start_relay|30:trigger slayer_gate_escape_pod_start_relay')
        Input = @()
        Timeline = {
            param($c)
            for ($i = 1; $i -le 12; $i++) { Wait-QaSeconds $c 5; Save-QaXrShot $c "t$($i * 5)" }
        }
        Asserts = {
            param($c)
            foreach ($l in @(Get-QaMatches $c 'debug-commands: [\d.]+ s|game: cutscene|vignette: (ride|launch)|forced view starts|map load|camera: ' -Regex | Select-Object -First 25)) {
                Add-QaNote $c ($l.Trim() -replace '^(.{0,200}).*$', '$1')
            }
        }
    },
    (New-QaResScalingScenario 'res-scaling' @() 'Stereo' 600),
    (New-QaResScalingScenario 'res-scaling-mono' @('ETERNALVR_MODE=mono', 'ETERNALVR_RENDER_SIZE=auto') 'head-tracked mono')
) + @($script:QaScenarios)
