/// SDK 6 public names are resolved to explicit native channels; never accept enum IDs from a plugin.
function plugin_sdk_channel(tl, category, effect, channel)
{
    if (tl == null || !instance_exists(tl))
        return null;
    switch (category)
    {
        case "timeline":
            if (tl.type == e_tl_type.CAMERA || !tl.value_type[e_value_type.TRANSFORM]) return null;
            switch (channel)
            {
                case "position.x": return tl.value_type[e_value_type.TRANSFORM_POS] ? [e_value.POS_X, 1] : null;
                case "rotation.x": return tl.value_type[e_value_type.TRANSFORM_ROT] ? [e_value.ROT_X, 1] : null;
                case "position.y": return tl.value_type[e_value_type.TRANSFORM_POS] ? [e_value.POS_Y, 1] : null;
                case "rotation.y": return tl.value_type[e_value_type.TRANSFORM_ROT] ? [e_value.ROT_Y, 1] : null;
                case "position.z": return tl.value_type[e_value_type.TRANSFORM_POS] ? [e_value.POS_Z, 1] : null;
                case "rotation.z": return tl.value_type[e_value_type.TRANSFORM_ROT] ? [e_value.ROT_Z, 1] : null;
                case "scale.x": return tl.value_type[e_value_type.TRANSFORM_SCA] ? [e_value.SCA_X, 2] : null;
                case "bend.x": return tl.value_type[e_value_type.TRANSFORM_BEND] ? [e_value.BEND_ANGLE_X, 0] : null;
                case "scale.y": return tl.value_type[e_value_type.TRANSFORM_SCA] ? [e_value.SCA_Y, 2] : null;
                case "bend.y": return tl.value_type[e_value_type.TRANSFORM_BEND] ? [e_value.BEND_ANGLE_Y, 0] : null;
                case "scale.z": return tl.value_type[e_value_type.TRANSFORM_SCA] ? [e_value.SCA_Z, 2] : null;
                case "bend.z": return tl.value_type[e_value_type.TRANSFORM_BEND] ? [e_value.BEND_ANGLE_Z, 0] : null;
            }
            break;
        case "camera":
            if (tl.type != e_tl_type.CAMERA) return null;
            switch (channel)
            {
                case "position.x": return tl.value_type[e_value_type.TRANSFORM_POS] ? [e_value.POS_X, 1] : null;
                case "rotation.x": return tl.value_type[e_value_type.TRANSFORM_ROT] ? [e_value.ROT_X, 1] : null;
                case "position.y": return tl.value_type[e_value_type.TRANSFORM_POS] ? [e_value.POS_Y, 1] : null;
                case "rotation.y": return tl.value_type[e_value_type.TRANSFORM_ROT] ? [e_value.ROT_Y, 1] : null;
                case "position.z": return tl.value_type[e_value_type.TRANSFORM_POS] ? [e_value.POS_Z, 1] : null;
                case "rotation.z": return tl.value_type[e_value_type.TRANSFORM_ROT] ? [e_value.ROT_Z, 1] : null;
                case "fov": return tl.value_type[e_value_type.CAMERA] ? [e_value.CAM_FOV, 0] : null;
                case "lens.squeeze": return tl.value_type[e_value_type.CAMERA] ? [e_value.CAM_LENS_SQUEEZE, 0] : null;
            }
            break;
        case "material":
            if (!tl.value_type[e_value_type.MATERIAL]) return null;
            switch (channel)
            {
                case "opacity": return tl.value_type[e_value_type.MATERIAL_COLOR] ? [e_value.ALPHA, 0] : null;
                case "tint": return tl.value_type[e_value_type.MATERIAL_COLOR] ? [e_value.RGB_MUL, 0] : null;
                case "mix.color": return tl.value_type[e_value_type.MATERIAL_COLOR] ? [e_value.MIX_COLOR, 0] : null;
                case "mix.amount": return tl.value_type[e_value_type.MATERIAL_COLOR] ? [e_value.MIX_PERCENT, 0] : null;
                case "metallic": return tl.value_type[e_value_type.MATERIAL_SURFACE] ? [e_value.METALLIC, 0] : null;
                case "roughness": return tl.value_type[e_value_type.MATERIAL_SURFACE] ? [e_value.ROUGHNESS, 0] : null;
                case "emissive": return tl.value_type[e_value_type.MATERIAL_SURFACE] ? [e_value.EMISSIVE, 0] : null;
                case "subsurface.radius": return tl.value_type[e_value_type.MATERIAL_SUBSURFACE] ? [e_value.SUBSURFACE, 0] : null;
                case "subsurface.color": return tl.value_type[e_value_type.MATERIAL_SUBSURFACE] ? [e_value.SUBSURFACE_COLOR, 0] : null;
            }
            break;
        case "light":
            if (!tl.value_type[e_value_type.LIGHT]) return null;
            switch (channel)
            {
                case "strength": return tl.value_type[e_value_type.LIGHT] ? [e_value.LIGHT_STRENGTH, 0] : null;
                case "color": return tl.value_type[e_value_type.LIGHT] ? [e_value.LIGHT_COLOR, 0] : null;
            }
            break;
        case "environment":
            if (tl.type != e_tl_type.ENVIRONMENT || !tl.value_type[e_value_type.ENVIRONMENT]) return null;
            switch (channel)
            {
                case "sky.time": return [e_value.ENV_SKY_TIME, 0];
                case "sky.rotation": return [e_value.ENV_SKY_ROTATION, 0];
                case "sun.strength": return [e_value.ENV_SUNLIGHT_STRENGTH, 0];
                case "sun.specular": return [e_value.ENV_SUNLIGHT_SPECULAR_STRENGTH, 0];
                case "cloud.speed": return [e_value.ENV_SKY_CLOUDS_SPEED, 0];
                case "brightness": return [e_value.ENV_BRIGHTNESS, 0];
                case "fog.distance": return [e_value.ENV_FOG_DISTANCE, 0];
                case "fog.size": return [e_value.ENV_FOG_SIZE, 0];
                case "fog.height": return [e_value.ENV_FOG_HEIGHT, 0];
                case "wind.speed": return [e_value.ENV_WIND_SPEED, 0];
                case "wind.strength": return [e_value.ENV_WIND_STRENGTH, 0];
                case "wind.direction": return [e_value.ENV_WIND_DIRECTION, 0];
                case "texture.animation_speed": return [e_value.ENV_TEXTURE_ANI_SPEED, 0];
                case "sky.color": return [e_value.ENV_SKY_COLOR, 0];
                case "sun.color": return [e_value.ENV_SUNLIGHT_COLOR, 0];
                case "ambient.color": return [e_value.ENV_AMBIENT_COLOR, 0];
                case "cloud.color": return [e_value.ENV_SKY_CLOUDS_COLOR, 0];
                case "fog.color": return [e_value.ENV_FOG_COLOR, 0];
                case "night.color": return [e_value.ENV_NIGHT_COLOR, 0];
                case "water.color": return [e_value.ENV_WATER_COLOR, 0];
                case "fog.enabled": return [e_value.ENV_FOG_SHOW, 0];
                case "fog.custom_color": return [e_value.ENV_FOG_CUSTOM_COLOR, 0];
                case "cloud.enabled": return [e_value.ENV_SKY_CLOUDS_SHOW, 0];
                case "wind.enabled": return [e_value.ENV_WIND, 0];
            }
            break;
        case "camera-effect":
            if (tl.type != e_tl_type.CAMERA_EFFECT || plugin_sdk_effect(tl) != effect) return null;
            switch (effect)
            {
                case "fade":
                    switch (channel)
                    {
                        case "amount": return [e_value.MIX_PERCENT, 0];
                        case "color": return [e_value.MIX_COLOR, 0];
                    }
                    break;
                case "shake":
                    switch (channel)
                    {
                        case "mode": return [e_value.CAM_FX_SHAKE_MODE, 0];
                        case "seed": return [e_value.CAM_FX_SHAKE_SEED, 0];
                        case "strength.x": return [e_value.CAM_FX_SHAKE_STRENGTH_X, 0];
                        case "strength.y": return [e_value.CAM_FX_SHAKE_STRENGTH_Y, 0];
                        case "strength.z": return [e_value.CAM_FX_SHAKE_STRENGTH_Z, 0];
                        case "speed.x": return [e_value.CAM_FX_SHAKE_SPEED_X, 0];
                        case "speed.y": return [e_value.CAM_FX_SHAKE_SPEED_Y, 0];
                        case "speed.z": return [e_value.CAM_FX_SHAKE_SPEED_Z, 0];
                    }
                    break;
                case "dof":
                    switch (channel)
                    {
                        case "depth": return [e_value.CAM_FX_DOF_DEPTH, 0];
                        case "range": return [e_value.CAM_FX_DOF_RANGE, 0];
                        case "fade": return [e_value.CAM_FX_DOF_FADE_SIZE, 0];
                        case "blur": return [e_value.CAM_FX_DOF_BLUR_SIZE, 0];
                        case "ratio": return [e_value.CAM_FX_DOF_BLUR_RATIO, 0];
                    }
                    break;
                case "bloom":
                    switch (channel)
                    {
                        case "intensity": return [e_value.CAM_FX_BLOOM_INTENSITY, 0];
                        case "radius": return [e_value.CAM_FX_BLOOM_RADIUS, 0];
                        case "threshold": return [e_value.CAM_FX_BLOOM_THRESHOLD, 0];
                        case "transition": return [e_value.CAM_FX_BLOOM_TRANSITION, 0];
                        case "ratio": return [e_value.CAM_FX_BLOOM_RATIO, 0];
                        case "color": return [e_value.CAM_FX_BLOOM_BLEND, 0];
                    }
                    break;
                case "grain":
                    switch (channel)
                    {
                        case "strength": return [e_value.CAM_FX_GRAIN_STRENGTH, 0];
                        case "saturation": return [e_value.CAM_FX_GRAIN_SATURATION, 0];
                        case "size": return [e_value.CAM_FX_GRAIN_SIZE, 0];
                    }
                    break;
                case "vignette":
                    switch (channel)
                    {
                        case "strength": return [e_value.CAM_FX_VIGNETTE_STRENGTH, 0];
                        case "radius": return [e_value.CAM_FX_VIGNETTE_RADIUS, 0];
                        case "softness": return [e_value.CAM_FX_VIGNETTE_SOFTNESS, 0];
                        case "color": return [e_value.CAM_FX_VIGNETTE_COLOR, 0];
                    }
                    break;
                case "light-management":
                    switch (channel)
                    {
                        case "exposure": return [e_value.CAM_FX_EXPOSURE, 0];
                        case "gamma": return [e_value.CAM_FX_GAMMA, 0];
                    }
                    break;
                case "color-correction":
                    switch (channel)
                    {
                        case "brightness": return [e_value.CAM_FX_BRIGHTNESS, 0];
                        case "contrast": return [e_value.CAM_FX_CONTRAST, 0];
                        case "saturation": return [e_value.CAM_FX_SATURATION, 0];
                        case "vibrance": return [e_value.CAM_FX_VIBRANCE, 0];
                    }
                    break;
            }
            break;
    }
    return null;
}

