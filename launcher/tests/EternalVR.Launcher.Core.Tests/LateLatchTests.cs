using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using EternalVR.Launcher.Core.Launch;
using EternalVR.Launcher.Core.Settings;
using Xunit;

namespace EternalVR.Launcher.Core.Tests
{
    /// <summary>"Fresher head turn (experimental)" on the Advanced tab's View group: the head located again when each
    /// frame starts drawing (the layer's <c>ETERNALVR_LATE_LATCH</c>, src/vkcore/presenter_late.cpp); off by
    /// default.</summary>
    public class LateLatchTests
    {
        private const string Variable = "ETERNALVR_LATE_LATCH";

        private static LaunchInputs Inputs(LauncherSettings s = null, bool parallelEyesGame = true) => new LaunchInputs
        {
            GameRoot = @"E:\SteamLibrary\steamapps\common\DOOMEternal",
            LayerDir = @"E:\EternalVR\layer",
            LogDir = @"E:\data\logs\20261123-010000",
            Settings = s ?? new LauncherSettings(),
            ForcedCvars = ForcedCvars.Parse(TestData.Read("forced-cvars.txt")),
            ParallelEyesGame = parallelEyesGame,
        };

        private static Dictionary<string, string> Env(LauncherSettings s = null, bool parallelEyesGame = true) =>
            LaunchPlanBuilder.Build(Inputs(s, parallelEyesGame)).Environment.ToDictionary(e => e.Key, e => e.Value);

        [Fact]
        public void OffByDefaultAndAbsentWhenOff()
        {
            Assert.False(new LauncherSettings().LateLatch);
            Assert.False(SettingsPresets.Recommended.Values().LateLatch);
            Assert.False(Env().ContainsKey(Variable));
            Assert.False(Env(new LauncherSettings { LateLatch = false, Mode = VrMode.Mono }).ContainsKey(Variable));
        }

        [Fact]
        public void PassedInStereoAndInMono()
        {
            Assert.Equal("1", Env(new LauncherSettings { LateLatch = true })[Variable]);
            Assert.Equal("1", Env(new LauncherSettings { LateLatch = true, Mode = VrMode.Mono })[Variable]);
            // In mono neither Parallel Eye Rendering nor Alternate eyes runs, so they do not hold it back.
            Assert.Equal("1", Env(new LauncherSettings { LateLatch = true, Mode = VrMode.Mono, ParallelEyes = true })[Variable]);
            Assert.Equal("1", Env(new LauncherSettings { LateLatch = true, Mode = VrMode.Mono, AlternateEyes = AlternateEyesMode.On })[Variable]);
        }

        [Fact]
        public void NotWithParallelEyesOrAlternateEyesInStereo()
        {
            Assert.False(Env(new LauncherSettings { LateLatch = true, ParallelEyes = true }).ContainsKey(Variable));
            Assert.False(Env(new LauncherSettings { LateLatch = true, AlternateEyes = AlternateEyesMode.Auto }).ContainsKey(Variable));
            Assert.False(Env(new LauncherSettings { LateLatch = true, AlternateEyes = AlternateEyesMode.On }).ContainsKey(Variable));
            // Parallel Eye Rendering asked for on a game build it does not run on: the standard renderer, so passed.
            Assert.Equal("1", Env(new LauncherSettings { LateLatch = true, ParallelEyes = true }, parallelEyesGame: false)[Variable]);
        }

        [Fact]
        public void PassedExactlyWhenTheWindowDoesNotGreyItOut()
        {
            foreach (var on in new[] { false, true })
                foreach (var mode in new[] { VrMode.Stereo, VrMode.Mono })
                    foreach (var alt in new[] { AlternateEyesMode.Off, AlternateEyesMode.Auto, AlternateEyesMode.On })
                        foreach (var parallel in new[] { false, true })
                            foreach (var game in new[] { false, true })
                            {
                                var s = new LauncherSettings { LateLatch = on, Mode = mode, AlternateEyes = alt, ParallelEyes = parallel };
                                var applies = SettingRules.WhyNot(Setting.LateLatch, s, game) == null;
                                Assert.Equal(on && applies, LauncherSettings.LateLatchOn(s, game));
                                Assert.Equal(on && applies, Env(s, game).ContainsKey(Variable));
                            }
        }

        [Fact]
        public void GreyedOutWithTheReason()
        {
            Assert.Null(SettingRules.WhyNot(Setting.LateLatch, new LauncherSettings()));
            Assert.Null(SettingRules.WhyNot(Setting.LateLatch, new LauncherSettings { Mode = VrMode.Mono }));
            Assert.Equal(SettingRules.NotWithParallelEyes, SettingRules.WhyNot(Setting.LateLatch, new LauncherSettings { ParallelEyes = true }));
            Assert.Equal(SettingRules.NotWithAlternateEyes, SettingRules.WhyNot(Setting.LateLatch, new LauncherSettings { AlternateEyes = AlternateEyesMode.Auto }));
            Assert.Equal(SettingRules.NotWithAlternateEyes, SettingRules.WhyNot(Setting.LateLatch, new LauncherSettings { AlternateEyes = AlternateEyesMode.On }));
        }

        [Fact]
        public void SavedInTheProfile()
        {
            Assert.Contains("late_latch = 1", new LauncherSettings { LateLatch = true }.Serialize());
            Assert.Contains("late_latch = 0", new LauncherSettings().Serialize());
            Assert.True(LauncherSettings.Parse(new LauncherSettings { LateLatch = true }.Serialize()).LateLatch);
            Assert.False(LauncherSettings.Parse("schema_version = 2\nframe_pacing = headset\n").LateLatch);
            Assert.True(LauncherSettings.Parse("schema_version = 2\nlate_latch = on\n").LateLatch);
            Assert.Equal(new[] { "late_latch" }, SettingKeys.Of(Setting.LateLatch));
        }

        [Fact]
        public void AnAdvancedViewRowMarkedExperimental()
        {
            // In the View group, right after Shared sun shadows (SettingRules.Setting is in window order).
            Assert.Equal(Setting.SharedSun + 1, Setting.LateLatch);
            var text = SettingTexts.For(Setting.LateLatch);
            Assert.Equal("Fresher head turn (experimental)", text.Label);
            Assert.Contains("Off by default", text.Tooltip);
            Assert.Contains("not yet tried in a headset", text.Tooltip);
            Assert.DoesNotContain("\u2014", text.Tooltip);
        }

        [Fact]
        public void TheLayerReadsTheVariable()
        {
            Assert.Contains("L\"" + Variable + "\"", File.ReadAllText(RepoFile("src", "vkcore", "xr_presenter.cpp")));
        }

        private static string RepoFile(params string[] parts)
        {
            for (var dir = new DirectoryInfo(AppContext.BaseDirectory); dir != null; dir = dir.Parent)
            {
                var path = Path.Combine(new[] { dir.FullName }.Concat(parts).ToArray());
                if (File.Exists(path)) return path;
            }
            throw new FileNotFoundException(string.Join("/", parts));
        }
    }
}
