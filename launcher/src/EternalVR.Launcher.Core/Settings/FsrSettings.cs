using System;
using System.IO;

namespace EternalVR.Launcher.Core.Settings
{
    /// <summary>AMD FidelityFX Super Resolution quality modes, in window order (largest render scale first).</summary>
    public enum FsrQuality { NativeAa, Quality, Balanced, Performance, UltraPerformance }

    /// <summary>FidelityFX upscaler versions exposed through the official FidelityFX SDK 2.4.0 loader API.</summary>
    public enum FsrModel { Auto, Fsr4, Fsr3 }

    /// <summary>Optional FidelityFX RCAS sharpening pass strength.</summary>
    public enum FsrSharpness { Off, Low, Medium, High }

    /// <summary>
    /// Native AMD FSR 4 (FidelityFX SDK 2.4.0) helpers, choice labels, resolution scaling factors, and layer environment
    /// variable values (<c>ETERNALVR_FSR*</c>).
    /// </summary>
    public static class FsrSettings
    {
        public const string LoaderFileName = "amd_fidelityfx_loader_vk.dll";
        public const string UpscalerFileName = "amd_fidelityfx_upscaler_vk.dll";

        public static readonly string[] QualityNames =
        {
            "Native AA (x1.0)",
            "Quality (x1.5)",
            "Balanced (x1.7)",
            "Performance (x2.0)",
            "Ultra Performance (x3.0)",
        };

        public static readonly double[] QualityFactors = { 1.0, 2.0 / 3.0, 1.0 / 1.7, 0.5, 1.0 / 3.0 };

        public static readonly string[] ModelNames =
        {
            "Automatic (GPU default)",
            "FSR 4",
            "FSR 3.1.6",
        };

        public static readonly string[] SharpnessNames = { "Off", "Low (0.3)", "Medium (0.6)", "High (0.9)" };

        private static readonly string[] QualityIni = { "native_aa", "quality", "balanced", "performance", "ultra_performance" };
        private static readonly string[] QualityDlssEnv = { "dlaa", "quality", "balanced", "performance", "ultra_performance" };
        private static readonly string[] ModelEnv = { "auto", "fsr4", "fsr3" };
        private static readonly string[] SharpnessIni = { "off", "low", "medium", "high" };
        private static readonly string[] SharpnessEnv = { null, "0.3", "0.6", "0.9" };

        private static int Clamp(int index, int count) => Math.Max(0, Math.Min(count - 1, index));

        public static string QualityIniName(FsrQuality q) => QualityIni[Clamp((int)q, QualityIni.Length)];

        public static string QualityDlssEnvName(FsrQuality q) => QualityDlssEnv[Clamp((int)q, QualityDlssEnv.Length)];

        public static double InputShare(FsrQuality q) => QualityFactors[Clamp((int)q, QualityFactors.Length)];

        public static string ModelEnvName(FsrModel m) => ModelEnv[Clamp((int)m, ModelEnv.Length)];

        public static string SharpnessIniName(FsrSharpness s) => SharpnessIni[Clamp((int)s, SharpnessIni.Length)];

        public static string SharpnessEnvValue(FsrSharpness s) => SharpnessEnv[Clamp((int)s, SharpnessEnv.Length)];

        /// <summary>True when both native FidelityFX Vulkan DLLs exist in <paramref name="layerDir"/>.</summary>
        public static bool AreDllsPresent(string layerDir)
        {
            if (string.IsNullOrWhiteSpace(layerDir)) return false;
            return File.Exists(Path.Combine(layerDir, LoaderFileName))
                && File.Exists(Path.Combine(layerDir, UpscalerFileName));
        }

        /// <summary>The Play tab's "In the headset" line for the FSR 4 group.</summary>
        public static string WhatRuns(LauncherSettings s, string layerDir)
        {
            if (s == null) return string.Empty;
            if (!AreDllsPresent(layerDir))
                return $"FidelityFX DLLs missing from {layerDir ?? "layer folder"} (TAA runs instead)";
            var model = ModelNames[Clamp((int)s.FsrModel, ModelNames.Length)];
            var quality = QualityNames[Clamp((int)s.FsrQuality, QualityNames.Length)];
            var sharp = s.FsrSharpness == FsrSharpness.Off
                ? "sharpening off"
                : "RCAS " + SharpnessIniName(s.FsrSharpness);
            return $"{model}, {quality}, {sharp}";
        }
    }
}