function plugin_sdk_effect(tl)
{
    if (tl == null || !instance_exists(tl) || tl.type != e_tl_type.CAMERA_EFFECT)
        return "";
    switch (tl.camera_effect_type)
    {
        case e_cam_fx.FADE: return "fade";
        case e_cam_fx.SHAKE: return "shake";
        case e_cam_fx.DOF: return "dof";
        case e_cam_fx.BLOOM: return "bloom";
        case e_cam_fx.GRAIN: return "grain";
        case e_cam_fx.VIGNETTE: return "vignette";
        case e_cam_fx.LIGHT_MANAGEMENT: return "light-management";
        case e_cam_fx.COLOR_CORRECTION: return "color-correction";
    }
    return "";
}

/// SDK 6 — one explicitly selected, unlocked track only.
function plugin_sdk_context(tl)
{
    if (tl == null || !instance_exists(tl) || !tl.selected || tl.lock || app.tl_edit_amount != 1)
        return "";
    if (tl.type == e_tl_type.CAMERA)
        return "camera";
    if (tl.type == e_tl_type.ENVIRONMENT)
        return "environment";
    if (tl.type == e_tl_type.AUDIO_TRACK)
        return plugin_sdk_audio_key(tl) != null ? "audio" : "";
    if (tl.type == e_tl_type.CAMERA_EFFECT)
    {
        var effect = plugin_sdk_effect(tl);
        return effect == "" ? "" : "camera-effect:" + effect;
    }
    var context = "";
    if (tl.value_type[e_value_type.TRANSFORM])
        context += "timeline|";
    if (tl.value_type[e_value_type.MATERIAL])
        context += "material|";
    if (tl.value_type[e_value_type.LIGHT])
        context += "light|";
    if (physics_timeline_eligible(tl))
        context += "physics|";
    return context;
}

function plugin_sdk_has_keys(tl, first, last)
{
    for (var index = 0; index < ds_list_size(tl.keyframe_list); index++)
    {
        var pos = tl.keyframe_list[|index].position;
        if (pos >= first && pos <= last)
            return true;
    }
    return false;
}

function plugin_sdk_refresh(tl)
{
    if (tl != null && instance_exists(tl))
    {
        with (tl)
        {
            keyframe_value_cache_valid = false;
            update_matrix = true;
            tl_update_values();
        }
    }
    tl_update_matrix();
    tl_update_matrix(true);
    tl_update_length();
    if (setting_timeline_hide_nonanimated)
        tl_update_list();
    app_update_tl_edit();
    project_update_counts();
}

/// Apply/remove only the keyframes introduced by this command. Stable save IDs
/// keep all other references, keys, hierarchy, and textures intact.
function plugin_sdk_write_keys(tl, positions, rows)
{
    with (tl)
    {
        for (var index = 0; index < array_length(positions); index++)
        {
            var channels = rows[index];
            var kf = tl_keyframe_add(positions[index]);
            for (var channel = 0; channel < e_value.amount; channel++)
                kf.value[channel] = tl_value_find_save_id(channel, null, channels[channel]);
            kf.selected = false;
            kf.created = false;
            kf.edit = false;
        }
        animated = true;
    }
}

function plugin_sdk_restore_keys(tl, positions, before, wasanimated)
{
    with (tl)
    {
        // Destroy only exact positions owned by this history entry.
        for (var index = ds_list_size(keyframe_list) - 1; index >= 0; index--)
        {
            var kf = keyframe_list[|index];
            if (array_contains(positions, kf.position))
                with (kf) instance_destroy();
        }
        keyframe_current = null;
        keyframe_next = null;
        keyframe_prev = null;
        // Remaining keyframe selection must not point at a removed SDK frame.
        keyframe_select = null;
        keyframe_select_amount = 0;
        for (var index = 0; index < ds_list_size(keyframe_list); index++)
        {
            var remaining = keyframe_list[|index];
            if (remaining.selected)
            {
                keyframe_select = remaining;
                keyframe_select_amount++;
            }
        }
        animated = wasanimated;
        for (var channel = 0; channel < e_value.amount; channel++)
            value[channel] = tl_value_find_save_id(channel, null, before[channel]);
    }
}

function action_plugin_sdk_clip(tl = null, positions = null, rows = null, before = null)
{
    if (history_undo || history_redo)
    {
        var record = history_data;
        tl = save_id_find(record.sdk_timeline);
        if (tl == null || !instance_exists(tl))
            return 0;
        positions = record.sdk_positions;
        if (history_undo)
        {
            plugin_sdk_restore_keys(tl,positions,record.sdk_before,record.sdk_animated);
        }
        else
        {
            if (plugin_sdk_has_keys(tl, positions[0], positions[array_length(positions)-1]))
                return 0;
            plugin_sdk_write_keys(tl, positions, record.sdk_rows);
        }
    }
    else
    {
        var hobj = history_set(action_plugin_sdk_clip);
        hobj.sdk_timeline = save_id_get(tl);
        hobj.sdk_positions = positions;
        hobj.sdk_rows = rows;
        hobj.sdk_before = before;
        hobj.sdk_animated = tl.animated;
        plugin_sdk_write_keys(tl, positions, rows);
    }
    plugin_sdk_refresh(tl);
}

