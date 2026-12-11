using System.Collections.Generic;
using System.Text;

namespace EternalVR.Launcher.Core.Settings
{
    /// <summary>
    /// Fresher head turn (Advanced tab, View group; docs/rig-findings/late-latch.md): the head is located again when
    /// the game starts drawing each frame, and the frame's view and the pose sent with it take that head's turn (the
    /// layer's <c>ETERNALVR_LATE_LATCH=1</c>). Experimental: off by default until it has been looked at in a headset.
    /// Mono, or stereo with the standard renderer drawing both eyes each game frame: not with Parallel Eye Rendering
    /// or Alternate eyes (on or auto), where the layer leaves it off. launcher.ini: <c>late_latch = 0|1</c>.
    /// </summary>
    public sealed partial class LauncherSettings
    {
        /// <summary>The frame's view turned to the head located when it starts drawing; off by default.</summary>
        public bool LateLatch { get; set; } = false;

        /// <summary>Whether the layer is asked for it: the box ticked, in mono, or in stereo with neither Parallel Eye
        /// Rendering running (<see cref="ParallelEyesOn"/> on this game build, <paramref name="parallelEyesGame"/>) nor
        /// Alternate eyes (on or auto): the settings the window does not grey it out for (SettingRules).</summary>
        public static bool LateLatchOn(LauncherSettings s, bool parallelEyesGame) =>
            s.LateLatch && (s.Mode != VrMode.Stereo
                || (!s.ParallelEyesOn(parallelEyesGame) && s.AlternateEyes == AlternateEyesMode.Off));

        private void ReadLateLatch(IDictionary<string, string> map)
        {
            if (map.TryGetValue("late_latch", out var v)) LateLatch = On(v);
        }

        private void WriteLateLatch(StringBuilder sb) => sb.AppendLine("late_latch = " + (LateLatch ? "1" : "0"));
    }
}
