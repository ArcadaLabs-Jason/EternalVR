using System;
using System.Collections.Generic;

namespace EternalVR.Launcher.Core.Settings
{
    /// <summary>Every setting the launcher window shows (Play and Advanced tabs), in window order.</summary>
    public enum Setting
    {
        // Play: headset (what the launcher found; nothing to set)
        Headset, NativePanel, HeadsetAsks, Refresh,
        // Play: comfort
        Turning, TurnSpeed, SnapAngle, Vignette, GloryKills, PickupCamera, WalkInRoom, HeadFade, RecenterHold, SkipCutscenes,
        // Play: body
        PlayPosition, EyeHeight,
        // Play: gestures
        RollWrist, SwingGesture, HandsJump, PunchSpeed,
        // Play: controls
        AimWith, RevenantAimWith, MeleeAimWith, EquipmentAimWith, WeaponHand, Arms, WeaponHandAngle, OffHandAngle, MoveToward, XButton, DossierMapSticks, WeaponWheel, ThumbRestWheel, ThumbRestPicks, WeaponDirections, ThumbRestFaceTouch, ThumbRestSlowdown, HoldTime, AimSteadiness, AimDot, AimDotSize, GameCrosshair, Vibration, Bhaptics, ButtonLayout,
        // Play: picture
        Resolution, EachEye, AntiAliasing, Sharpening, ScreenReflections, EdgeMargin, Foveation, FramePacing, LateWait, DepthLayer, TextureStreaming, ParallelEyes, CpuSaver,
        // Play: DLSS
        DlssQuality, DlssVersion, DlssPreset, DlssInHeadset,
        // Play: FSR
        FsrQuality, FsrModel, FsrSharpness, FsrInHeadset,
        // Advanced
        VrMode, AlternateEyes, SharedSun, LateLatch, WorldSize, EyeDistance, DesktopWindow, DesktopMonitor, DesktopSize, DesktopCrop, CutsceneView, CutsceneShape, CutsceneArms, Cutscene3D,
        HudDistance, HudSize, HudHeight, HudFront, HudWrist, HudWeapon,
        MotionControllers, ShotsFrom, MenuLaser, TwoHandAim, GameFolder, Runtime, AdapterSteer, PerformanceLog, PerformanceOverlay, ExtraArguments, TestBuilds,
    }

    /// <summary>
    /// Which settings apply with the others as they are. A setting that does not apply is greyed out in the window with the
    /// reason as its tooltip; its value is kept (and still written for the layer, which ignores it).
    /// </summary>
    public static class SettingRules
    {
        public const string NeedsControllers = "Needs motion controllers (Advanced tab).";
        public const string NotWithWristHud = "Not with the HUD on your wrist on: there is one hand HUD at a time.";
        public const string NeedsStereo = "Only in stereo (VR mode on the Advanced tab).";
        public const string NeedsHandAim = "Only when the weapon hand aims (Aim with).";
        public const string NeedsAimDot = "Only with the aim dot on.";
        public const string NeedsHeadOrHandAim = "Only when the weapon hand or the head aims (Aim with).";
        public const string NeedsSmoothTurn = "Only with smooth turning.";
        public const string NeedsSnapTurn = "Only with snap turning.";
        public const string NeedsThumbRest = "Only with the thumb-rest wheel on.";
        public const string NeedsWheelPick = "Only when the weapon wheel picks.";
        public const string NeedsDirectionPick = "Only with Weapon by direction (Thumb-rest picks).";
        public const string NotSitting = "Not while sitting: your body stays put (Play position).";
        public const string NeedsRenderSize =
            "Only when the game renders at the headset's size (render_size in launcher.ini): otherwise the window is the eye image.";
        public const string NeedsCinema = "Only with cutscenes on a flat screen (Cutscene view).";
        public const string NeedsImmersive = "Only with cutscenes around you (Cutscene view).";
        public const string NeedsShownArms = "Not with Show arms on Hidden (Play tab): the arms are hidden in cutscenes too.";
        public const string NotWithAlternateEyes = "Not with Alternate eyes (Advanced tab): the two eyes must come from the same game frame.";
        public const string NeedsDlss = "Only with DLSS (Anti-aliasing).";
        public const string NeedsFsr = "Only with FSR 4 (Anti-aliasing).";
        public const string NotWithAntiAliasingOff = "Not with Anti-aliasing Off: screen-space reflections are off then.";
        public const string NotWithParallelEyes = "Not with Parallel Eye Rendering (Play tab).";
        public const string NeedsParallelEyesBuild = "Not on this game version yet.";
        public const string NeedsNewerDlss = "Only with a newer DLSS than the game's (Version).";
        public const string NeedsMatchedPacing = "Only with Frame pacing Matched to the headset.";
        public const string NotWithAutoEyes =
            "Not with Alternate eyes on Auto (Advanced tab): Auto decides by how fast the game runs, which this holds to the headset's rate.";

