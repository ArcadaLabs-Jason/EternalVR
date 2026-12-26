# NGX's own work passing through the layer untouched (T-033; docs/rig-findings/ngx-passthru.md,
# src/vkcore/ngx_passthru.hpp). Dot-sourced by qa-suite.ps1 after qa-scenarios-sweep.ps1: added to
# $script:QaScenarios before the launcher's end-to-end suite. Both -Only only.
#
#   ngx-passthru          e1m2's start with DLSS Quality per eye, foveation Balanced (so its hooks are in the chain
#                         too) and the check on (ETERNALVR_TEST_NGX_PASSTHRU=1), 45 s in the map. On the last of the
#                         check's 10 s summaries: NGX made calls through the layer's hooks and every one reached the
#                         next layer once, with the same arguments, and came back with the same outputs and result;
#                         the layer called the next layer for nothing of its own inside NGX; NGX's modules made no
#                         hooked call outside the scopes; NGX was initialised, created eye R's feature and evaluated
#                         both eyes, and got exactly the evaluations the game asked for; no hooked function went
#                         unfollowed. Run it once with the game's own DLSS and once with -DlssDll (the newer DLL as
#                         the launcher passes it). Positive control: -GameEnv ETERNALVR_TEST_NGX_PASSTHRU=fault (the
#                         UI layer's barrier hook widens the source stages of the barriers NGX records) fails the
#                         unchanged checks and names vkCmdPipelineBarrier; -GameEnv ETERNALVR_TEST_NGX_PASSTHRU=unscoped
#                         (no scope around NGX's evaluations) fails the outside-the-scopes and evaluation checks.
#   ngx-passthru-release  the same with eye R's first feature failing (ETERNALVR_TEST_DLSS_TWIN_FAIL=1): the fallback
#                         to TAA makes the game release its feature, the try at once makes DLSS come back, and the
#                         game releases that feature again (eye R's with it) when its render size returns, so NGX's
#                         releases and later creates run under the check too: the same checks, and at least 2
#                         releases, 1 of eye R's, 2 creates and 2 of eye R's.

$script:QaNgxSummary = "ngx-passthru: summary: (\d+) call\(s\) by NGX through the layer's hooks: (\d+) unchanged, (\d+) rewritten, (\d+) dropped, (\d+) doubled, (\d+) with the result changed; (\d+) call\(s\) the layer made itself inside NGX; NGX calls: Init (\d+), CreateFeature (\d+) \(eye R's (\d+)\), Evaluate (\d+) of the game's (\d+) \(eye R's feature (\d+)\), ReleaseFeature (\d+) \(eye R's (\d+)\); calls from NGX's modules outside them: (\d+)(?:, first (\S+))?; callers:(.*); by function:(.*?)(?:; changes by NGX call:(.*))?$"

# The last summary line, its numbers by name; $null without one.
function Get-QaNgxSummary($Ctx) {
    $line = @(Get-QaMatches $Ctx $script:QaNgxSummary -Regex) | Select-Object -Last 1
    if (-not $line -or $line -notmatch $script:QaNgxSummary) { return $null }
    $n = { param($i) [long]$Matches[$i] }
    [pscustomobject]@{
        Calls = (& $n 1); Unchanged = (& $n 2); Rewritten = (& $n 3); Dropped = (& $n 4); Doubled = (& $n 5)
        ResultChanged = (& $n 6); Added = (& $n 7); Init = (& $n 8); Create = (& $n 9); TwinCreate = (& $n 10)
        Evaluate = (& $n 11); GameEvaluate = (& $n 12); TwinEvaluate = (& $n 13); Release = (& $n 14)
        TwinRelease = (& $n 15); Outside = (& $n 16); FirstOutside = $Matches[17]
        Callers = $Matches[18].Trim(); Functions = $Matches[19].Trim(); Changes = "$($Matches[20])".Trim()
        Line = $line.Trim()
    }
}

$script:QaNgxEnv = @('ETERNALVR_TEST_NGX_PASSTHRU=1', 'ETERNALVR_STEREO_DLSS=1', 'ETERNALVR_STEREO_DLSS_QUALITY=quality',
                     'ETERNALVR_FOVEATION=balanced')

