using System.Collections.Generic;

namespace EternalVR.Launcher.Core.Settings
{
    /// <summary>The window's words for every setting: its label, its tooltip and, for a list, its choices (in enum order).</summary>
    public static class SettingTexts
    {
        public sealed class Text
        {
            public Text(string label, string tooltip, params string[] choices)
            {
                Label = label;
                Tooltip = tooltip;
                Choices = choices;
            }

            public string Label { get; }
            public string Tooltip { get; }
            public IReadOnlyList<string> Choices { get; }
        }

        private static readonly Dictionary<Setting, Text> Texts = new Dictionary<Setting, Text>
        {
            [Setting.Headset] = new Text("Headset",
                "Your headset and how the game reaches it (the OpenXR runtime). Read when the launcher opens, if its runtime "
                + "is already running, and at every Launch VR; on SteamVR the model is the one SteamVR last saw."),
            [Setting.NativePanel] = new Text("Native panel",
                "Your headset's own screen per eye, from the launcher's list of headsets: no runtime tells it."),
            [Setting.HeadsetAsks] = new Text("Asks for",
                "The size the runtime asks the game to render each eye at. It follows the runtime's quality setting, not the panel."),
            [Setting.Refresh] = new Text("Frame rate",
                "Your last session, from the mod's log: the new frames a second the game drew (or that it kept up), then your "
                + "headset's refresh rate: steady, held to a half or a third of it for part of play (the runtime's smoothing or "
                + "throttling), or changing. The headset's own counter can show its full rate while the game draws fewer: the mod "
                + "shows the game's last frame again, turned with your head, until a new one is ready."),
            [Setting.Turning] = new Text("Turning",
                "How the right stick turns you. Smooth turns continuously; snap jumps by a fixed angle, which many people find "
                + "more comfortable; off leaves turning to your body.",
                "Smooth", "Snap", "Off"),
            [Setting.TurnSpeed] = new Text("Turn speed",
                "How fast smooth turning turns with the stick pushed all the way, in degrees per second."),
            [Setting.SnapAngle] = new Text("Snap angle",
                "How far one flick of the stick turns you with snap turning, in degrees."),
            [Setting.Vignette] = new Text("Vignette",
                "Darkens the edges of your view while the stick moves or turns you, during a dash or a glory kill, and "
                + "while the game moves you itself (a jump pad's launch, a ride on a tram or a lift), leaving the middle "
                + "clear. Less motion at the edges of your eyes helps if motion you don't make with your body makes you "
                + "feel sick. Strong narrows the view more than light. Moving your head never shows it.",
                "Off", "Light", "Strong"),
            [Setting.GloryKills] = new Text("Glory kills",
                "How a glory kill is shown. Follow the camera: your view goes with the game's camera through the kill "
                + "and turns with your head from there. Steady view: you watch the kill up close from where you stood, "
                + "and the view never moves or turns on its own, only with your head; a short blink takes you to where the "
                + "kill left you, facing the same way. Flat screen: the kill plays on a flat screen in front of you, like a "
                + "cutscene (in 3D with Stereoscopic cutscenes). Fade out: the view goes dark for the kill and comes back "
                + "when it ends.",
                "Follow the camera (intense)", "Steady view", "Flat screen", "Fade out"),
            [Setting.PickupCamera] = new Text("Pickup animations",
                "How the view moves while you pick up a Praetor token, a Sentinel Crystal, a rune and the like. Still view: "
                + "the view stays with your head and only turns with the game's camera when that swings far to the side; "
                + "the hands play the animation in front of you. Camera moves: the view also tilts and turns the way the "
                + "game's camera does during the animation, on top of your head, then eases back. New, not yet tried in "
                + "a headset.",
                "Still view", "Camera moves (intense)"),
            [Setting.WalkInRoom] = new Text("Room-scale",
                "Walking around your room moves the Slayer with you. Off: you can still lean and peek about 60 cm from where "
                + "you recentered; past that the view fades until you step back or recenter."),
            [Setting.HeadFade] = new Text("Fade in walls",
                "The view fades to black when your head goes into a wall or too far from your body, so you cannot see "
                + "through the level. If you are stuck in the dark for a moment, the game moves you back onto your body."),
            [Setting.RecenterHold] = new Text("Recenter hold",
                "Hold both sticks pressed for 2 seconds to turn the game to where you face and reset your height; it also "
                + "checks again whether you sit or stand. A single stick click still melees at once. The headset's own "
                + "recenter works too, but keeps sitting or standing as it was."),
            [Setting.SkipCutscenes] = new Text("Skip cutscenes",
                "Skips the game's cutscenes automatically. The first part of the very first cinematic cannot be skipped: "
                + "the game makes you watch it. Off (the default), the cutscenes play, and holding dash (B on the weapon "
                + "hand) skips the one playing."),
            [Setting.PlayPosition] = new Text("Play position",
                "Whether you play sitting or standing. Detect decides from your height when the game starts.",
                "Detect", "Sitting", "Standing"),
            [Setting.EyeHeight] = new Text("Eye height",
                "The game's: your eyes at the Slayer's height, however tall you are. Your real height: your own eye height "
                + "above the floor (needs a headset that knows where the floor is).",
                "The game's (Slayer)", "Your real height"),
            [Setting.RollWrist] = new Text("Roll wrist",
                "Turn your weapon hand over and back quickly, rolling your wrist, to switch the weapon mod, like the button. "
                + "Aiming fast does not count: only the roll of the controller does. Turning back is part of the same roll. "
                + "On by default; off keeps the mod on its button alone."),
            [Setting.HandsJump] = new Text("Jump with both hands",
                "Throw both hands up above your head, fast, to jump, like in DOOM VFR. The jump button still works. "
                + "Sitting, the hands have to go higher. Off by default: two-handed moves can set it off by accident."),
            [Setting.SwingGesture] = new Text("Overhead swing",
                "Swing the Crucible (the Sentinel Hammer in The Ancient Gods Part Two) with your weapon hand: raise it above "
                + "your head, then bring it down hard. It does what the Crucible button does. Both hands up does nothing. "
                + "Off by default. Experimental: not yet tried in a headset."),
            [Setting.AimWith] = new Text("Aim with",
                "What aims your weapon: your weapon hand (motion controllers), your head, or the mouse as in the flat game.",
                "Weapon hand", "Head", "Mouse"),
            [Setting.RevenantAimWith] = new Text("Revenant aim with",
                "What aims the Revenant's cannons. Only applies while you pilot the Revenant in Cultist Base. Same as Aim with "
                + "follows that setting. Weapon hand: the cannons and the demon's hands follow your controller. Head: they follow "
                + "where you look, which keeps them out of the way when you walk around or turn in your room.",
                "Same as Aim with", "Weapon hand", "Head"),
            [Setting.MeleeAimWith] = new Text("Melee aim with",
                "What aims melee, Blood Punch, glory kills and use. Same as Aim with: your weapon hand. Head: where you look. "
                + "Off hand: where your other hand points.",
                "Same as Aim with", "Head", "Off hand"),
            [Setting.EquipmentAimWith] = new Text("Equipment aim with",
                "What aims the equipment launcher (grenades) and the Flame Belch, which sit on the Slayer's left shoulder. "
                + "Same as Aim with: your weapon hand. Head: where you look. Off hand: where your other hand points.",
                "Same as Aim with", "Head", "Off hand"),
            [Setting.WeaponHand] = new Text("Weapon hand",
                "The hand that holds the gun. Left swaps the buttons between the hands; the second left option also swaps the sticks.",
                "Right", "Left (buttons swapped)", "Left (buttons and sticks)"),
            [Setting.WeaponHandAngle] = new Text("Weapon hand angle",
                "Tilts the gun and the glove on your weapon hand's controller, in degrees, like a controller offset in "
                + "SteamVR, on top of the mod's own fit for your controller. Below 0 tips the front down, for a gun that "
                + "points higher than your hand. Valve Index controllers already get their own fit (from a player's setup), "
                + "so start at 0 there, with any SteamVR controller offsets for the game set back to 0. The angles the last "
                + "version suggested for Index controllers were set back to 0 once, when this version first started."),
            [Setting.OffHandAngle] = new Text("Off hand angle",
                "Tilts the glove on your other hand's controller, and what that hand points with, in degrees, on top of "
                + "the mod's own fit for your controller. Below 0 tips the front down. With Valve Index controllers start "
                + "at 0."),
            [Setting.Arms] = new Text("Show arms",
                "Shown: the Slayer's arms as the game draws them. Hidden: no arms, the weapon alone; useful with the weapon in "
                + "the left hand, where the game still draws its right arm reaching across to the gun. Hands only: the gloves "
                + "alone, each on your hand, with the arms behind them folded away. It needs the weapon hand to aim (Aim with), "
                + "and while the game animates the arms itself (a melee, a glory kill) they show whole for that moment.",
                "Shown", "Hidden", "Hands only"),
            [Setting.MoveToward] = new Text("Move toward",
                "What pushing the move stick forward moves you toward: where you look, where your left hand points, or "
                + "where your right hand points, with either Weapon hand.",
                "Where you look", "Where your left hand points", "Where your right hand points"),
            [Setting.XButton] = new Text("X button",
                "Which press of the X button opens the Dossier; the other one switches equipment. Hold means a quarter of "
                + "a second or more.",
                "Hold for Dossier (default)", "Tap for Dossier"),
            [Setting.DossierMapSticks] = new Text("Dossier map sticks",
                "Which stick moves the Dossier's map. On the map one stick pans it and the other zooms (up and down) and "
                + "turns it (left and right). By default your weapon hand's stick pans; choose the other hand to swap them.",
                "Weapon hand pans (default)", "Other hand pans"),
            [Setting.WeaponWheel] = new Text("Weapon wheel",
                "How you pick a weapon on the weapon wheel. Stick: hold the wheel open and push the stick toward a weapon. "
                + "Point with your hand: hold the wheel open with its stick or button, then turn your weapon hand toward "
                + "a weapon (a small turn of the wrist is enough) and let go to pick it.",
                "Stick (default)", "Point with your hand"),
            [Setting.ThumbRestWheel] = new Text("Thumb-rest wheel",
                "Rest a thumb on its thumb rest and the other stick picks weapons. Touch, then push: rest the thumb for a "
                + "moment (a quarter of a second), then push within half a second. If you flick the moment you touch, use While touched. While touched: for as long as either thumb rests, the other stick picks weapons and does not "
                + "move or turn, so a thumb left on the turn hand's rest stops you walking. Turn stick picks: for playing "
                + "standing, the turn stick always picks; rest the other thumb to turn with it. Needs a thumb-rest sensor "
                + "(Quest and Rift controllers).",
                "Touch, then push", "While touched", "Turn stick picks (standing)", "Off (default)"),
            [Setting.ThumbRestPicks] = new Text("Thumb-rest picks",
                "Weapon wheel: the game's wheel opens and the stick points at a weapon; letting go picks it. Weapon by "
                + "direction: push toward a weapon where the game's wheel shows it and let go; the wheel stays "
                + "closed.",
                "Weapon wheel (default)", "Weapon by direction"),
            [Setting.WeaponDirections] = new Text("Weapon directions",
                "Which weapon each stick direction picks under Weapon by direction. By default each direction picks the "
                + "weapon the game's wheel shows there. A direction set to None picks nothing of its own: its part of the "
                + "circle goes to its nearest neighbours, so four weapons on up, right, down and left get a quarter each."),
            [Setting.ThumbRestFaceTouch] = new Text("Face buttons as thumb rest",
                "On controllers without a thumb rest (Index, Pico 4), a thumb resting on the A/B or X/Y buttons counts as "
                + "one. Off by default: thumbs also brush them on the way to a press."),
            [Setting.ThumbRestSlowdown] = new Text("Slow time on the thumb-rest wheel",
                "Time slows while the game's weapon wheel is open. Unticked, the thumb-rest wheel still works but keeps "
                + "full speed; the wheel held open with the stick always slows time."),
            [Setting.AimSteadiness] = new Text("Aim steadiness",
                "Steadies the gun, the aim dot and the menu pointer against the small shake of a held hand. Higher is "
                + "steadier but they follow your hand a little later.",
                AimSteadiness.Names),
            [Setting.AimDot] = new Text("Aim dot",
                "A dot where your weapon hand aims, in place of the game's crosshair."),
            [Setting.PunchSpeed] = new Text("Punch speed",
                "How fast your hand must move toward where you look to punch. Light needs the slowest punch.",
                PunchSpeed.Names),
            [Setting.HoldTime] = new Text("Hold time",
                "How long you hold a button before its hold action starts, such as the weapon wheel. A shorter press is a tap.",
                HoldTime.Names),
            [Setting.Vibration] = new Text("Vibration",
                "How strongly the controllers vibrate. They pulse when you fire, punch, point at and click menus, and when the "
                + "game rumbles. Off turns vibration off.",
                Vibration.Names),
            [Setting.Bhaptics] = new Text("bHaptics (experimental)",
                "For bHaptics vests and arm sleeves. Start the bHaptics Player on this PC with your suit connected, then the "
                + "game: you feel your shots on the weapon arm, hits on the vest from the side they came from, a heartbeat at "
                + "low health, glory kills, landing from a fall, jump pads, pickups, portals and death. Nothing happens without "
                + "the Player running. Experimental: a player has felt the shots, the landing and glory kills on a real suit; "
                + "the other effects have not been felt yet."),
            [Setting.ButtonLayout] = new Text("Button layout",
                "Change which button does what. Edit controls lets you pick an action for each button of your controllers, "
                + "for each weapon hand, and saves them for the VR settings profile in use: each profile keeps its own controls. "
                + "Open folder opens that profile's controls folder, to edit the files by hand or delete yours to go back to the "
                + "built-in controls."),
            [Setting.Resolution] = new Text("Resolution",
                "How many pixels each eye renders: a size times the number beside it (0.50 to 2.00). Auto is what the runtime "
                + "asks for, fitted within about 4.6 million pixels per eye; with DLSS (on an RTX card; not the game's own DLSS "
                + "setting under TAA) those are the pixels DLSS draws, so the "
                + "picture it scales up to can be as large as what the runtime asks for, up to about 6.8 million: sharper, but more work for the graphics "
                + "card than TAA on Auto (Each eye says how much larger; a lower number brings it down). Virtual Desktop native (SteamVR native...) "
                + "is exactly what the runtime asks for; Quest 3 native (Index native...) is your headset's own panel. In Mono the one "
                + "image both eyes see renders at this size too.",
                "Auto (fits about 4.6 MP per eye)", "Runtime native", "Headset native"),
            [Setting.EachEye] = new Text("Each eye",
                "The size each eye renders at, per side against what the runtime asks for and the native panel; with DLSS, about "
                + "the size DLSS draws and the size it scales up to. After a session held to the window's size (AMD Radeon RX 5000 "
                + "and 6000), that size first. In Mono, the size of the one image both eyes see."),
            [Setting.AntiAliasing] = new Text("Anti-aliasing",
                "How edges are smoothed in each eye. TAA (the default) is the game's own: smooth edges, with each eye "
                + "keeping its own history. DLSS needs an NVIDIA RTX card: it renders a smaller image and scales it up, which "
                + "helps only when the graphics card is what limits the frame rate; when the processor is, it can be slower "
                + "than TAA. Its quality, version and preset are in the DLSS group. FSR runs natively through AMD "
                + "FidelityFX SDK 2.4.0 on any Vulkan graphics card without external injectors; its quality, model (FSR 4 "
                + "or FSR 3.1.6) and sharpening are in the FSR group. Experimental in VR: visual artifacts (such as "
                + "shimmer, ghosting, or stereo discrepancies) may occur and are not guaranteed absent. Off turns "
                + "anti-aliasing and the game's other temporal effects off: sharp, with some shimmer on edges and shiny "
                + "surfaces, and a little lighter on the graphics card. The game's own DLSS setting in its video menu "
                + "is not used in VR with DLSS, FSR or Off (it shows what runs, and your flat game keeps its setting); "
                + "with TAA it is used: if it is on, DLSS runs in VR.",
                "TAA", "DLSS (RTX cards)", "FSR (AMD FidelityFX)", "Off"),
            [Setting.Sharpening] = new Text("Sharpening",
                "The game's sharpening filter, applied to each eye's finished picture, with any anti-aliasing. The game's "
                + "setting is the one from its own video menu (Advanced, Sharpening); the others hold it at a fixed strength "
                + "in VR and leave your flat game's setting as it was. Low to High make distant detail crisper, at the cost "
                + "of some shimmer on fine edges.",
                "The game's setting", "Off", "Low", "Medium", "High"),
            [Setting.ScreenReflections] = new Text("Screen-space reflections",
                "The game's setting follows Reflections in its video menu (off at Low); Off turns screen-space reflections off "
                + "in VR, a little lighter on the graphics card, and leaves your flat game's setting as it was.",
                "The game's setting", "Off"),
            [Setting.EdgeMargin] = new Text("Edge margin",
                "Renders each eye a little wider than you can see, so turning your head fast shows picture at the edges of "
                + "your view instead of black bars: while a new frame is on its way, your headset's runtime turns the last one "
                + "to where your head is now, and without a margin that frame has nothing past its edges. On a Quest 3 Small, "
                + "Medium and Large add about 2.5, 5 and 7 degrees past each edge; Resolution's automatic sizes grow with it so "
                + "the middle keeps its detail, which costs 21, 44 or 69% more pixels (a fixed render_size in launcher.ini stays "
                + "as it is). It only helps where the runtime shows what the frame has past your view. Off shows exactly your view.",
                "Off", "Small", "Medium", "Large"),
            [Setting.Foveation] = new Text("Foveated rendering (experimental)",
                "Shades the edges of each eye at a lower rate, where the lenses blur anyway, so the graphics card does less "
                + "work (about 16% more frames per second with Balanced at a Quest 3's size on the test rig). "
                + "It changes the frame rate only when the graphics card is what limits it. Subtle keeps the most of each eye "
                + "at full detail, Maximum the least. On NVIDIA RTX, AMD Radeon RX 6000 or newer and Intel Arc cards (not yet tried "
                + "on Intel); other cards ignore it. Off by default. Experimental.",
                "Off", "Subtle", "Balanced", "Aggressive", "Maximum"),
            [Setting.FramePacing] = new Text("Frame pacing",
                "How the game's frames are timed against your headset's. As fast as the game runs: the game draws as many "
                + "frames as it can and the headset shows the newest one at each of its frames; looking around is smooth, "
                + "but when the game draws more frames than the headset shows, moving things (the world, your gun, the "
                + "Slayer's movement) advance by uneven steps. Matched to the headset: the game draws exactly one frame for "
                + "each headset frame, started at the same moment of each, as native VR games do, so motion advances evenly. "
                + "It helps when the game runs faster than your headset's refresh rate. When the game keeps falling below it "
                + "during play (two seconds in a row), the mod lets it run at its own rate and hands your headset each game frame "
                + "once, as New game frames only does; menus and loading screens stay matched (tried on the test rig, not yet "
                + "on many headsets). "
                + "If your headset's own smoothing takes over (Virtual Desktop's SSW, Meta's ASW, SteamVR's Motion Smoothing or "
                + "throttling), your headset asks for half the frames and the game is matched to that half. "
                + "New game frames only (experimental): the game is not held, and the mod hands your headset each game frame "
                + "once instead of the newest one at every headset frame; between game frames your headset's runtime fills in "
                + "itself, as for a native game below your refresh rate. Above your refresh rate the game is not held, so it "
                + "draws frames your headset never shows. Matched to the headset by default.",
                "As fast as the game runs", "Matched to the headset (default)", "New game frames only (experimental)"),
            [Setting.LateWait] = new Text("Wait for a late frame (testing)",
                "While the game is matched to your headset, a game frame now and then takes a little longer than one of your "
                + "headset's frames and misses it, so your headset shows the frame before it again (a small stutter). Ticked, "
                + "your headset's frame waits for the late one, for part of its own time, and shows it on time. On the test rig "
                + "this cut the frames shown twice by about three quarters in combat; your headset's frame is handed over a "
                + "few milliseconds later when it waits. Where the graphics card is the limit (large sizes) the late frame still "
                + "needs more of the graphics card's time than is left, so it mostly steps aside by itself and helps little "
                + "there. Only with Frame pacing Matched to the headset, in stereo, without "
                + "Alternate eyes or Parallel Eye Rendering. Off by default. For testing: not yet tried in a headset; a stutter "
                + "or a headset that drops frames while it is ticked is what to look for."),
            [Setting.DepthLayer] = new Text("Depth for headset smoothing (experimental)",
                "Hands your headset each eye's depth along with its picture. When the frame rate drops, your headset's own "
                + "smoothing (Meta's ASW, Virtual Desktop's SSW, SteamVR's Motion Smoothing on headsets whose driver takes depth) "
                + "can then shift the picture by how far things are as your head moves, instead of turning it as one flat "
                + "picture. Your gun and hands are handed over no nearer than 25 cm. Where a runtime makes poor use of it, edges "
                + "(your gun, doorways, enemies) can warp while frames drop; unticked, the headset smooths the picture as "
                + "before. Only in stereo, without Alternate eyes; sent to any runtime that lists support for depth, "
                + "whether it uses it or not. Off by default. Experimental: not yet tried in a headset."),
            [Setting.TextureStreaming] = new Text("Texture streaming",
                "How the game loads texture detail as you play. Only what you see loads the detail the current view needs "
                + "instead of also caching extra detail ahead of time, which saves the processor a lot of work in VR (about 8% "
                + "more frames per second on the test rig). Mostly lossless: textures may sharpen a moment later when you turn "
                + "fast or enter a new area. On by default. The game's own setting is put back after you play."),
            [Setting.ParallelEyes] = new Text("Parallel Eye Rendering (highly experimental)",
                "Renders both eyes in one game frame, their work running at the same time, instead of one eye after the "
                + "other. Only on the Steam version this release supports; other versions use the standard renderer. The "
                + "game's async compute is off while it is on. Off by default. Highly experimental: it needs more video "
                + "memory and some effects can differ between the eyes (Known issues)."),
            [Setting.CpuSaver] = new Text("CPU Saver (experimental)",
                "Turns down a few of the game's detail settings that cost processor time for each eye's picture, one checkbox "
                + "each; point at one to see what it changes, what it gained on the test rig and what it costs in the picture. "
                + "In VR the game draws every scene twice, once per eye. All of them together with Texture streaming gave about "
                + "24% more frames per second on the test rig. All off by default. The game's own settings are put back after "
                + "you play. Experimental: the list is still being measured."),
            [Setting.VrMode] = new Text("VR mode",
                "Stereo renders one image per eye, for real depth. Mono renders one image for both eyes: flat, but faster. "
                + "Mono's image is as large as one eye's in Stereo (Resolution, Each eye), so it costs about half of Stereo's "
                + "pixels; the game's own anti-aliasing and sharpening from its video menu apply in Mono.",
                "Stereo (one image per eye)", "Mono (one for both eyes)"),
            [Setting.AlternateEyes] = new Text("Alternate eyes",
                "Draws one eye per game frame instead of both, taking turns. The processor does about half the work per "
                + "frame, so the game runs faster on a slower processor, but each eye updates at half the rate. Fast "
                + "motion can look doubled or smeared, and some people find it uncomfortable. Auto does this only when "
                + "your processor cannot keep up with your headset, and draws both eyes again once it can.",
                "Off", "Auto (when needed)", "On (for slower processors)"),
            [Setting.SharedSun] = new Text("Shared sun shadows (testing)",
                "The right eye uses the sun's shadows the left eye drew in the same game frame instead of drawing them "
                + "again. The sun's shadows are placed around you, not fitted to each eye's view, so both eyes would draw "
                + "the same ones; on the test rig this gave about 5% more frames per second in a sunlit arena when the "
                + "processor sets the pace, and nothing when the graphics card does. Only in stereo, without Parallel Eye "
                + "Rendering or Alternate eyes. Off by default. For testing: not yet tried in a headset; a shadow that "
                + "looks different in one eye is what to look for."),
            [Setting.LateLatch] = new Text("Fresher head turn (experimental)",
                "Turns each frame to where your head points when the game starts drawing it, 5 to 9 ms later than now, "
                + "so the picture follows your head a little more closely. Off by default; not yet tried in a headset."),
            [Setting.WorldSize] = new Text("World size",
                "How big the world feels around you. 1.00 is the game's own scale."),
            [Setting.EyeDistance] = new Text("Eye distance",
                "The distance between your eyes the game renders with: the headset's, or your own in millimetres (most "
                + "people are between 58 and 70)."),
            [Setting.DesktopWindow] = new Text("Desktop window",
                "What the game's small window on your desktop shows while you play: one eye's view, or nothing.",
                "The left eye", "The right eye", "Nothing (black)"),
            [Setting.DesktopMonitor] = new Text("Window monitor",
                "Where the desktop window goes. Automatic puts it on the headset app's virtual display if there is one (you may "
                + "not see it), otherwise on the primary monitor. Pick a monitor to watch or stream the game.",
                "Automatic", "Primary monitor"),
            [Setting.DesktopSize] = new Text("Window size",
                "The size of the desktop window. It is made smaller if the monitor is smaller. Fill the monitor covers the "
                + "whole monitor chosen under Window monitor, borderless, for others watching. Turn on Crop to 16:9 for an "
                + "undistorted picture.",
                MirrorSettings.SizeNames),
            [Setting.DesktopCrop] = new Text("Crop to 16:9",
                "Show only the middle 16:9 part of the eye view, filling the window with no black bars. Good for streaming or "
                + "recording. Off shows the whole (taller) eye view with bars at the sides."),
            [Setting.CutsceneView] = new Text("Cutscene view",
                "Where cutscenes that play are shown: on a flat screen in front of you (comfortable), or around you with the "
                + "game's own camera moving your view.",
                "Flat screen in front of you", "Around you (immersive)"),
            [Setting.CutsceneShape] = new Text("Cutscene screen",
                "The shape of the flat screen cutscenes play on: a 16:9 or 16:10 screen, or the whole eye image as the game "
                + "draws it.",
                "16:9", "16:10", "Full eye image"),
            [Setting.Cutscene3D] = new Text("Stereoscopic cutscenes",
                "Shows the flat cutscene screen in 3D, like a 3D movie: the game draws each cutscene from two cameras a "
                + "little apart. Costs a second render while a cutscene plays, about twice the graphics card's time in cutscenes. On "
                + "by default."),
            [Setting.CutsceneArms] = new Text("Arms in cutscenes",
                "In cutscenes around you, On shows the Slayer's arms as before. Off keeps the game's own weapon view, "
                + "which may keep them out of sight."),
            [Setting.HudDistance] = new Text("HUD distance",
                "How far in front of you the HUD panel (health, armour, ammo) floats, in metres."),
            [Setting.HudSize] = new Text("HUD size",
                "How wide the HUD panel is, in metres. The menus take the same size."),
            [Setting.HudHeight] = new Text("HUD height",
                "Moves the HUD panel up or down from eye level, in metres (negative is lower)."),
            [Setting.HudFront] = new Text("HUD in front of you",
                "Health, armour, ammo and equipment on the HUD panel in front of you. Off, they are only where the wrist or the "
                + "weapon shows them below (nowhere with neither). Subtitles, prompts and boss bars stay on the panel either way. "
                + "Without motion controllers the panel always shows them."),
            [Setting.HudWrist] = new Text("HUD on your wrist",
                "Health, armour, ammo and equipment on the inside of your off hand's wrist. To read them, bring that forearm "
                + "across your chest and twist the hand palm up, as if checking a watch worn on the inside of the wrist, then "
                + "look at it: they fade in. With the HUD in front of you on as well, they show in both places. Experimental."),
            [Setting.HudWeapon] = new Text("Ammo on your weapon",
                "The ammo just above the back of the gun in your weapon hand, shown when the gun faces you (raise it toward your "
                + "eyes like a sight). Health and armour stay where they are. With the HUD in front of you on as well, the ammo "
                + "shows in both places. Not with the HUD on your wrist. Experimental."),
            [Setting.DlssQuality] = new Text("Quality",
                "How large the image DLSS scales up from: DLAA renders each eye at its full size, Quality at two thirds, "
                + "Balanced at 58%, Performance at half and Ultra Performance at a third. The smaller, the faster and the softer. "
                + "On Resolution's Auto, DLSS draws within the same 4.6 million pixels and scales up to a larger picture, up to "
                + "what the runtime asks for and at most about 6.8 million pixels. "
                + "DLAA needs a newer DLSS than the game's (Version); with the game's it runs as Quality.",
                DlssDll.QualityChoiceNames()),
            [Setting.DlssVersion] = new Text("Version",
                "The DLSS that runs. NVIDIA's newest (recommended) looks sharper and smears less in motion than the game's "
                + "own 2.3: Download fetches it once from NVIDIA's GitHub, after you accept NVIDIA's license, and keeps it in "
                + "the launcher's data folder. Load file... uses an nvngx_dlss.dll of yours, where it is. Nothing is copied "
                + "into the game folder. If the game cannot use the newer file, it keeps its own.",
                "Newest from NVIDIA (recommended)", "The game's (2.3)", "Load file..."),
            [Setting.DlssPreset] = new Text("Preset",
                "How the newer DLSS renders. K is the transformer model at every quality, the sharpest picture; J, M and L "
                + "are its variants. E and F are the older model, which smears more in motion but is lighter on the graphics "
                + "card. On the test PC (an RTX 3080 Ti) at 2048 x 2208 per eye, DLSS Quality used about 30% less graphics "
                + "card time with E than with K; with K it used about as much as TAA without DLSS. Other cards may differ. "
                + "Automatic lets NVIDIA pick for each quality.",
                DlssDll.PresetNames),
            [Setting.DlssInHeadset] = new Text("In the headset",
                "The DLSS that will run in VR with these settings, both eyes the same. The mod's log and Export report "
                + "name the version and preset the game really used."),
            [Setting.FsrQuality] = new Text("Quality",
                "How large the image FSR scales up from: Native AA renders each eye at full size, Quality at 67%, "
                + "Balanced at 59%, Performance at 50% and Ultra Performance at 33%. On Resolution's Auto, FSR budgets "
                + "the drawn pixels within the same 4.6 million pixel target and upscales to a larger headset picture.",
                FsrSettings.QualityNames),
            [Setting.FsrModel] = new Text("Model",
                "Which FidelityFX upscaler version runs. Automatic lets the official FidelityFX loader pick the "
                + "default supported provider for your GPU; FSR 4 or FSR 3.1.6 overrides the version via the official loader API.",
                FsrSettings.ModelNames),
            [Setting.FsrSharpness] = new Text("RCAS sharpening",
                "Optional FidelityFX Robust Contrast-Adaptive Sharpening applied inside the FSR pass itself.",
                FsrSettings.SharpnessNames),
            [Setting.FsrInHeadset] = new Text("In the headset",
                "The FidelityFX model, quality and sharpening that will run in VR with these settings, loaded directly "
                + "from the layer folder without modifying the game folder. Experimental in VR: visual artifacts may "
                + "occur and are not guaranteed absent."),
            [Setting.MotionControllers] = new Text("Motion controllers",
                "Play with your headset's controllers. Off: keyboard, mouse or a gamepad, as in the flat game."),
            [Setting.ShotsFrom] = new Text("Shots come from",
                "Where your shots start with the weapon hand aiming. Your weapon hand is the natural choice; your eyes stop "
                + "shots from passing through a thin wall when the gun is pushed into it.",
                "Your weapon hand", "Your eyes"),
            [Setting.AimDotSize] = new Text("Aim dot size",
                "How big the aim dot looks, in degrees of your view (1.0 is about the width of a finger at arm's length)."),
            [Setting.GameCrosshair] = new Text("Game's crosshair (hand aim)",
                "With your weapon hand aiming, the game's own crosshair is hidden by default and the aim dot marks where your gun "
                + "points. On the gun shows the game's crosshair around the aim dot instead, at the size it has on your HUD, with "
                + "the weapon cues it draws: the Lock-On Burst's lock and LOCKED, the charge, heat and cooldown bars, the Sticky "
                + "Bombs' and Micro Missiles' charges, the hit marker. Needs the aim dot on. Not yet tried in a headset: tell us "
                + "how it looks.",
                "Hidden", "On the gun"),
            [Setting.MenuLaser] = new Text("Menu laser",
                "A laser from your hand to the menu panel. Off keeps only the dot on the panel."),
            [Setting.TwoHandAim] = new Text("Two-handed aim (testing)",
                "Off by default. On: squeeze your off hand's grip anywhere along the front of the gun (the pump, the "
                + "barrel shroud, the front grip) and the gun aims along the line between your hands, the way you steady "
                + "a real one; let go and the weapon hand aims on its own again. Aim steadiness smooths it as it does "
                + "one-handed aim. While the off hand holds the gun its grip button does "
                + "not do its usual job (the Flame Belch by default): squeeze it away from the gun for that. Not on the "
                + "chaingun, the Crucible, the hammer, the chainsaw or the fists. New, not tried in a headset yet."),
            [Setting.GameFolder] = new Text("Game folder",
                "Where DOOM Eternal is installed. The launcher finds it through Steam or Game Pass; choose the folder yourself only if "
                + "that fails (the one with DOOMEternalx64vk.exe; for Game Pass, its Content folder)."),
            [Setting.Runtime] = new Text("OpenXR runtime",
                "The program that connects the game to your headset. The system default is the one your headset's software "
                + "set; choose another only if you use more than one."),
            [Setting.AdapterSteer] = new Text("Use the headset's graphics card",
                "For a PC with two or more graphics cards. On: the game renders on the card your headset's runtime uses, when "
                + "it would otherwise pick another one and VR could not start. The mod changes only the order of the cards "
                + "the game picks from. Off by default: the game picks its card as before. For this PC: kept when you switch "
                + "VR settings profiles. Not yet tried on a two-GPU PC with a headset."),
            [Setting.PerformanceLog] = new Text("Performance in the log",
                "The mod notes how busy your processor and graphics card are in its log every 10 seconds, so an Export "
                + "report shows what holds your frame rate back. On the test PC it cost about half a percent of the frame rate. "
                + "Off: no timing at all."),
            [Setting.PerformanceOverlay] = new Text("Performance overlay",
                "Shows the game's own Performance Metrics just above the top right corner of the HUD panel. Frame rate: the game's "
                + "frames a second and the time between them. Each game frame draws both eyes (one eye with Alternate eyes, so each "
                + "eye then gets a new picture at half that rate). Your headset's own counter can show its full refresh rate while "
                + "the game draws fewer: the mod shows the game's last frame again, turned with your head, until a new one is ready. "
                + "Detailed: also the game's average frame rate, each eye's resolution and whether HDR, ray tracing and DLSS are on. "
                + "Off by default: your flat game keeps its own setting.",
                "Off", "Frame rate", "Detailed"),
            [Setting.ExtraArguments] = new Text("Extra game arguments",
                "Extra command-line text for the game, for testing. Multiplayer arguments are refused."),
            [Setting.TestBuilds] = new Text("Get test builds",
                "Test builds are early versions of the next release, put out so players can try new fixes and features before "
                + "everyone gets them. On: when the launcher looks for updates (when it starts, with \"Check for new EternalVR "
                + "versions\" on, or with Check now on the Checks and log tab), it also looks for a newer test build and shows it "
                + "on a button of its own, with a link to its page. Nothing is downloaded or installed for you: a test build is a "
                + "zip you unzip into a folder of its own, and your EternalVR folder stays as it is. Each test build's notes say "
                + "what to try; post how it went in the Discord thread they link. Off by default. For this PC: kept when you "
                + "switch VR settings profiles."),
        };

        public static Text For(Setting setting) => Texts.TryGetValue(setting, out var t) ? t : null;
    }
}