function action_plugin_sdk_physics(tl = null, profile = null)
{
    if (history_undo || history_redo)
    {
        var record = history_data;
        tl = save_id_find(record.sdk_physics_timeline);
        if (tl == null || !instance_exists(tl))
            return 0;
        tl.physics_settings = array_copy_1d(history_undo ? record.sdk_physics_before : record.sdk_physics_after);
    }
    else
    {
        var hobj = history_set(action_plugin_sdk_physics);
        hobj.sdk_physics_timeline = save_id_get(tl);
        hobj.sdk_physics_before = array_copy_1d(tl.physics_settings);
        hobj.sdk_physics_after = array_copy_1d(profile);
        tl.physics_settings = array_copy_1d(profile);
    }
    // Existing physics links are never changed; physics baking remains native/user-invoked.
    app_update_tl_edit();
    project_update_counts();
}

/// Validate all context, native channels and frame rows before writing history or a scene value.
function plugin_sdk_apply(tl, command, start)
{
    if (start < 0 || start > 1000000 || plugin_sdk_context(tl) == "")
        return "Select exactly one unlocked, compatible timeline track.";
    var target = command[?"target"];
    if (target == "physics")
    {
        if (!physics_timeline_eligible(tl))
            return "This track cannot participate in native physics.";
        var settings = command[?"settings"];
        if (!ds_list_valid(settings) || ds_list_size(settings) != 11)
            return "Invalid native physics profile.";
        var profile = [];
        for (var i = 0; i < 11; i++)
        {
            var setting = settings[|i];
            if (!is_real(setting) || physics_setting_clamp(i, setting) != setting)
                return "Physics setting is outside the engine limits.";
            profile[i] = setting;
        }
        if (profile[10] > min(900, floor(app.project_tempo * 30)))
            return "Bake range exceeds the native 30-second limit at this project tempo.";
        action_plugin_sdk_physics(tl, profile);
        return "";
    }

    var channels = command[?"channels"];
    var frames = command[?"frames"];
    var effect = command[?"effect"];
    var transition = command[?"transition"];
    if (target != "camera-effect" && effect != "")
        return "Effect selectors are only valid on camera effect tracks.";
    if (!ds_list_valid(channels) || !ds_list_valid(frames) || ds_list_size(channels) < 1 ||
        ds_list_size(channels) > 16 || ds_list_size(frames) < 1 || ds_list_size(frames) > 128)
        return "Invalid native clip size.";
    if (transition != "linear" && transition != "instant" && transition != "easeinoutquad" &&
        transition != "easeinoutcubic" && transition != "easeinoutsine")
        return "Invalid native transition.";
    var resolved = [];
    var used_channels = [];
    for (var i = 0; i < ds_list_size(channels); i++)
    {
        var field = plugin_sdk_channel(tl, target, effect, channels[|i]);
        if (field == null)
            return "This clip has channels that are not available on the selected track.";
        if (array_contains(used_channels, field[0]))
            return "Duplicate native clip channel.";
        array_add(used_channels, field[0]);
        // Do not fight look-at, parent/path drivers or a camera orbit.
        if (field[1] == 1 && (tl.value[e_value.POS_TARGET] != null || tl.value[e_value.ROT_TARGET] != null ||
            tl.value[e_value.PATH_OBJ] != null || (tl.type == e_tl_type.CAMERA && tl.value[e_value.CAM_ROTATE])))
            return "Remove position/rotation target or path constraints before applying this motion clip.";
        resolved[i] = field;
    }
    var before = [];
    for (var channel = 0; channel < e_value.amount; channel++)
        before[channel] = tl_value_get_save_id(channel, tl.value[channel]);
    var positions = [];
    var rows = [];
    var previous = -1;
    for (var i = 0; i < ds_list_size(frames); i++)
    {
        var row = frames[|i];
        if (!ds_list_valid(row) || ds_list_size(row) != array_length(resolved) + 1)
            return "Invalid clip row.";
        var offset = row[|0];
        if (!is_real(offset) || offset != round(offset) || offset < 0 || offset > 3600 ||
            offset <= previous || (i == 0 && offset != 0) || start + offset > 1000000)
            return "Invalid clip time range.";
        previous = offset;
        var values = array_copy_1d(before);
        values[e_value.TRANSITION] = transition;
        for (var col = 0; col < array_length(resolved); col++)
        {
            var field = resolved[col];
            var native_channel = field[0];
            var val = row[|col+1];
            if (!is_real(val))
                return "Invalid clip value.";
            if (field[1] == 1)
                val += tl.value[native_channel];
            if (field[1] == 2)
                val *= tl.value[native_channel];
            // The SDK parser already bounds contributions; native clamps further protect engine state.
            values[native_channel] = tl_value_clamp(native_channel, val);
        }
        positions[i] = start + offset;
        rows[i] = values;
    }
    if (plugin_sdk_has_keys(tl, start, start + previous))
        return "The clip overlaps existing keyframes. Choose an empty time interval.";
    action_plugin_sdk_clip(tl, positions, rows, before);
    return "";
}

/// Select a contribution and revalidate the editor context after the modal dialog.
function plugin_sdk_open(category = "", workspacekey = "")
{
    if (!is_cpp() || (app.window_state != "" && app.window_state != "startup" && app.window_state != "home_settings")) return 0;
    var original = app.tl_edit;
    var original_state = app.window_state;
    var editor = original_state == "";
    var track = editor ? plugin_sdk_context(original) : "";
    var context = editor ? "render|ui|tool|" + track : "ui";
    if (category != "")
    {
        if (category == "camera-effect") category += ":" + plugin_sdk_effect(original);
        if (string_pos(category + "|", context + "|") == 0) return 0;
        context = category;
    }
    if (editor) action_tl_play_break();
    var identity = track != "" ? save_id_get(original) : null;
    var audio = track == "audio" ? plugin_sdk_audio_key(original) : null;
    var audio_pos = audio != null ? audio.position : -1;
    var start = max(0,round(app.timeline_marker));
    var name = app.project_name;
    var epoch = sdk_project_epoch;
    plugin_sdk_runtime_snapshot();
    if (workspacekey != "" && !editor) return 0;
    var json = workspacekey == "" ? motionforge_plugin_choose(context,editor) : motionforge_plugin_workspace_run(context,workspacekey);
    if (json == "") return 0;
    var command = json_load_from_string(json,null);
    if (!ds_map_valid(command)) return 0;
    var target = command[?"target"], sdkFailure = "";
    if (editor && (sdk_project_epoch != epoch || app.window_state != original_state))
        sdkFailure = "Project context changed; reopen the command.";
    else if (target == "ui-reset") plugin_sdk_ui_release();
    else if (target == "ui") sdkFailure = plugin_sdk_ui_activate(command);
    else if (!editor || app.window_state != original_state || app.project_name != name)
        sdkFailure = "Project context changed; reopen the command.";
    else if (target == "render") sdkFailure = plugin_sdk_render_apply(command);
    else
    {
        var tl = identity != null ? save_id_find(identity) : null;
        if (tl == null || tl != original || tl != app.tl_edit || plugin_sdk_context(tl) == "" || start != max(0,round(app.timeline_marker)))
            sdkFailure = "Selection or playhead changed; reopen the command.";
        else if (target == "audio")
        {
            var key = plugin_sdk_audio_key(tl);
            if (key == null || key != audio || key.position != audio_pos) sdkFailure = "Audio keyframe changed; reopen the command.";
            else sdkFailure = plugin_sdk_audio_apply(tl,command);
        }
        else sdkFailure = plugin_sdk_apply(tl,command,start);
    }
    ds_map_destroy(command);
    if (sdkFailure != "") toast_new(e_toast.WARNING,sdkFailure);
    else if (target == "ui" || target == "ui-reset") toast_new(e_toast.INFO,"Application appearance updated.");
    else toast_new(e_toast.INFO,"Extension applied. Undo/Redo and native project saving are available.");
}

