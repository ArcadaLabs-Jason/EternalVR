using System;
using System.Drawing;
using System.Windows.Forms;
using EternalVR.Launcher.Core.Settings;

namespace EternalVR.Launcher
{
    /// <summary>
    /// The Play tab's native AMD FSR 4 group: quality, upscaler version (Auto, FSR 4, FSR 3.1.6),
    /// optional RCAS sharpening, and what will run in the headset.
    /// </summary>
    public sealed partial class MainForm
    {
        private readonly ComboBox fsrQuality = Choices(Setting.FsrQuality);
        private readonly ComboBox fsrModel = Choices(Setting.FsrModel);
        private readonly ComboBox fsrSharpness = Choices(Setting.FsrSharpness);
        private readonly Label fsrRuns = new Label { AutoSize = true, MaximumSize = new Size(220, 0), Margin = new Padding(3, 4, 3, 4) };

        private GroupBox FsrGroup() =>
            Group("FSR 4",
                Row(Setting.FsrQuality, fsrQuality,
                    s => fsrQuality.SelectedIndex = Math.Max(0, (int)s.FsrQuality),
                    s => s.FsrQuality = (FsrQuality)Math.Max(0, fsrQuality.SelectedIndex)),
                Row(Setting.FsrModel, fsrModel,
                    s => fsrModel.SelectedIndex = Math.Max(0, (int)s.FsrModel),
                    s => s.FsrModel = (FsrModel)Math.Max(0, fsrModel.SelectedIndex)),
                Row(Setting.FsrSharpness, fsrSharpness,
                    s => fsrSharpness.SelectedIndex = Math.Max(0, (int)s.FsrSharpness),
                    s => s.FsrSharpness = (FsrSharpness)Math.Max(0, fsrSharpness.SelectedIndex)),
                Row(Setting.FsrInHeadset, fsrRuns, s => { }, s => { }, fit: w => WrapIn(fsrRuns, w)));

        /// <summary>Updates the "In the headset" status line and color for native FSR 4.</summary>
        private void ShowFsr()
        {
            var layerDir = ctx.LayerDir;
            bool present = FsrSettings.AreDllsPresent(layerDir);
            fsrRuns.Text = FsrSettings.WhatRuns(ctx.Settings, layerDir);
            fsrRuns.ForeColor = present ? GoodText : WarningText;
            var tip = SettingTexts.For(Setting.FsrInHeadset).Tooltip;
            ownTips[fsrRuns] = Wrap(tip);
            tips.SetToolTip(fsrRuns, ownTips[fsrRuns]);
        }
    }
}