$script:QaNgxAsserts = {
    param($c)
    Test-QaPresent $c 'ngx-passthru: on (ETERNALVR_TEST_NGX_PASSTHRU'
    Test-QaPresent $c "eye R's DLSS feature for the game's feature"
    Test-QaAbsent $c 'is hooked but not followed'
    Test-QaAbsent $c 'ngx-passthru: CHANGED inside NGX'
    Test-QaAbsent $c 'ngx-passthru: OUTSIDE NGX'
    Test-QaAbsent $c 'modules call the hooked functions: the rest are not told apart'
    $s = Get-QaNgxSummary $c
    $c.NgxSummary = $s
    Add-QaResult $c 'a summary of the check' ($null -ne $s) $(if ($s) { $s.Line -replace '^(.{0,300}).*$', '$1' } else { 'none' })
    if (-not $s) { return }
    Add-QaResult $c 'NGX made calls through the layer''s hooks' ($s.Calls -gt 0) "$($s.Calls); by function: $($s.Functions)"
    Add-QaResult $c 'every one unchanged' ($s.Unchanged -eq $s.Calls) "$($s.Unchanged) of $($s.Calls)"
    Add-QaResult $c 'none rewritten, dropped, doubled or with its result changed' (($s.Rewritten + $s.Dropped + $s.Doubled + $s.ResultChanged) -eq 0) "rewritten $($s.Rewritten), dropped $($s.Dropped), doubled $($s.Doubled), result changed $($s.ResultChanged)"
    Add-QaResult $c 'no call of the layer''s own inside NGX' ($s.Added -eq 0) "$($s.Added)"
    Add-QaResult $c 'no hooked call from NGX''s modules outside the scopes' ($s.Outside -eq 0) "$($s.Outside)$(if ($s.FirstOutside) { ", first $($s.FirstOutside)" })"
    Add-QaResult $c 'NGX initialised and created eye R''s feature' ($s.Init -ge 1 -and $s.Create -ge 1 -and $s.TwinCreate -ge 1) "Init $($s.Init), CreateFeature $($s.Create), eye R's $($s.TwinCreate); ReleaseFeature $($s.Release) (eye R's $($s.TwinRelease))"
    Add-QaResult $c 'both eyes evaluated, as often as the game asked' ($s.Evaluate -ge 200 -and $s.TwinEvaluate -ge 100 -and $s.Evaluate -eq $s.GameEvaluate) "Evaluate $($s.Evaluate) of the game's $($s.GameEvaluate), eye R's $($s.TwinEvaluate)"
    Add-QaNote $c "callers: $($s.Callers)"
    if ($s.Changes) { Add-QaNote $c "changes by NGX call: $($s.Changes)" }
}

$ngxScenarios = @(
    @{
        Name = 'ngx-passthru'; Kind = 'game'; OnlyByName = $true
        Proves = 'NGX''s own work passes through the layer untouched (T-033): with DLSS Quality per eye and foveation on, every call NGX makes through a function the layer hooks reaches the next layer once, unchanged, and comes back unchanged; the layer adds no call of its own inside NGX'
        Env = $script:QaNgxEnv
        Args = @('+r_antialiasing 2')
        Timeline = { param($c) Wait-QaSeconds $c 45; Save-QaXrShot $c 'end' }
        Asserts = $script:QaNgxAsserts
    },
    @{
        Name = 'ngx-passthru-release'; Kind = 'game'; OnlyByName = $true
        Proves = 'The same through NGX''s releases and the creates after them (eye R''s first feature failing, ETERNALVR_TEST_DLSS_TWIN_FAIL=1: the fallback to TAA and back)'
        Env = @($script:QaNgxEnv) + @('ETERNALVR_TEST_DLSS_TWIN_FAIL=1')
        Args = @('+r_antialiasing 2')
        Timeline = { param($c) Wait-QaSeconds $c 45; Save-QaXrShot $c 'end' }
        Asserts = {
            param($c)
            & $script:QaNgxAsserts $c
            $s = $c.NgxSummary
            if (-not $s) { return }
            Add-QaResult $c 'NGX released and created again under the check' ($s.Release -ge 2 -and $s.TwinRelease -ge 1 -and $s.Create -ge 2 -and $s.TwinCreate -ge 2) "ReleaseFeature $($s.Release) (eye R's $($s.TwinRelease)), CreateFeature $($s.Create) (eye R's $($s.TwinCreate))"
        }
    }
)

# Before the launcher's end-to-end suite, which stays last.
$e2e = @($script:QaScenarios | Where-Object { $_.Kind -eq 'e2e' })
$script:QaScenarios = @($script:QaScenarios | Where-Object { $_.Kind -ne 'e2e' }) + $ngxScenarios + $e2e