function plugin_sdk_button(category)
{
    if (!is_cpp()) return 0;
    if (category != "render")
    {
        var context = plugin_sdk_context(app.tl_edit);
        var filter = category == "camera-effect" ? category + ":" + plugin_sdk_effect(app.tl_edit) : category;
        if (context == "" || string_pos(filter + "|", context + "|") == 0) return 0;
    }
    tab_control_button_label();
    if (draw_button_label("home/extensions",dx,dy,dw,null,e_button.NORMAL)) plugin_sdk_open(category);
    tab_next();
}

function plugin_sdk_audio_key(tl)
{
    if (tl == null || !instance_exists(tl) || tl.type != e_tl_type.AUDIO_TRACK || tl.lock || tl.keyframe_select_amount != 1)
        return null;
    var key = tl.keyframe_select;
    if (key == null || !instance_exists(key) || !key.selected || key.value[e_value.SOUND_OBJ] == null)
        return null;
    for (var i = 0; i < ds_list_size(tl.keyframe_list); i++)
        if (tl.keyframe_list[|i] == key) return key;
    return null;
}

function action_plugin_sdk_audio(tl = null, pos = 0, before = null, after = null)
{
    if (history_undo || history_redo)
    {
        tl = save_id_find(history_data.sdk_audio_timeline);
        pos = history_data.sdk_audio_pos;
        after = history_undo ? history_data.sdk_audio_before : history_data.sdk_audio_after;
    }
    if (tl == null || !instance_exists(tl) || tl.type != e_tl_type.AUDIO_TRACK) return 0;
    var key = null;
    for (var i = 0; i < ds_list_size(tl.keyframe_list); i++)
        if (tl.keyframe_list[|i].position == pos) key = tl.keyframe_list[|i];
    if (key == null || !instance_exists(key)) return 0;
    if (!history_undo && !history_redo)
    {
        var record = history_set(action_plugin_sdk_audio);
        record.sdk_audio_timeline = save_id_get(tl);
        record.sdk_audio_pos = pos;
        record.sdk_audio_before = before;
        record.sdk_audio_after = after;
    }
    key.value[e_value.SOUND_VOLUME] = after[0];
    key.value[e_value.SOUND_PITCH] = after[1];
    plugin_sdk_refresh(tl);
}

function plugin_sdk_audio_apply(tl, command)
{
    var key = plugin_sdk_audio_key(tl);
    if (key == null) return "Select exactly one audio keyframe with a sound.";
    var fields = command[?"settings"];
    if (!ds_list_valid(fields) || ds_list_size(fields) < 1 || ds_list_size(fields) > 2) return "Invalid audio profile.";
    var before = [key.value[e_value.SOUND_VOLUME], key.value[e_value.SOUND_PITCH]];
    var after = array_copy_1d(before);
    var used = [];
    for (var i = 0; i < ds_list_size(fields); i++)
    {
        var pair = fields[|i];
        if (!ds_list_valid(pair) || ds_list_size(pair) != 2) return "Invalid audio field.";
        var name = pair[|0], val = pair[|1];
        if (!is_real(val) || array_contains(used,name)) return "Invalid audio value.";
        array_add(used,name);
        switch (name)
        {
            case "volume": if (val < 0 || val > 1) return "Invalid volume."; after[0] = val; break;
            case "pitch": if (val < .5 || val > 2) return "Invalid pitch."; after[1] = val; break;
            default: return "Unknown audio field.";
        }
    }
    action_plugin_sdk_audio(tl,key.position,before,after);
    return "";
}

function plugin_sdk_render_read(field)
{
    switch (field)
    {
        case "exposure": return project_render_exposure;
        case "gamma": return project_render_gamma;
        case "ssao_radius": return project_render_ssao_radius;
        case "ssao_power": return project_render_ssao_power;
        case "glow_radius": return project_render_glow_radius;
        case "glow_intensity": return project_render_glow_intensity;
        case "glint_speed": return project_render_glint_speed;
        case "glint_strength": return project_render_glint_strength;
        case "water_roughness": return project_render_water_roughness;
        case "water_wave_strength": return project_render_water_wave_strength;
        case "water_wave_speed": return project_render_water_wave_speed;
        case "water_wave_scale": return project_render_water_wave_scale;
        case "distance": return project_render_distance;
        case "ssao_color": return project_render_ssao_color;
        case "ssao_always_visible": return project_render_ssao_always_visible;
        case "material_maps": return project_render_material_maps;
        case "texture_filtering": return project_render_texture_filtering;
        case "transparent_block_texture_filtering": return project_render_transparent_block_texture_filtering;
        case "opaque_leaves": return project_render_opaque_leaves;
        case "liquid_animation": return project_render_liquid_animation;
        case "water_reflections": return project_render_water_reflections;
        case "texture_filtering_level": return project_render_texture_filtering_level;
        case "water_wave_detail": return project_render_water_wave_detail;
    }
    return null;
}

function plugin_sdk_render_write(field, val)
{
    switch (field)
    {
        case "exposure": project_render_exposure = val; break;
        case "gamma": project_render_gamma = val; break;
        case "ssao_radius": project_render_ssao_radius = val; break;
        case "ssao_power": project_render_ssao_power = val; break;
        case "glow_radius": project_render_glow_radius = val; break;
        case "glow_intensity": project_render_glow_intensity = val; break;
        case "glint_speed": project_render_glint_speed = val; break;
        case "glint_strength": project_render_glint_strength = val; break;
        case "water_roughness": project_render_water_roughness = val; break;
        case "water_wave_strength": project_render_water_wave_strength = val; break;
        case "water_wave_speed": project_render_water_wave_speed = val; break;
        case "water_wave_scale": project_render_water_wave_scale = val; break;
        case "distance": project_render_distance = val; break;
        case "ssao_color": project_render_ssao_color = val; break;
        case "ssao_always_visible": project_render_ssao_always_visible = val; break;
        case "material_maps": project_render_material_maps = val; break;
        case "texture_filtering": project_render_texture_filtering = val; break;
        case "transparent_block_texture_filtering": project_render_transparent_block_texture_filtering = val; break;
        case "opaque_leaves": project_render_opaque_leaves = val; break;
        case "liquid_animation": project_render_liquid_animation = val; break;
        case "water_reflections": project_render_water_reflections = val; break;
        case "texture_filtering_level": project_render_texture_filtering_level = val; break;
        case "water_wave_detail": project_render_water_wave_detail = val; break;
    }
}

function action_plugin_sdk_render(fields = null, before = null, after = null)
{
    if (history_undo || history_redo)
    {
        fields = history_data.sdk_render_fields;
        after = history_undo ? history_data.sdk_render_before : history_data.sdk_render_after;
    }
    else
    {
        var record = history_set(action_plugin_sdk_render);
        record.sdk_render_fields = fields;
        record.sdk_render_before = before;
        record.sdk_render_after = after;
    }
    for (var i = 0; i < array_length(fields); i++)
        plugin_sdk_render_write(fields[i],after[i]);
    texture_set_mipmap_level(project_render_texture_filtering_level);
    render_samples = -1;
    project_update_counts();
}

