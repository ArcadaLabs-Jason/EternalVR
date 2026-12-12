using System.Collections.Generic;
using System.IO;
using System.Linq;
using EternalVR.Launcher.Core.Headsets;
using EternalVR.Launcher.Core.Launch;
using EternalVR.Launcher.Core.Settings;
using Xunit;

namespace EternalVR.Launcher.Core.Tests
{
    public class FsrSettingsTests
    {
        private static HeadsetFacts Quest3Facts() => new HeadsetFacts
        {
            RuntimeName = "VirtualDesktopXR",
            SystemName = "Quest 3",
            Limits = new ViewLimits
            {
                Recommended = new Extent(2496, 2688),
                MaxImageRect = new Extent(4096, 4096),
                MaxSwapchain = new Extent(16384, 16384),
            },
        };

        private static OpenXrProbeResult Quest3() => new OpenXrProbeResult
        {
            RuntimeName = "VirtualDesktopXR",
            SystemName = "Quest 3",
            Limits = Quest3Facts().Limits,
        };

        private static Dictionary<string, string> Env(LaunchPlan p) =>
            p.Environment.ToDictionary(e => e.Key, e => e.Value);

        [Fact]
        public void FsrSettingsRoundTripThroughLauncherIni()
        {
            var s = new LauncherSettings
            {
                AntiAliasing = AntiAliasingMode.Fsr,
                FsrQuality = FsrQuality.Balanced,
                FsrModel = FsrModel.Fsr4,
                FsrSharpness = FsrSharpness.Medium,
            };
            var text = s.Serialize();
            Assert.Contains("anti_aliasing = fsr", text);
            Assert.Contains("fsr_quality = balanced", text);
            Assert.Contains("fsr_model = fsr4", text);
            Assert.Contains("fsr_sharpness = medium", text);

            var parsed = LauncherSettings.Parse(text);
            Assert.Equal(AntiAliasingMode.Fsr, parsed.AntiAliasing);
            Assert.Equal(FsrQuality.Balanced, parsed.FsrQuality);
            Assert.Equal(FsrModel.Fsr4, parsed.FsrModel);
            Assert.Equal(FsrSharpness.Medium, parsed.FsrSharpness);

            var legacyParsed = LauncherSettings.Parse("fsr_model = fsr4_lite\n");
            Assert.Equal(FsrModel.Fsr4, legacyParsed.FsrModel);
        }

        [Fact]
        public void FsrRowsWaitForStereoAndFsrMode()
        {
            var taa = new LauncherSettings();
            var monoFsr = new LauncherSettings { Mode = VrMode.Mono, AntiAliasing = AntiAliasingMode.Fsr };
            var fsr = new LauncherSettings { AntiAliasing = AntiAliasingMode.Fsr };

            foreach (var setting in new[] { Setting.FsrQuality, Setting.FsrModel, Setting.FsrSharpness, Setting.FsrInHeadset })
            {
                Assert.Equal(SettingRules.NeedsFsr, SettingRules.WhyNot(setting, taa));
                Assert.Equal(SettingRules.NeedsStereo, SettingRules.WhyNot(setting, monoFsr));
                Assert.Null(SettingRules.WhyNot(setting, fsr));
            }
            Assert.Null(SettingRules.WhyNot(Setting.ScreenReflections, fsr));
        }

        [Fact]
        public void StereoFsrPlanEmitsEnvVarsWithoutDlssDllAndBudgetsOnNonRtxCards()
        {
            var s = new LauncherSettings
            {
                AntiAliasing = AntiAliasingMode.Fsr,
                FsrQuality = FsrQuality.Quality,
                FsrModel = FsrModel.Fsr4,
                FsrSharpness = FsrSharpness.Low,
            };
            var plan = LaunchPlanBuilder.Build(new LaunchInputs
            {
                GameRoot = @"E:\Games\DOOMEternal",
                LayerDir = @"E:\EternalVR\layer",
                Settings = s,
                ForcedCvars = ForcedCvars.Parse(TestData.Read("forced-cvars.txt")),
                RuntimeProbe = Quest3(),
                NvidiaRtx = false,
            });
            var env = Env(plan);
            Assert.Equal("1", env["ETERNALVR_STEREO_DLSS"]);
            Assert.Equal("quality", env["ETERNALVR_STEREO_DLSS_QUALITY"]);
            Assert.Equal("1", env["ETERNALVR_FSR"]);
            Assert.Equal("fsr4", env["ETERNALVR_FSR_MODEL"]);
            Assert.Equal("0.3", env["ETERNALVR_FSR_SHARPNESS"]);
            Assert.Equal(@"E:\EternalVR\layer", env["ETERNALVR_FSR_DIR"]);
            Assert.False(env.ContainsKey("ETERNALVR_DLSS_DLL"));
            Assert.Contains("+r_antialiasing 2", plan.CommandLine);
            Assert.Equal("2496x2688", env["ETERNALVR_RENDER_SIZE"]);
            Assert.Equal(2.0 / 3.0, RenderSizeChoice.DlssInputFor(s, rtxCard: false), 6);

            var eachEye = HeadsetView.EachEye(s, Quest3Facts(), null, null, nvidiaRtx: false);
            Assert.Contains("FSR 4 Quality draws about 1664 x 1792, scaled up to 2496 x 2688", eachEye);
        }

        [Fact]
        public void WhatRunsChecksFidelityFxDllsInLayerFolder()
        {
            var temp = Path.Combine(Path.GetTempPath(), "evr-fsr-test-" + Path.GetRandomFileName());
            Directory.CreateDirectory(temp);
            try
            {
                var s = new LauncherSettings
                {
                    AntiAliasing = AntiAliasingMode.Fsr,
                    FsrQuality = FsrQuality.NativeAa,
                    FsrModel = FsrModel.Fsr4,
                    FsrSharpness = FsrSharpness.Off,
                };
                Assert.Contains("missing", FsrSettings.WhatRuns(s, temp));
                File.WriteAllBytes(Path.Combine(temp, FsrSettings.LoaderFileName), new byte[4]);
                File.WriteAllBytes(Path.Combine(temp, FsrSettings.UpscalerFileName), new byte[4]);
                Assert.Contains("FSR 4, Native AA (x1.0), sharpening off", FsrSettings.WhatRuns(s, temp));
            }
            finally
            {
                Directory.Delete(temp, recursive: true);
            }
        }
    }
}