        /// <summary>
        /// Null when <paramref name="setting"/> applies, else why not (one sentence). <paramref name="parallelEyesGame"/>: the
        /// game is the build Parallel Eye Rendering runs on (<see cref="Game.BuildCheck.RunsParallelEyes"/>; true until the
        /// launcher has checked it).
        /// </summary>
        public static string WhyNot(Setting setting, LauncherSettings s, bool parallelEyesGame = true)
        {
            bool stereo = s.Mode == VrMode.Stereo;
            bool parallel = s.ParallelEyesOn(parallelEyesGame);
            bool handAim = s.Controllers && s.Aim == AimMode.Hand;
            switch (setting)
            {
                // With the controllers off (a gamepad, keyboard and mouse) the layer reads the game's own pad and view for
                // these, never changing the game's input (docs/VR_CONTROLLERS.md "Gamepad mode").
                case Setting.Vignette:
                case Setting.GloryKills:
                case Setting.PickupCamera:
                case Setting.RecenterHold:
                case Setting.Bhaptics:
                    return null;
                case Setting.Turning:
                case Setting.WeaponHand:
                case Setting.WeaponHandAngle:
                case Setting.OffHandAngle:
                case Setting.Arms:
                case Setting.MoveToward:
                case Setting.XButton:
                case Setting.DossierMapSticks:
                case Setting.WeaponWheel:
                case Setting.ThumbRestWheel:
                case Setting.RollWrist:
                case Setting.SwingGesture:
                case Setting.HandsJump:
                case Setting.PunchSpeed:
                case Setting.HoldTime:
                case Setting.Vibration:
                case Setting.ButtonLayout:
                    return s.Controllers ? null : NeedsControllers;
                case Setting.TurnSpeed:
                    return !s.Controllers ? NeedsControllers : s.Turn == TurnMode.Smooth ? null : NeedsSmoothTurn;
                case Setting.SnapAngle:
                    return !s.Controllers ? NeedsControllers : s.Turn == TurnMode.Snap ? null : NeedsSnapTurn;
                case Setting.ThumbRestPicks:
                case Setting.ThumbRestFaceTouch:
                case Setting.ThumbRestSlowdown:
                    if (!s.Controllers) return NeedsControllers;
                    if (s.ThumbRest == ThumbRestMode.Off) return NeedsThumbRest;
                    return setting == Setting.ThumbRestSlowdown && s.ThumbRestPicks == ThumbRestPick.Directions ? NeedsWheelPick : null;
                case Setting.WeaponDirections:
                    if (!s.Controllers) return NeedsControllers;
                    if (s.ThumbRest == ThumbRestMode.Off) return NeedsThumbRest;
                    return s.ThumbRestPicks == ThumbRestPick.Directions ? null : NeedsDirectionPick;
                case Setting.WalkInRoom:
                    // Body follow needs no controllers: with them off it writes only its own move (usercmd_hook_use.hpp).
                    return s.Posture == PostureMode.Seated ? NotSitting : null;
                case Setting.RevenantAimWith:
                    // Without the controllers, or with the mouse, there is nothing to choose between.
                    return !s.Controllers ? NeedsControllers : s.Aim == AimMode.View ? NeedsHeadOrHandAim : null;
                case Setting.AimSteadiness:
                case Setting.ShotsFrom:
                case Setting.MeleeAimWith:
                case Setting.EquipmentAimWith:
                    return !s.Controllers ? NeedsControllers : handAim ? null : NeedsHandAim;
                case Setting.AimDot:
                case Setting.AimDotSize:
                    if (!s.Controllers) return NeedsControllers;
                    if (!handAim) return NeedsHandAim;
                    return setting == Setting.AimDotSize && !s.AimDot ? NeedsAimDot : null;
                case Setting.GameCrosshair:
                    return s.GameCrosshairWhyNot();
                case Setting.TwoHandAim:
                    return s.TwoHandWhyNot();
                case Setting.MenuLaser:
                case Setting.HudWrist:
                    return s.Controllers ? null : NeedsControllers;
                case Setting.HudWeapon:
                    return !s.Controllers ? NeedsControllers : s.HudWrist ? NotWithWristHud : null;
                case Setting.Resolution:
                case Setting.EachEye:
                    // Mono renders its one image at one eye's size by the same rule (docs/VR_HEAD_TRACKED.md "Render size").
                    return null;
                case Setting.AntiAliasing:
                case Setting.Sharpening:
                case Setting.TextureStreaming:
                case Setting.CpuSaver:
                case Setting.DesktopWindow:
                case Setting.EdgeMargin:
                    return stereo ? null : NeedsStereo;
                case Setting.DesktopMonitor:
                case Setting.DesktopSize:
                case Setting.DesktopCrop:
                    // The desktop mirror of either mode's render size.
                    return LauncherSettings.NormaliseRenderSize(s.RenderSize) == LauncherSettings.RenderSizeOff ? NeedsRenderSize : null;
                case Setting.DlssQuality:
                case Setting.DlssVersion:
                case Setting.DlssPreset:
                case Setting.DlssInHeadset:
                    if (!stereo) return NeedsStereo;
                    if (s.AntiAliasing != AntiAliasingMode.Dlss) return NeedsDlss;
                    return setting == Setting.DlssPreset && s.DlssDll == DlssDllChoice.Game ? NeedsNewerDlss : null;
                case Setting.FsrQuality:
                case Setting.FsrModel:
                case Setting.FsrSharpness:
                case Setting.FsrInHeadset:
                    if (!stereo) return NeedsStereo;
                    return s.AntiAliasing == AntiAliasingMode.Fsr ? null : NeedsFsr;
                case Setting.ScreenReflections:
                    // Without per-eye TAA the game turns them off itself (r_TAASafeMode 1).
                    if (!stereo) return NeedsStereo;
                    return s.AntiAliasing == AntiAliasingMode.Off ? NotWithAntiAliasingOff : null;
                case Setting.Foveation:
                    // Its passes take their eye from the standard renderer's eye tags; the layer turns it off with
                    // Parallel Eye Rendering (docs/VR_STEREO.md).
                    if (!stereo) return NeedsStereo;
                    return parallel ? NotWithParallelEyes : null;
                case Setting.ParallelEyes:
                    // The layer runs it on one Steam build only (Game Pass, another Steam build: the standard renderer).
                    // With DLSS each view runs its own DLSS feature (src/vkcore/view_dlss.hpp).
                    if (!stereo) return NeedsStereo;
                    return parallelEyesGame ? null : NeedsParallelEyesBuild;
                case Setting.AlternateEyes:
                    // Alternate eyes is a mode of the standard renderer; the layer ignores it with Parallel Eye Rendering.
                    if (!stereo) return NeedsStereo;
                    return parallel ? NotWithParallelEyes : null;
                case Setting.FramePacing:
                    if (!stereo) return NeedsStereo;
                    return s.AlternateEyes == AlternateEyesMode.Auto && !parallel ? NotWithAutoEyes : null;
                case Setting.LateWait:
                    // The layer waits only while it holds the game to the headset (src/vkcore/frame_pacing.cpp); measured
                    // with the standard renderer's eye pairs, both eyes each game frame (docs/rig-findings/frame-tails.md).
                    if (!stereo) return NeedsStereo;
                    if (parallel) return NotWithParallelEyes;
                    if (s.AlternateEyes != AlternateEyesMode.Off) return NotWithAlternateEyes;
                    return s.Pacing == FramePacing.Headset ? null : NeedsMatchedPacing;
                case Setting.SharedSun:
                    // Route S's eye pairs only (src/vkcore/shared_sun_hooks.hpp): the layer installs it neither with
                    // Parallel Eye Rendering, whose shadow-cache hooks patch the same code, nor with Alternate eyes.
                    if (!stereo) return NeedsStereo;
                    if (parallel) return NotWithParallelEyes;
                    return s.AlternateEyes == AlternateEyesMode.Off ? null : NotWithAlternateEyes;
                case Setting.LateLatch:
                    // Head-tracked mono, or the standard renderer's eye pairs with both eyes each game frame
                    // (src/vkcore/presenter_late.cpp): the layer leaves Parallel Eye Rendering and Alternate eyes alone.
                    if (!stereo) return null;
                    if (parallel) return NotWithParallelEyes;
                    return s.AlternateEyes == AlternateEyesMode.Off ? null : NotWithAlternateEyes;
                case Setting.DepthLayer:
                    // Each eye's depth goes with the standard renderer's eye pairs only (src/vkcore/presenter_depth.hpp);
                    // Alternate eyes' images (on or auto) pair eyes of different presents and carry none.
                    if (!stereo) return NeedsStereo;
                    if (parallel) return NotWithParallelEyes;
                    return s.AlternateEyes == AlternateEyesMode.Off ? null : NotWithAlternateEyes;
                case Setting.CutsceneShape:
                    if (!stereo) return NeedsStereo;
                    return s.Cutscenes == CutsceneView.Cinema ? null : NeedsCinema;
                case Setting.Cutscene3D:
                    // Two renders of the cutscene camera, shown as a pair on the flat screen (Route S only).
                    if (!stereo) return NeedsStereo;
                    if (s.Cutscenes != CutsceneView.Cinema) return NeedsCinema;
                    if (parallel) return NotWithParallelEyes;
                    return s.AlternateEyes == AlternateEyesMode.Off ? null : NotWithAlternateEyes;
                case Setting.CutsceneArms:
                    if (!s.Controllers) return NeedsControllers;
                    if (s.Cutscenes != CutsceneView.Immersive) return NeedsImmersive;
                    return s.Arms == ArmsView.Hidden ? NeedsShownArms : null;
                default:
                    return null;
            }
        }