function plugin_sdk_render_value_valid(field, val)
{
    if (!is_real(val)) return false;
    switch (field)
    {
        case "exposure": return val >= 0.1 && val <= 16;
        case "gamma": return val >= 0.1 && val <= 5;
        case "ssao_radius": return val >= 0 && val <= 256;
        case "ssao_power": return val >= 0 && val <= 8;
        case "glow_radius": return val >= 0 && val <= 8;
        case "glow_intensity": return val >= 0 && val <= 8;
        case "glint_speed": return val >= 0 && val <= 8;
        case "glint_strength": return val >= 0 && val <= 8;
        case "water_roughness": return val >= 0 && val <= 1;
        case "water_wave_strength": return val >= 0 && val <= 1;
        case "water_wave_speed": return val >= 0 && val <= 8;
        case "water_wave_scale": return val >= 0.01 && val <= 8;
        case "distance": return val >= 1000 && val <= 50000;
        case "ssao_color": return val >= 0 && val <= 16777215 && val == round(val);
        case "ssao_always_visible": return val >= 0 && val <= 1 && val == round(val);
        case "material_maps": return val >= 0 && val <= 1 && val == round(val);
        case "texture_filtering": return val >= 0 && val <= 1 && val == round(val);
        case "transparent_block_texture_filtering": return val >= 0 && val <= 1 && val == round(val);
        case "opaque_leaves": return val >= 0 && val <= 1 && val == round(val);
        case "liquid_animation": return val >= 0 && val <= 1 && val == round(val);
        case "water_reflections": return val >= 0 && val <= 1 && val == round(val);
        case "texture_filtering_level": return val >= 0 && val <= 5 && val == round(val);
        case "water_wave_detail": return val >= 1 && val <= 8 && val == round(val);
    }
    return false;
}

function plugin_sdk_render_apply(command)
{
    var settings = command[?"settings"];
    if (!ds_list_valid(settings) || ds_list_size(settings) < 1 || ds_list_size(settings) > 23) return "Invalid render profile.";
    var fields = [], before = [], after = [];
    for (var i = 0; i < ds_list_size(settings); i++)
    {
        var pair = settings[|i];
        if (!ds_list_valid(pair) || ds_list_size(pair) != 2) return "Invalid render field.";
        var name = pair[|0], val = pair[|1], old = plugin_sdk_render_read(name);
        if (old == null || !plugin_sdk_render_value_valid(name,val) || array_contains(fields,name)) return "Unknown or duplicate render field.";
        array_add(fields,name);
        array_add(before,old);
        array_add(after,val);
    }
    action_plugin_sdk_render(fields,before,after);
    return "";
}

// Application-only appearance. Never serialize these overrides into a scene.
function plugin_sdk_ui_overlay()
{
    if (array_length(sdk_ui_palette) != 14) return 0;
    var p = sdk_ui_palette;
    c_accent = p[2]; c_level_top = p[3]; c_level_middle = p[4]; c_level_bottom = p[5];
    c_input_background = p[6]; c_toolbar = p[7]; c_text_main = p[8]; c_text_secondary = p[9];
    c_text_tertiary = p[10]; c_button_text = p[11]; c_border = p[12]; c_overlay = p[13];
    a_button_text = 1;
    interface_update_accent();
}

function plugin_sdk_ui_release()
{
    if (array_length(sdk_ui_palette) == 14 && sdk_ui_base_theme != null)
        setting_theme = sdk_ui_base_theme;
    sdk_ui_palette = [];
    sdk_ui_base_theme = null;
    interface_update_instant();
}

function plugin_sdk_ui_base_name()
{
    return sdk_ui_base_theme != null ? sdk_ui_base_theme.name : setting_theme.name;
}

function plugin_sdk_ui_activate(command)
{
    var palette = command[?"palette"];
    if (!ds_list_valid(palette) || ds_list_size(palette) != 14) return "Invalid UI palette.";
    var p = [];
    for (var i = 0; i < 14; i++)
    {
        var v = palette[|i];
        if (!is_real(v) || v != round(v) || v < 0 || v > (i == 0 ? 1 : (i == 1 ? 2 : 16777215)))
            return "Invalid UI role.";
        p[i] = v;
    }
    if (sdk_ui_base_theme == null) sdk_ui_base_theme = setting_theme;
    sdk_ui_palette = p;
    setting_theme = p[0] == 1 ? theme_darker : theme_light;
    interface_update_instant();
    plugin_sdk_ui_overlay();
    return "";
}

function plugin_sdk_sync_ui()
{
    if (!is_cpp()) return 0;
    var json = motionforge_plugin_ui_active();
    if (json == "") { plugin_sdk_ui_release(); return 0; }
    var command = json_load_from_string(json,null);
    if (ds_map_valid(command))
    {
        var sdkFailure = plugin_sdk_ui_activate(command);
        ds_map_destroy(command);
        if (sdkFailure != "") plugin_sdk_ui_release();
    }
    else plugin_sdk_ui_release();
}

// The SDK's existing emitter bridge is directly accessible without a theme pack.
function plugin_sdk_particle_extensions()
{
    if (!is_cpp() || window_state != "") return 0;
    action_tl_play_break();
    var epoch = sdk_project_epoch;
    plugin_sdk_runtime_snapshot();
    var file = motionforge_particle_preset();
    if (file != "" && epoch == sdk_project_epoch && window_state == "") asset_load(file);
}

function plugin_sdk_ui_tools()
{
    if (!is_cpp()) return 0;
    var current = window_state;
    var tool = motionforge_plugin_ui_menu();
    if (current != window_state) return 0;
    switch (tool)
    {
        case "home":
            if (window_state == "") action_tl_play_break();
            window_state = "startup";
            break;
        case "settings":
            if (window_state == "") action_tl_play_break();
            window_state = "home_settings";
            break;
        case "resume":
            if (project_name != "" || project_changed) window_state = "";
            break;
        case "extensions":
            if (window_state == "") action_tl_play_break();
            window_state = "home_extensions";
            home_marketplace_page = 0;
            motionforge_marketplace_refresh();
            break;
        case "particle":
            plugin_sdk_particle_extensions();
            break;
        case "render": if (window_state == "") plugin_sdk_open("render"); break;
        case "environment":
            if (window_state == "") { tab_show(properties,true); properties.environment.show = true; }
            break;
    }
}

/// SDK 6: host-owned project selection and an immutable, numeric context snapshot.
/// Plugins receive only public names and numeric values, never raw engine object IDs.
function plugin_sdk_manage_project()
{
    if (!is_cpp()) return 0;
    if (window_state == "") action_tl_play_break();
    var epoch = sdk_project_epoch;
    if (motionforge_plugin_project_manage() && epoch == sdk_project_epoch)
    {
        project_changed = true;
        plugin_sdk_sync_ui();
        toast_new(e_toast.INFO,"Project plugin selection updated. Save the project to keep it.");
    }
}

function plugin_sdk_runtime_rgb(value)
{
    return color_get_red(value)*65536+color_get_green(value)*256+color_get_blue(value);
}

function plugin_sdk_runtime_channel(tl,target,effect,channel,color)
{
    var field = plugin_sdk_channel(tl,target,effect,channel);
    if (field == null) return 0;
    var val = tl.value[field[0]];
    if (!is_real(val)) return 0;
    var prefix = "selected."+target+".";
    if (effect != "") prefix += effect+".";
    motionforge_plugin_context_set(prefix+channel,color ? plugin_sdk_runtime_rgb(val) : val);
}

