# Rotating platforms (docs/rig-findings/platform-spin.md). Dot-sourced by qa-suite.ps1 after qa-scenarios-motion.ps1:
# added to $script:QaScenarios before the launcher's end-to-end suite.
#
#   ride-platform-spin
#       e1m2 cp_05_dash, hand aim and snap turn (as in a player's report): capitol_target_relay_775 starts the dash
#       puzzle's generator platform (capitol_generator_platform_anchor, 360 degrees in 10 s, again and again), which
#       the checkpoint's spawn stands on. The weapon hand still for the ride's first seconds, then turned 10 degrees
#       one way, back, 10 the other way and back, 3 s each. From the camera trace, the game's view yaw from 1 s after
#       the ride's start line for 17 s: every second turns 6 to 66 degrees, and the median second 32 to 40. The band
#       is the platform's 36, plus or minus a hand turn of 10, plus or minus another 20 where the game's turned value
#       lands on one of head aim's 32 recent writes and takes its head yaw for a frame (a one-off of up to the hand's
#       turn, seen with the simulator's hand easing exactly back; docs/rig-findings/platform-spin.md section 5).
#       Before the fix the view spun at 530 to 740 degrees a second while the hand was 10 degrees off.

$script:QaSpinRideStart = 'game: ride (\d+) starts: the player carried'

# The game's view yaw rate (degrees a second, unwrapped) in each whole second from $From for $Seconds, from the camera
# trace's `game (pitch yaw roll)`.
function Get-QaSpinRates($Ctx, [double]$From, [int]$Seconds) {
    $bins = @{}
    $prev = $null
    $pattern = '^\[\s*([\d.]+)\] \[\s*\d+\] camera: (?:sync )?trace \d+: game \((-?[\d.]+) (-?[\d.]+)'
    foreach ($m in [regex]::Matches((Get-QaLogText $Ctx), $pattern, 'Multiline')) {
        $t = [double]::Parse($m.Groups[1].Value, [Globalization.CultureInfo]::InvariantCulture)
        $yaw = [double]::Parse($m.Groups[3].Value, [Globalization.CultureInfo]::InvariantCulture)
        if ($null -ne $prev) { $d = (($yaw - $prev.Raw + 540.0) % 360.0) - 180.0; $u = $prev.U + $d } else { $u = $yaw }
        $prev = @{ Raw = $yaw; U = $u }
        if ($t -lt $From -or $t -ge $From + $Seconds) { continue }
        $k = [int][Math]::Floor($t - $From)
        if (-not $bins.ContainsKey($k)) { $bins[$k] = New-Object System.Collections.ArrayList }
        [void]$bins[$k].Add(@($t, $u))
    }
    $rates = New-Object System.Collections.ArrayList
    foreach ($k in ($bins.Keys | Sort-Object)) {
        $v = $bins[$k]
        if ($v.Count -lt 2) { continue }
        $dt = $v[$v.Count - 1][0] - $v[0][0]
        if ($dt -le 0.5) { continue }
        [void]$rates.Add(($v[$v.Count - 1][1] - $v[0][1]) / $dt)
    }
    return , $rates
}

function Test-QaSpinRide($Ctx, [double]$MinRate, [double]$MaxRate, [double]$MinMedian, [double]$MaxMedian) {
    $start = @(Get-QaMotionEvents $Ctx $script:QaSpinRideStart) | Select-Object -First 1
    Add-QaResult $Ctx 'the platform carries the player (a ride starts)' ([bool]$start) $(if ($start) { $start.M.Value } else { 'no ride line' })
    if (-not $start) { return }
    $rates = Get-QaSpinRates $Ctx ($start.T + 1.0) 17
    $text = ($rates | ForEach-Object { [string]::Format([Globalization.CultureInfo]::InvariantCulture, '{0:F1}', $_) }) -join ' '
    $out = @($rates | Where-Object { $_ -lt $MinRate -or $_ -gt $MaxRate })
    Add-QaResult $Ctx "every second of the ride turns the view $MinRate to $MaxRate degrees" ($rates.Count -ge 15 -and $out.Count -eq 0) "$($rates.Count) second(s), deg/s: $text"
    $sorted = @($rates | Sort-Object)
    $median = if ($sorted.Count) { $sorted[[int][Math]::Floor($sorted.Count / 2)] } else { [double]::NaN }
    Add-QaResult $Ctx "the median second turns it $MinMedian to $MaxMedian degrees (the platform's 36)" ($median -ge $MinMedian -and $median -le $MaxMedian) ([string]::Format([Globalization.CultureInfo]::InvariantCulture, '{0:F1} deg/s', $median))
}

$platformScenarios = @(
    @{
        Name = 'ride-platform-spin'; Kind = 'game'; OnlyByName = $true
        Proves = 'On a rotating platform the view turns with the platform only, wherever the aiming hand turns (e1m2 dash puzzle generator, hand aim)'
        Map = 'game/sp/e1m2_battle/e1m2_battle -checkpoint cp_05_dash'
        Env = @('ETERNALVR_AIM=hand', 'ETERNALVR_TURN=snap', 'ETERNALVR_TEST_CAMERA_TRACE=all', 'ETERNALVR_GAME_MOTION_TRACE=1',
                "ETERNALVR_DEBUG_COMMANDS=3:$script:QaMotionQuiet|5:activatetargets capitol_target_relay_775")
        Input = $script:QaRestPose
        Timeline = {
            param($c)
            Wait-QaSeconds $c 7
            foreach ($y in 10, 0, -10, 0) {
                Write-QaInput $c @('left.aim = 0, 30', 'left.position = -0.2, -0.45, -0.25', "right.aim = $y, 30", 'right.position = 0.2, -0.45, -0.25')
                Wait-QaSeconds $c 3
            }
            Wait-QaSeconds $c 5
        }
        Asserts = {
            param($c)
            Test-QaPresent $c 'debug-commands: 5.0 s: activatetargets capitol_target_relay_775'
            Test-QaPresent $c 'controllers: on: aim hand'
            Test-QaSpinRide $c 6 66 32 40
        }
    }
)

# Before the launcher's end-to-end suite, which stays last.
$e2e = @($script:QaScenarios | Where-Object { $_.Kind -eq 'e2e' })
$script:QaScenarios = @($script:QaScenarios | Where-Object { $_.Kind -ne 'e2e' }) + $platformScenarios + $e2e