        /// <summary>Every setting that does not apply, with the reason (<see cref="WhyNot"/>).</summary>
        public static IReadOnlyDictionary<Setting, string> Inapplicable(LauncherSettings s, bool parallelEyesGame = true)
        {
            var map = new Dictionary<Setting, string>();
            foreach (Setting setting in Enum.GetValues(typeof(Setting)))
            {
                var why = WhyNot(setting, s, parallelEyesGame);
                if (why != null) map[setting] = why;
            }
            return map;
        }
    }

    /// <summary>"Aim steadiness": named steps of the hand-aim smoothing (0 off to 1 the strongest).</summary>
    public static class AimSteadiness
    {
        public static readonly string[] Names = { "Off", "Low", "Medium", "High", "Very high", "Maximum" };
        public static readonly double[] Values = { 0.0, 0.15, 0.3, 0.5, 0.75, 1.0 };

        /// <summary>The step of <paramref name="smoothing"/>, or -1 for a value that is none of them (set in the file by hand).</summary>
        public static int IndexOf(double smoothing)
        {
            for (int i = 0; i < Values.Length; i++)
                if (Math.Abs(Values[i] - smoothing) < 0.005) return i;
            return -1;
        }
    }

    /// <summary>"Punch speed": named steps of how fast a hand must move to punch, metres per second.</summary>
    public static class PunchSpeed
    {
        public static readonly string[] Names = { "Light", "Medium", "Hard (default)", "Very hard" };
        public static readonly double[] Values = { 1.6, 2.2, 2.8, 3.4 };