function plugin_sdk_runtime_snapshot()
{
    if (!is_cpp()) return 0;
    motionforge_plugin_context_clear();
    motionforge_plugin_context_set("project.tempo",project_tempo);
    motionforge_plugin_context_set("project.frame",timeline_marker);
    motionforge_plugin_context_set("project.width",project_video_width);
    motionforge_plugin_context_set("project.height",project_video_height);
    motionforge_plugin_context_set("selection.count",tl_edit_amount);
    motionforge_plugin_context_set("render.exposure",project_render_exposure);
    motionforge_plugin_context_set("render.gamma",project_render_gamma);
    motionforge_plugin_context_set("render.ssao_radius",project_render_ssao_radius);
    motionforge_plugin_context_set("render.ssao_power",project_render_ssao_power);
    motionforge_plugin_context_set("render.glow_radius",project_render_glow_radius);
    motionforge_plugin_context_set("render.glow_intensity",project_render_glow_intensity);
    motionforge_plugin_context_set("render.glint_speed",project_render_glint_speed);
    motionforge_plugin_context_set("render.glint_strength",project_render_glint_strength);
    motionforge_plugin_context_set("render.water_roughness",project_render_water_roughness);
    motionforge_plugin_context_set("render.water_wave_strength",project_render_water_wave_strength);
    motionforge_plugin_context_set("render.water_wave_speed",project_render_water_wave_speed);
    motionforge_plugin_context_set("render.water_wave_scale",project_render_water_wave_scale);
    motionforge_plugin_context_set("render.distance",project_render_distance);
    motionforge_plugin_context_set("render.ssao_color",plugin_sdk_runtime_rgb(project_render_ssao_color));
    motionforge_plugin_context_set("render.ssao_always_visible",project_render_ssao_always_visible);
    motionforge_plugin_context_set("render.material_maps",project_render_material_maps);
    motionforge_plugin_context_set("render.texture_filtering",project_render_texture_filtering);
    motionforge_plugin_context_set("render.transparent_block_texture_filtering",project_render_transparent_block_texture_filtering);
    motionforge_plugin_context_set("render.opaque_leaves",project_render_opaque_leaves);
    motionforge_plugin_context_set("render.liquid_animation",project_render_liquid_animation);
    motionforge_plugin_context_set("render.water_reflections",project_render_water_reflections);
    motionforge_plugin_context_set("render.texture_filtering_level",project_render_texture_filtering_level);
    motionforge_plugin_context_set("render.water_wave_detail",project_render_water_wave_detail);
    var tl = tl_edit;
    if (plugin_sdk_context(tl) == "") return 0;
    plugin_sdk_runtime_channel(tl,"timeline","","position.x",false);
    plugin_sdk_runtime_channel(tl,"timeline","","rotation.x",false);
    plugin_sdk_runtime_channel(tl,"timeline","","position.y",false);
    plugin_sdk_runtime_channel(tl,"timeline","","rotation.y",false);
    plugin_sdk_runtime_channel(tl,"timeline","","position.z",false);
    plugin_sdk_runtime_channel(tl,"timeline","","rotation.z",false);
    plugin_sdk_runtime_channel(tl,"camera","","position.x",false);
    plugin_sdk_runtime_channel(tl,"camera","","rotation.x",false);
    plugin_sdk_runtime_channel(tl,"camera","","position.y",false);
    plugin_sdk_runtime_channel(tl,"camera","","rotation.y",false);
    plugin_sdk_runtime_channel(tl,"camera","","position.z",false);
    plugin_sdk_runtime_channel(tl,"camera","","rotation.z",false);
    plugin_sdk_runtime_channel(tl,"timeline","","scale.x",false);
    plugin_sdk_runtime_channel(tl,"timeline","","bend.x",false);
    plugin_sdk_runtime_channel(tl,"timeline","","scale.y",false);
    plugin_sdk_runtime_channel(tl,"timeline","","bend.y",false);
    plugin_sdk_runtime_channel(tl,"timeline","","scale.z",false);
    plugin_sdk_runtime_channel(tl,"timeline","","bend.z",false);
    plugin_sdk_runtime_channel(tl,"camera","","fov",false);
    plugin_sdk_runtime_channel(tl,"camera","","lens.squeeze",false);
    plugin_sdk_runtime_channel(tl,"material","","opacity",false);
    plugin_sdk_runtime_channel(tl,"material","","tint",true);
    plugin_sdk_runtime_channel(tl,"material","","mix.color",true);
    plugin_sdk_runtime_channel(tl,"material","","mix.amount",false);
    plugin_sdk_runtime_channel(tl,"material","","metallic",false);
    plugin_sdk_runtime_channel(tl,"material","","roughness",false);
    plugin_sdk_runtime_channel(tl,"material","","emissive",false);
    plugin_sdk_runtime_channel(tl,"material","","subsurface.radius",false);
    plugin_sdk_runtime_channel(tl,"material","","subsurface.color",true);
    plugin_sdk_runtime_channel(tl,"light","","strength",false);
    plugin_sdk_runtime_channel(tl,"light","","color",true);
    plugin_sdk_runtime_channel(tl,"camera-effect","fade","amount",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","fade","color",true);
    plugin_sdk_runtime_channel(tl,"camera-effect","shake","mode",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","shake","seed",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","shake","strength.x",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","shake","strength.y",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","shake","strength.z",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","shake","speed.x",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","shake","speed.y",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","shake","speed.z",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","dof","depth",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","dof","range",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","dof","fade",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","dof","blur",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","dof","ratio",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","bloom","intensity",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","bloom","radius",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","bloom","threshold",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","bloom","transition",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","bloom","ratio",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","bloom","color",true);
    plugin_sdk_runtime_channel(tl,"camera-effect","grain","strength",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","grain","saturation",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","grain","size",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","vignette","strength",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","vignette","radius",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","vignette","softness",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","vignette","color",true);
    plugin_sdk_runtime_channel(tl,"camera-effect","light-management","exposure",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","light-management","gamma",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","color-correction","brightness",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","color-correction","contrast",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","color-correction","saturation",false);
    plugin_sdk_runtime_channel(tl,"camera-effect","color-correction","vibrance",false);
    plugin_sdk_runtime_channel(tl,"environment","","sky.time",false);
    plugin_sdk_runtime_channel(tl,"environment","","sky.rotation",false);
    plugin_sdk_runtime_channel(tl,"environment","","sun.strength",false);
    plugin_sdk_runtime_channel(tl,"environment","","sun.specular",false);
    plugin_sdk_runtime_channel(tl,"environment","","cloud.speed",false);
    plugin_sdk_runtime_channel(tl,"environment","","brightness",false);
    plugin_sdk_runtime_channel(tl,"environment","","fog.distance",false);
    plugin_sdk_runtime_channel(tl,"environment","","fog.size",false);
    plugin_sdk_runtime_channel(tl,"environment","","fog.height",false);
    plugin_sdk_runtime_channel(tl,"environment","","wind.speed",false);
    plugin_sdk_runtime_channel(tl,"environment","","wind.strength",false);
    plugin_sdk_runtime_channel(tl,"environment","","wind.direction",false);
    plugin_sdk_runtime_channel(tl,"environment","","texture.animation_speed",false);
    plugin_sdk_runtime_channel(tl,"environment","","sky.color",true);
    plugin_sdk_runtime_channel(tl,"environment","","sun.color",true);
    plugin_sdk_runtime_channel(tl,"environment","","ambient.color",true);
    plugin_sdk_runtime_channel(tl,"environment","","cloud.color",true);
    plugin_sdk_runtime_channel(tl,"environment","","fog.color",true);
    plugin_sdk_runtime_channel(tl,"environment","","night.color",true);
    plugin_sdk_runtime_channel(tl,"environment","","water.color",true);
    plugin_sdk_runtime_channel(tl,"environment","","fog.enabled",false);
    plugin_sdk_runtime_channel(tl,"environment","","fog.custom_color",false);
    plugin_sdk_runtime_channel(tl,"environment","","cloud.enabled",false);
    plugin_sdk_runtime_channel(tl,"environment","","wind.enabled",false);
    if (physics_timeline_eligible(tl))
    {
        motionforge_plugin_context_set("selected.physics.mode",tl.physics_settings[0]);
        motionforge_plugin_context_set("selected.physics.shape",tl.physics_settings[1]);
        motionforge_plugin_context_set("selected.physics.mass",tl.physics_settings[2]);
        motionforge_plugin_context_set("selected.physics.bounce",tl.physics_settings[3]);
        motionforge_plugin_context_set("selected.physics.friction",tl.physics_settings[4]);
        motionforge_plugin_context_set("selected.physics.damping",tl.physics_settings[5]);
        motionforge_plugin_context_set("selected.physics.velocity.x",tl.physics_settings[6]);
        motionforge_plugin_context_set("selected.physics.velocity.y",tl.physics_settings[7]);
        motionforge_plugin_context_set("selected.physics.velocity.z",tl.physics_settings[8]);
        motionforge_plugin_context_set("selected.physics.gravity_scale",tl.physics_settings[9]);
        motionforge_plugin_context_set("selected.physics.bake_frames",tl.physics_settings[10]);
    }
    var key = plugin_sdk_audio_key(tl);
    if (key != null)
    {
        motionforge_plugin_context_set("selected.audio.volume",key.value[e_value.SOUND_VOLUME]);
        motionforge_plugin_context_set("selected.audio.pitch",key.value[e_value.SOUND_PITCH]);
    }
}

// Studio AI uses the existing native history and channel registry. Provider
// output is untrusted: only numeric properties of the captured selection can
// become keyframes, and only after the user reviews a complete response.
function ai_scene_properties()
{
    return [
        "timeline/position.x","timeline/position.y","timeline/position.z",
        "timeline/rotation.x","timeline/rotation.y","timeline/rotation.z",
        "timeline/scale.x","timeline/scale.y","timeline/scale.z",
        "timeline/bend.x","timeline/bend.y","timeline/bend.z",
        "camera/position.x","camera/position.y","camera/position.z",
        "camera/rotation.x","camera/rotation.y","camera/rotation.z",
        "camera/fov","camera/lens.squeeze","camera/tracking.distance","camera/tracking.height","camera/tracking.azimuth","camera/tracking.elevation",
        "material/opacity","material/mix.amount","material/metallic","material/roughness","material/emissive",
        "light/strength","environment/sky.time","environment/sky.rotation","environment/sun.strength","environment/sun.specular",
        "environment/cloud.speed","environment/brightness","environment/fog.distance","environment/fog.size","environment/fog.height",
        "environment/wind.speed","environment/wind.strength","environment/wind.direction","environment/texture.animation_speed",
        "camera-effect/amount","camera-effect/depth","camera-effect/range","camera-effect/fade","camera-effect/blur","camera-effect/ratio",
        "camera-effect/intensity","camera-effect/radius","camera-effect/threshold","camera-effect/transition",
        "camera-effect/strength","camera-effect/saturation","camera-effect/size","camera-effect/softness",
        "camera-effect/strength.x","camera-effect/strength.y","camera-effect/strength.z",
        "camera-effect/speed.x","camera-effect/speed.y","camera-effect/speed.z",
        "camera-effect/exposure","camera-effect/gamma","camera-effect/brightness","camera-effect/contrast","camera-effect/vibrance",
        "camera-effect/power","camera-effect/blur.amount","camera-effect/red.offset","camera-effect/green.offset","camera-effect/blue.offset",
        "camera-effect/zoom","camera-effect/distortion","camera-effect/noise","camera-effect/scanlines","camera-effect/chroma.shift"
    ];
}

// Lumi has native numeric channels independent of the existing SDK ABI.
function ai_scene_effect(tl)
{
    if (tl.type != e_tl_type.CAMERA_EFFECT) return "";
    switch (tl.camera_effect_type)
    {
        case e_cam_fx.LENS_DIRT: return "lens-dirt";
        case e_cam_fx.CA: return "chromatic-aberration";
        case e_cam_fx.DISTORT: return "lens-distortion";
        case e_cam_fx.VHS: return "vhs";
    }
    return plugin_sdk_effect(tl);
}

function ai_scene_kind(tl)
{
    if (tl.type == e_tl_type.CAMERA) return "camera";
    if (tl.type == e_tl_type.CAMERA_EFFECT) return "camera-effect";
    if (tl.type == e_tl_type.ENVIRONMENT) return "environment";
    if (tl.type == e_tl_type.MODEL_PART) return "bone/model part";
    if (tl.value_type[e_value_type.LIGHT]) return "light";
    return "model/track";
}

function ai_scene_channel(tl, prop)
{
    if (!array_contains(ai_scene_properties(), prop) || tl == null || !instance_exists(tl) || tl.lock || !tl.selected)
        return null;
    var sep = string_pos("/", prop);
    var category = string_copy(prop,1,sep-1);
    var channel = string_copy(prop,sep+1,string_length(prop)-sep);
    if (category == "camera" && tl.type == e_tl_type.CAMERA && tl.value[e_value.CAM_TRACK_ENABLED])
    {
        switch(channel)
        {
            case "tracking.distance": return [e_value.CAM_TRACK_DISTANCE,0];
            case "tracking.height": return [e_value.CAM_TRACK_HEIGHT,0];
            case "tracking.azimuth": return [e_value.CAM_TRACK_AZIMUTH,0];
            case "tracking.elevation": return [e_value.CAM_TRACK_ELEVATION,0];
        }
    }
    if (category == "camera-effect" && tl.type == e_tl_type.CAMERA_EFFECT)
    {
        switch (ai_scene_effect(tl))
        {
            case "lens-dirt":
                switch(channel)
                {
                    case "radius": return [e_value.CAM_FX_LENS_DIRT_RADIUS,0];
                    case "intensity": return [e_value.CAM_FX_LENS_DIRT_INTENSITY,0];
                    case "power": return [e_value.CAM_FX_LENS_DIRT_POWER,0];
                }
                break;
            case "chromatic-aberration":
                switch(channel)
                {
                    case "blur.amount": return [e_value.CAM_FX_CA_BLUR_AMOUNT,0];
                    case "red.offset": return [e_value.CAM_FX_CA_RED_OFFSET,0];
                    case "green.offset": return [e_value.CAM_FX_CA_GREEN_OFFSET,0];
                    case "blue.offset": return [e_value.CAM_FX_CA_BLUE_OFFSET,0];
                }
                break;
            case "lens-distortion":
                switch(channel)
                {
                    case "zoom": return [e_value.CAM_FX_DISTORT_ZOOM_AMOUNT,0];
                    case "amount": return [e_value.CAM_FX_DISTORT_AMOUNT,0];
                }
                break;
            case "vhs":
                switch(channel)
                {
                    case "distortion": return [e_value.CAM_FX_VHS_DISTORTION,0];
                    case "noise": return [e_value.CAM_FX_VHS_NOISE,0];
                    case "scanlines": return [e_value.CAM_FX_VHS_SCANLINES,0];
                    case "chroma.shift": return [e_value.CAM_FX_VHS_CHROMA_SHIFT,0];
                }
                break;
        }
    }
    var field = plugin_sdk_channel(tl,category,plugin_sdk_effect(tl),channel);
    if (field == null) return null;
    if (field[1] == 1 && (tl.value[e_value.POS_TARGET] != null || tl.value[e_value.ROT_TARGET] != null ||
        tl.value[e_value.PATH_OBJ] != null || (tl.type == e_tl_type.CAMERA && (tl.value[e_value.CAM_ROTATE] || tl.value[e_value.CAM_TRACK_ENABLED]))))
        return null;
    return field;
}

function ai_scene_bounded(prop,val)
{
    if (abs(val)>100000) return false;
    switch (prop)
    {
        case "timeline/scale.x": case "timeline/scale.y": case "timeline/scale.z":
            return val>=.0001 && val<=100;
        case "camera/fov": return val>=1 && val<=179;
        case "camera/lens.squeeze": return val>=.25 && val<=4;
        case "material/opacity": case "material/mix.amount": case "material/metallic": case "material/roughness":
            return val>=0 && val<=1;
        case "material/emissive": case "light/strength": case "environment/sun.strength": case "environment/sun.specular":
            return val>=0 && val<=100;
        case "camera-effect/size": return val>=1 && val<=10;
        case "camera-effect/radius": case "camera-effect/blur":
            return val>=0 && val<=10;
        case "camera-effect/gamma": return val>=.1 && val<=5;
        case "camera-effect/intensity": case "camera-effect/exposure":
            return val>=0 && val<=10;
        case "camera-effect/power": return val>=1 && val<=5;
        case "camera-effect/blur.amount": return val>=0 && val<=1;
        case "camera-effect/red.offset": case "camera-effect/green.offset": case "camera-effect/blue.offset":
            return abs(val)<=1;
        case "camera-effect/zoom": return val>=.1 && val<=10;
        case "camera-effect/distortion": case "camera-effect/noise": case "camera-effect/scanlines":
            return abs(val)<=1;
        case "camera-effect/chroma.shift": return abs(val)<=3;
    }
    return true;
}

function ai_scene_apply(command, selected)
{
    var edits = command[?"edits"];
    if (!ds_list_valid(edits) || ds_list_size(edits) < 1 || ds_list_size(edits) > 64)
        return "Invalid AI edit batch.";
    var plans = [], used = [], current = "", tl = null;
    var positions = [], rows = [], before = [], last = -1;
    for (var i = 0; i < ds_list_size(edits); i++)
    {
        var edit = edits[|i];
        if (!ds_map_valid(edit)) return "Invalid AI edit.";
        var target = edit[?"target"], frame = edit[?"frame"], prop = edit[?"property"], val = edit[?"value"];
        if (!is_string(target) || !array_contains(selected,target) || !is_string(prop) || !is_real(frame) ||
            frame != round(frame) || frame < 0 || frame > 1000000 || !is_real(val) || !ai_scene_bounded(prop,val))
            return "Edit is outside the selected scene or numeric bounds.";
        if (target != current)
        {
            if (tl != null)
            {
                if (plugin_sdk_has_keys(tl,positions[0],last)) return "AI edits overlap existing keyframes. Choose an empty frame interval.";
                array_add(plans,[tl,positions,rows,before],false);
            }
            tl = save_id_find(target);
            if (tl == null || !instance_exists(tl) || !tl.selected || tl.lock) return "Scene selection changed.";
            current = target;
            positions = []; rows = []; before = []; last = -1;
            for (var c = 0; c < e_value.amount; c++)
                before[c] = tl_value_get_save_id(c,tl.value[c]);
        }
        var field = ai_scene_channel(tl,prop);
        if (field == null) return "AI proposed a property unavailable on the selected track.";
        var key = target + "/" + string(frame) + "/" + string(field[0]);
        if (array_contains(used,key) || frame < last) return "Duplicate or unsorted AI edit.";
        array_add(used,key);
        if (frame != last)
        {
            var values = array_copy_1d(array_length(rows)>0 ? rows[array_length(rows)-1] : before);
            values[e_value.TRANSITION] = "linear";
            array_add(positions,frame);
            array_add(rows,values,false);
            last = frame;
        }
        var row = array_copy_1d(rows[array_length(rows)-1]);
        row[field[0]] = tl_value_clamp(field[0],val);
        rows[array_length(rows)-1] = row;
    }
    if (tl != null)
    {
        if (plugin_sdk_has_keys(tl,positions[0],last)) return "AI edits overlap existing keyframes. Choose an empty frame interval.";
        array_add(plans,[tl,positions,rows,before],false);
    }
    // Commit the complete batch to a single editor history record
    action_ai_batch(plans);
    return "";
}

function action_ai_batch(plans = null)
{
    var replay = history_undo || history_redo;
    if (replay) plans = history_data.lumi_batch;
    var targets = [];
    for (var i = 0; i < array_length(plans); i++)
    {
        var plan = plans[i];
        var tl = replay ? save_id_find(plan[0]) : plan[0];
        if (tl == null || !instance_exists(tl)) return 0;
        var positions = plan[1];
        if (history_redo && plugin_sdk_has_keys(tl,positions[0],positions[array_length(positions)-1])) return 0;
        array_add(targets,tl);
        if (!replay) plans[i] = [save_id_get(tl),positions,plan[2],plan[3],tl.animated];
    }
    if (!replay)
    {
        var hobj = history_set(action_ai_batch);
        hobj.lumi_batch = plans;
    }
    for (var i = 0; i < array_length(plans); i++)
    {
        var plan = plans[i];
        var tl = targets[i], positions = plan[1];
        if (history_undo)
        {
            var before = plan[3], wasanimated = plan[4];
            plugin_sdk_restore_keys(tl,positions,before,wasanimated);
        }
        else plugin_sdk_write_keys(tl,positions,plan[2]);
        plugin_sdk_refresh(tl);
    }
}

function action_motionforge_ai_chat()
{
    if (is_cpp() && window_state == "") motionforge_ai_chat("toggle");
}

function ai_editor_exchange()
{
    var epoch = sdk_project_epoch, marker = timeline_marker;
    var selected = [], snapshot = "[", props = ai_scene_properties();
    for (var i = 0; i < ds_list_size(project_timeline_list); i++)
    {
        var tl = project_timeline_list[|i];
        if (!tl.selected || tl.lock) continue;
        if (array_length(selected) >= 64) {motionforge_ai_chat("overflow"); return 0;}
        var identity = save_id_get(tl), properties = "";
        if (!is_string(identity) || identity == "") continue;
        for (var c = 0; c < array_length(props); c++)
        {
            var field = ai_scene_channel(tl,props[c]);
            if (field == null || !is_real(tl.value[field[0]])) continue;
            if (properties != "") properties += ",";
            properties += "\"" + props[c] + "\":" + string(tl.value[field[0]]);
        }
        if (properties == "") continue;
        if (array_length(selected)>0) snapshot += ",";
        array_add(selected,identity);
        var keypositions = "";
        for (var k = 0; k < min(128,ds_list_size(tl.keyframe_list)); k++)
        {
            if (k > 0) keypositions += ",";
            keypositions += string(tl.keyframe_list[|k].position);
        }
        var parentid = save_id_get(tl.parent);
        if (!is_string(parentid)) parentid = "";
        snapshot += "{\"id\":\"" + json_string_encode(identity) + "\",\"name\":\"" + json_string_encode(string_copy(tl.display_name,1,128)) +
            "\",\"parent\":\"" + json_string_encode(parentid) + "\",\"keys\":[" + keypositions + "],\"keyCount\":" + string(ds_list_size(tl.keyframe_list)) +
            ",\"frame\":" + string(marker) + ",\"kind\":\"" + ai_scene_kind(tl) + "\",\"effect\":\"" + ai_scene_effect(tl) + "\",\"properties\":{" + properties + "}}";
    }
    snapshot += "]";
    var renderer = "quick";
    if (view_main.renderer == e_renderer.STANDARD) renderer = "standard";
    if (view_main.renderer == e_renderer.REALISTIC) renderer = "realistic";
    var context = "{\"application\":\"MotionForge\",\"version\":\"" + json_string_encode(version_get()) +
        "\",\"format\":\"miproject\",\"duration\":" + string(timeline_length) +
        ",\"workspace\":\"Editor / Timeline\",\"project\":\"" + json_string_encode(string_copy(project_name,1,128)) +
        "\",\"frame\":" + string(marker) + ",\"tempo\":" + string(project_tempo) +
        ",\"width\":" + string(project_video_width) + ",\"height\":" + string(project_video_height) +
        ",\"renderer\":\"" + renderer + "\"}";
    var canundo = "false", revision = "";
    if (history_pos < history_amount)
    {
        var latest = history[history_pos];
        revision = string(latest.id);
        if (latest.script == action_ai_batch) canundo = "true";
    }
    var response = motionforge_ai_chat("{\"epoch\":" + string(epoch) + ",\"path\":\"" + json_string_encode(project_file) +
        "\",\"revision\":\"" + revision + "\",\"undo\":" + canundo + ",\"context\":" + context + ",\"tracks\":" + snapshot + "}");
    if (response == "") return 0;
    if (epoch != sdk_project_epoch || marker != timeline_marker || window_state != "" || timeline_playing)
    {motionforge_ai_chat("result:Pause playback and request a fresh preview."); return 0;}
    if (response == "undo")
    {
        if (canundo == "true") action_toolbar_undo();
        motionforge_ai_chat("result:Undo requested. Use editor Redo to restore.");
        return 0;
    }
    var command = json_load_from_string(response,null);
    if (!ds_map_valid(command)) {motionforge_ai_chat("result:Invalid batch."); return 0;}
    var result = ai_scene_apply(command,selected);
    ds_map_destroy(command);
    motionforge_ai_chat("result:" + (result == "" ? "Keyframes applied as one history action." : result));
}
