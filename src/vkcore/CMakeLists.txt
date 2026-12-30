# The Vulkan implicit layer DLL (ARCHITECTURE sections 4 and 7). Windows only.

include(EvrVulkanHeaders)
include(EvrOpenXr)
include(EvrSafetyHook)

# The mid-function hook wrapper is the only code that sees safetyhook, which needs C++23.
add_library(evr_mid_hook STATIC mid_hook.cpp)
target_include_directories(evr_mid_hook PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_compile_features(evr_mid_hook PRIVATE cxx_std_23)
target_compile_definitions(evr_mid_hook PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(evr_mid_hook PRIVATE evr_warnings evr_safetyhook)

# The device feature chain edit is its own library so its tests can link it without the layer.
add_library(evr_device_features STATIC device_features.cpp)
target_include_directories(evr_device_features PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_compile_features(evr_device_features PUBLIC cxx_std_20)
target_compile_definitions(evr_device_features PUBLIC VK_NO_PROTOTYPES)
target_link_libraries(evr_device_features PRIVATE evr_warnings PUBLIC Vulkan::Headers)

# Adapter steering's device order (adapter_order.hpp), tested without a device.
add_library(evr_adapter_order STATIC adapter_order.cpp)
target_include_directories(evr_adapter_order PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_compile_features(evr_adapter_order PUBLIC cxx_std_20)
target_compile_definitions(evr_adapter_order PUBLIC VK_NO_PROTOTYPES)
target_link_libraries(evr_adapter_order PRIVATE evr_warnings PUBLIC Vulkan::Headers)

# The lea and call scans over the game's code (code_refs.cpp), tested on a synthetic image.
add_library(evr_code_refs STATIC code_refs.cpp)
target_include_directories(evr_code_refs PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_compile_features(evr_code_refs PUBLIC cxx_std_20)
target_link_libraries(evr_code_refs PRIVATE evr_warnings PUBLIC evr_resolver)

# Strings in game memory copied a page at a time (game_string.hpp), tested on pages of its own.
add_library(evr_game_string STATIC game_string.cpp)
target_include_directories(evr_game_string PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_compile_features(evr_game_string PUBLIC cxx_std_20)
target_compile_definitions(evr_game_string PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(evr_game_string PRIVATE evr_warnings)

# The debug command schedule (debug_commands.cpp), tested without the game.
add_library(evr_debug_script STATIC debug_script.cpp)
target_include_directories(evr_debug_script PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_compile_features(evr_debug_script PUBLIC cxx_std_20)
target_link_libraries(evr_debug_script PRIVATE evr_warnings evr_mp_policy)

# Pure helpers of the shader dump, tested without a device.
add_library(evr_dump_format STATIC dump_format.cpp)
target_include_directories(evr_dump_format PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_compile_features(evr_dump_format PUBLIC cxx_std_20)
target_compile_definitions(evr_dump_format PUBLIC VK_NO_PROTOTYPES)
target_link_libraries(evr_dump_format PRIVATE evr_warnings PUBLIC Vulkan::Headers)

# The SSR fade patch (ssr_fade_patch.hpp): SPIR-V words in and out, tested without a device.
add_library(evr_ssr_fade_patch STATIC ssr_fade_patch.cpp)
target_include_directories(evr_ssr_fade_patch PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_compile_features(evr_ssr_fade_patch PUBLIC cxx_std_20)
target_link_libraries(evr_ssr_fade_patch PRIVATE evr_warnings PUBLIC evr_dump_format)

# Foveated rendering through VK_KHR_fragment_shading_rate: its decisions (vrs_khr_plan.hpp), tested without a
# device.
add_library(evr_vrs_khr_plan STATIC vrs_khr_plan.cpp)
target_include_directories(evr_vrs_khr_plan PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_compile_features(evr_vrs_khr_plan PUBLIC cxx_std_20)
target_compile_definitions(evr_vrs_khr_plan PUBLIC VK_NO_PROTOTYPES)
target_link_libraries(evr_vrs_khr_plan PRIVATE evr_warnings PUBLIC Vulkan::Headers evr_foveation)

# The game settings line (game_settings.cpp): its cvars, text and schedule, tested without the game.
add_library(evr_game_settings_line STATIC game_settings_line.cpp)
target_include_directories(evr_game_settings_line PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_compile_features(evr_game_settings_line PUBLIC cxx_std_20)
target_link_libraries(evr_game_settings_line PRIVATE evr_warnings)

# How far the render latch trails the camera hook (latch_depth.hpp), tested without the game.
add_library(evr_latch_depth STATIC latch_depth.cpp)
target_include_directories(evr_latch_depth PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_compile_features(evr_latch_depth PUBLIC cxx_std_20)
target_link_libraries(evr_latch_depth PRIVATE evr_warnings)

# What the audio listener was given against the camera hook's views (listener_match.hpp), tested without the game.
add_library(evr_listener_match STATIC listener_match.cpp)
target_include_directories(evr_listener_match PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_compile_features(evr_listener_match PUBLIC cxx_std_20)
target_link_libraries(evr_listener_match PRIVATE evr_warnings evr_xr_math)

# Parallel Eye Rendering's switch and what it selects (parallel_eyes_settings.hpp), tested without the game.
add_library(evr_parallel_eyes_settings STATIC parallel_eyes_settings.cpp)
target_include_directories(evr_parallel_eyes_settings PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_compile_features(evr_parallel_eyes_settings PUBLIC cxx_std_20)
target_link_libraries(evr_parallel_eyes_settings PUBLIC evr_stereo_seq PRIVATE evr_warnings)

add_library(evr_layer SHARED
    adapter_steer.cpp
    adapter_steer_probe.cpp
    arcade_watch.cpp
    backdrop_probe.cpp
    bin_tile_hooks.cpp
    body_follow.cpp
    bug_capture.cpp
    camera_anim_hook.cpp
    cb_check.cpp
    cb_view_skip.cpp
    cinema_view.cpp
    client_rect.cpp
    climb_hook.cpp
    cpu_timing.cpp
    cpu_timing_hooks.cpp
    cvar_book.cpp
    debug_commands.cpp
    demon_aim.cpp
    demon_models.cpp
    demon_view.cpp
    facing_hook.cpp
    flare_core.cpp
    flare_views.cpp
    device_augment.cpp
    device_entry.cpp
    dlss_dll.cpp
    dlss_events.cpp
    dlss_menu_hooks.cpp
    ngx_passthru.cpp
    ngx_passthru_watch.cpp
    edge_margin_setting.cpp
    eye_capture.cpp
    exposure_hooks.cpp
    frame_pacing.cpp
    fsr_backend.cpp
    fsr_cmd_split.cpp
    fsr_cmd_split_cmds.cpp
    fsr_dx12_bridge.cpp
    fsr_dx12_scratch.cpp
    fsr_dx12_vk_interop.cpp
    fsr_ngx.cpp
    fsr_ngx_hooks.cpp
    fsr_ngx_params.cpp
    fsr_scratch_pool.cpp
    fsr_vk_color_clamp.cpp
    held_wait.cpp
    late_wait.cpp
    new_frame_wait.cpp
    present_latency.cpp
    game_build.cpp
    zoom_look.cpp
    meathook_watch.cpp
    game_code.cpp
    game_settings.cpp
    game_text.cpp
    body_jump_watch.cpp
    glory_view.cpp
    pickup_view.cpp
    gpu_timing.cpp
    gun_border_probe.cpp
    gpu_timing_report.cpp
    head_sweep.cpp
    head_sweep_sites.cpp
    import_patch.cpp
    keep_active.cpp
    cursor_guard.cpp
    key_inject.cpp
    layer_entry.cpp
    light_cull.cpp
    listener_watch.cpp
    crash_note.cpp
    hang_note.cpp
    log.cpp
    mirror_place.cpp
    keep_prev_hooks.cpp
    geomcache_prev_hooks.cpp
    fx_gpu_stages.cpp
    fx_rt_mask.cpp
    fx_sync_hooks.cpp
    motion_capture.cpp
    moved_flag_hooks.cpp
    mp_guard.cpp
    mp_guard_points.cpp
    decal_frustum_hooks.cpp
    object_prev_hooks.cpp
    vis_gate_hooks.cpp
    world_gui_hooks.cpp
    player_aim.cpp
    presenter_alt.cpp
    presenter_cinema3d.cpp
    copy_gpu_timer.cpp
    presenter_copy.cpp
    presenter_copy_record.cpp
    presenter_depth_glue.cpp
    presenter_depth_setup.cpp
    presenter_depth_vk.cpp
    presenter_depth_xr.cpp
    ui_vulkan_hold.cpp
    presenter_fade.cpp
    presenter_mirror.cpp
    presenter_reticle.cpp
    presenter_result.cpp
    presenter_swapchains.cpp
    presenter_vignette.cpp
    presenter_window.cpp
    ring_trace.cpp
    window_timing.cpp
    runtime_cvars.cpp
    runtime_cvars_mono.cpp
    runtime_cvars_pe.cpp
    runtime_cvars_reticle.cpp
    runtime_cvars_debug.cpp
    runtime_cvars_yield.cpp
    profile_hooks.cpp
    pe_flares.cpp
    pe_flare_contexts.cpp
    pe_flare_guard.cpp
    presenter_eyes.cpp
    fence_wait.cpp
    presenter_frame.cpp
    presenter_frame_log.cpp
    presenter_worker.cpp
    presenter_clock.cpp
    pose_guards.cpp
    presenter_fov.cpp
    presenter_cutscene.cpp
    presenter_head.cpp
    presenter_aim.cpp
    presenter_hud_lock.cpp
    presenter_markers.cpp
    presenter_gun_crosshair.cpp
    presenter_perf.cpp
    presenter_late.cpp
    presenter_latch.cpp
    presenter_ring.cpp
    presenter_seq.cpp
    presenter_snapshot.cpp
    presenter_stereo.cpp
    presenter_ui.cpp
    presenter_ui_xr.cpp
    presenter_wrist.cpp
    presenter_reconnect.cpp
    presenter_refresh.cpp
    presenter_xr.cpp
    presenter_xr_events.cpp
    queue_entry.cpp
    refraction_hooks.cpp
    refraction_locate.cpp
    refraction_resize.cpp
    room_follow.cpp
    room_posture.cpp
    reticle_depth.cpp
    room_scale.cpp
    save_hook.cpp
    scatter_hooks.cpp
    seq_alternate.cpp
    seq_cvar_log.cpp
    seq_eye_fixes.cpp
    seq_hooks.cpp
    seq_render_counter.cpp
    seq_locate.cpp
    seq_prev.cpp
    seq_stack.cpp
    shared_sun_hooks.cpp
    screen_particle_hooks.cpp
    screen_space_view_hooks.cpp
    ssr_fade_hooks.cpp
    shader_dump.cpp
    shader_dump_record.cpp
    ssdo_hooks.cpp
    ssdo_menu_hook.cpp
    ssr_noise_hooks.cpp
    stall_watch.cpp
    status_file.cpp
    stereo_hooks.cpp
    stereo_present.cpp
    surface_entry.cpp
    swapchain_entry.cpp
    taa_env.cpp
    taa_debug_cvars.cpp
    taa_eye_slot.cpp
    taa_hooks.cpp
    taa_ssr.cpp
    taa_locate.cpp
    taa_ngx.cpp
    taa_resize.cpp
    test_cpu_load.cpp
    test_keys.cpp
    test_tracking_loss.cpp
    marker_hooks.cpp
    ui_capture.cpp
    ui_engine.cpp
    ui_vulkan.cpp
    ui_wash.cpp
    view_async.cpp
    view_binning.cpp
    view_block.cpp
    view_clone_binds.cpp
    view_clone_build.cpp
    view_clone_census.cpp
    view_clone_make.cpp
    view_clone_map.cpp
    view_clone_stencil.cpp
    view_clones.cpp
    view_contexts.cpp
    view_dlss.cpp
    view_redirects.cpp
    view_hook.cpp
    view_install.cpp
    view_jobs.cpp
    view_one_passes.cpp
    view_query_copy.cpp
    view_shadow_cache.cpp
    view_shared_state.cpp
    view_skin_alloc.cpp
    view_slots.cpp
    view_snapshot.cpp
    view_snapshot_frames.cpp
    view_snapshot_pairs.cpp
    view_snapshot_ring.cpp
    view_snapshot_stats.cpp
    view_swap_guard.cpp
    view_swap_watch.cpp
    view_updates.cpp
    view_water.cpp
    view_water_sites.cpp
    view_water_view1.cpp
    present_scaling.cpp
    virtual_client.cpp
    virtual_client_settings.cpp
    vram_watch.cpp
    wheel_probe.cpp
    wheel_probe_corners.cpp
    wheel_probe_measure.cpp
    window_cap.cpp
    xr_presenter.cpp)
# Motion controllers (M5, controllers.hpp).
target_sources(evr_layer PRIVATE
    action_aim_hook.cpp
    aim_hooks.cpp
    bhaptics_ammo.cpp
    bhaptics_game.cpp
    bhaptics_launch.cpp
    bhaptics_link.cpp
    bhaptics_portal.cpp
    control_map.cpp
    controller_test.cpp
    controllers.cpp
    equipment_launch_hook.cpp
    game_motion.cpp
    game_view_poses.cpp
    gamepad_mode.cpp
    haptics_xr.cpp
    input_profiles.cpp
    input_spaces.cpp
    input_watch.cpp
    input_xr.cpp
    arm_dump.cpp
    arm_ticks.cpp
    frame_placement.cpp
    game_frame.cpp
    arm_model.cpp
    arm_signals.cpp
    arms_item.cpp
    game_arm.cpp
    game_arm_write.cpp
    game_arm_joints.cpp
    game_arm_weight.cpp
    hands_surfaces.cpp
    head_gun.cpp
    launcher_place_hook.cpp
    shield_place_hook.cpp
    left_hand_arms.cpp
    offhand_arm.cpp
    offhand_fingers.cpp
    offhand_hook.cpp
    offhand_mods.cpp
    offhand_stats.cpp
    two_hand.cpp
    weapon_arm.cpp
    weapon_arm_row.cpp
    weapon_arm_trace.cpp
    weapon_finger.cpp
    prompt_command_bar.cpp
    prompt_hint_keys.cpp
    prompt_hooks.cpp
    prompt_key_log.cpp
    prompt_load_tips.cpp
    prompt_page_keys.cpp
    prompt_viewer_keys.cpp
    prompt_weapon_info.cpp
    rest_wheel.cpp
    rumble_hook.cpp
    input_summary_log.cpp
    touch_buttons_log.cpp
    usercmd_hook.cpp
    view_poses.cpp
    viewmodel_hook.cpp
    viewmodel_view.cpp
    weapon_mods.cpp
    vrs_command_buffers.cpp
    vrs_gui.cpp
    vrs_khr.cpp
    vrs_khr_begin.cpp
    vrs_khr_neutral.cpp
    vrs_khr_passes.cpp
    vrs_marks.cpp
    vrs_nv.cpp
    vrs_pass_eye.cpp
    vrs_rate_images.cpp
    xinput_hook.cpp
    xr_runtime.cpp)
# Menus on a panel with a laser pointer (M6, docs/VR_MENUS.md).
target_sources(evr_layer PRIVATE
    menu_cursor.cpp
    menu_cursor_hide.cpp
    menu_input.cpp
    menu_model_hook.cpp
    dossier_screen_hook.cpp
    presenter_menu.cpp
    presenter_menu_update.cpp)
target_link_libraries(evr_layer PRIVATE evr_arm evr_bhaptics evr_comfort evr_depth evr_flares evr_foveation evr_input evr_menu evr_pacing evr_roomscale evr_tracking)
set_target_properties(evr_layer PROPERTIES OUTPUT_NAME EternalVR)
target_compile_features(evr_layer PRIVATE cxx_std_20)
target_compile_definitions(evr_layer PRIVATE
    VK_NO_PROTOTYPES
    VK_USE_PLATFORM_WIN32_KHR
    XR_USE_PLATFORM_WIN32
    XR_USE_GRAPHICS_API_D3D12
    WIN32_LEAN_AND_MEAN
    NOMINMAX)
target_link_libraries(evr_layer PRIVATE
    evr_warnings
    evr_adapter_order
    evr_code_refs
    evr_debug_script
    evr_device_features
    evr_dlss_dll
    evr_dump_format
    evr_fsr
    evr_game_settings_line
    evr_game_string
    evr_latch_depth
    evr_listener_match
    evr_parallel_eyes_settings
    evr_vrs_khr_plan
    evr_ssr_fade_patch
    evr_gpu_timing
    evr_layer_gate
    evr_key_injection
    evr_mid_hook
    evr_mp_policy
    evr_render_size
    evr_resolver
    evr_stereo_seq
    evr_ui_layer
    evr_xr_math
    Vulkan::Headers
    evr_fidelityfx_headers
    evr_openxr_headers
    d3d12
    dxgi
    version)
# The manifest sits next to the DLL and refers to it by a relative path, which the loader resolves
# against the manifest's own directory. That lets the launcher register the build output directly.
# openxr_loader.dll is loaded from the same folder.
set(EVR_LAYER_LIBRARY_NAME "EternalVR.dll")
configure_file(VK_LAYER_ETERNALVR.json.in "${CMAKE_CURRENT_BINARY_DIR}/VK_LAYER_ETERNALVR.json" @ONLY)

# The version resource the launcher checks against its own version (ROADMAP M4.5, "User data and
# updates"). A Debug build is marked -dev, which the launcher only warns about.
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(EVR_PRODUCT_VERSION "${PROJECT_VERSION}-dev")
    set(EVR_VERSION_FLAGS "VS_FF_DEBUG|VS_FF_PRERELEASE")
else()
    set(EVR_PRODUCT_VERSION "${PROJECT_VERSION}")
    set(EVR_VERSION_FLAGS "0")
endif()
configure_file(version.rc.in "${CMAKE_CURRENT_BINARY_DIR}/eternalvr_version.rc" @ONLY)
target_sources(evr_layer PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/eternalvr_version.rc")
set_source_files_properties(status_file.cpp PROPERTIES COMPILE_DEFINITIONS "EVR_LAYER_VERSION=\"${EVR_PRODUCT_VERSION}\"")
include(EvrFidelityFx)
add_custom_command(TARGET evr_layer POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "${CMAKE_CURRENT_BINARY_DIR}/VK_LAYER_ETERNALVR.json"
        "$<TARGET_FILE_DIR:evr_layer>/VK_LAYER_ETERNALVR.json"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "${EVR_OPENXR_LOADER_DLL}"
        "$<TARGET_FILE_DIR:evr_layer>/openxr_loader.dll"
    VERBATIM)
