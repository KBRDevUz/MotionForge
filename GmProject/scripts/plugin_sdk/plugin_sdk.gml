/// SDK 2 public names are resolved to explicit native channels; never accept enum IDs from a plugin.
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

/// SDK 2 — one explicitly selected, unlocked track only.
function plugin_sdk_context(tl)
{
    if (tl == null || !instance_exists(tl) || !tl.selected || tl.lock || app.tl_edit_amount != 1)
        return "";
    if (tl.type == e_tl_type.CAMERA)
        return "camera";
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
                animated = record.sdk_animated;
                for (var channel = 0; channel < e_value.amount; channel++)
                    value[channel] = tl_value_find_save_id(channel, null, record.sdk_before[channel]);
            }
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

/// Open the native catalog for the selected track. Never executes plugin code.
function plugin_sdk_open(category = "")
{
    if (!is_cpp() || app.window_state != "")
        return 0;
    var original = app.tl_edit;
    var context = plugin_sdk_context(original);
    if (context == "")
    {
        toast_new(e_toast.WARNING, "Extensions: select exactly one unlocked, compatible timeline track.");
        return 0;
    }
    if (category != "")
    {
        if (category == "camera-effect") category += ":" + plugin_sdk_effect(original);
        if (string_pos(category + "|", context + "|") == 0)
            return 0;
        context = category;
    }
    action_tl_play_break();
    var identity = save_id_get(original);
    var start = max(0, round(app.timeline_marker));
    var json = motionforge_plugin_choose(context);
    if (json == "")
        return 0;
    // A dialog may process native events. Revalidate target, selection and playhead before mutation.
    var tl = save_id_find(identity);
    if (tl != original || tl != app.tl_edit || plugin_sdk_context(tl) == "" || start != max(0, round(app.timeline_marker)))
    {
        toast_new(e_toast.WARNING, "Extensions: selection or playhead changed; reopen the command.");
        return 0;
    }
    var command = json_load_from_string(json, null);
    if (!ds_map_valid(command))
    {
        toast_new(e_toast.WARNING, "Extensions: invalid native command.");
        return 0;
    }
    var error = plugin_sdk_apply(tl, command, start);
    ds_map_destroy(command);
    if (error != "")
        toast_new(e_toast.WARNING, error);
    else
        toast_new(e_toast.INFO, "Extension applied. Undo/Redo and normal project saving are available.");
}

/// Contextual entry points share the exact same validator and transaction.
function plugin_sdk_button(category)
{
    if (!is_cpp())
        return 0;
    var context = plugin_sdk_context(app.tl_edit);
    var filter = category == "camera-effect" ? category + ":" + plugin_sdk_effect(app.tl_edit) : category;
    if (context == "" || string_pos(filter + "|", context + "|") == 0)
        return 0;
    tab_control_button_label();
    if (draw_button_label("home/extensions", dx, dy, dw, null, e_button.NORMAL))
        plugin_sdk_open(category);
    tab_next();
}