        /// <summary>The step of <paramref name="speed"/>, or -1 for a value that is none of them (set in the file by hand).</summary>
        public static int IndexOf(double speed)
        {
            for (int i = 0; i < Values.Length; i++)
                if (Math.Abs(Values[i] - speed) < 0.005) return i;
            return -1;
        }
    }

    /// <summary>"Hold time": named steps of how long a button is held before its hold action starts, seconds.</summary>
    public static class HoldTime
    {
        public static readonly string[] Names = { "Short", "Medium (default)", "Long", "Very long" };
        public static readonly double[] Values = { 0.15, 0.25, 0.4, 0.6 };

        /// <summary>The step of <paramref name="seconds"/>, or -1 for a value that is none of them (set in the file by hand).</summary>
        public static int IndexOf(double seconds)
        {
            for (int i = 0; i < Values.Length; i++)
                if (Math.Abs(Values[i] - seconds) < 0.005) return i;
            return -1;
        }
    }

    /// <summary>"Vibration": named steps of the controllers' vibration strength (0 off to 1 the strongest).</summary>
    public static class Vibration
    {
        public static readonly string[] Names = { "Off", "Light", "Medium", "Strong" };
        public static readonly double[] Values = { 0.0, 0.35, 0.6, 1.0 };

        /// <summary>The step of <paramref name="strength"/>, or -1 for a value that is none of them (set in the file by hand).</summary>
        public static int IndexOf(double strength)
        {
            for (int i = 0; i < Values.Length; i++)
                if (Math.Abs(Values[i] - strength) < 0.005) return i;
            return -1;
        }
    }
}
