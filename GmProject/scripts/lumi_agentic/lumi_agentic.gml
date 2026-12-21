/// Resolve Lumi property names against the actual timeline channel flags.
function ai_scene_mapped_channel(tl, category, effect, channel)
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
                case "strength": return [e_value.LIGHT_STRENGTH, 0];
                case "range": return [e_value.LIGHT_RANGE, 0];
                case "size": return [e_value.LIGHT_SIZE, 0];
                case "fade": return [e_value.LIGHT_FADE_SIZE, 0];
                case "specular": return [e_value.LIGHT_SPECULAR_STRENGTH, 0];
                case "spot.cone": return tl.value_type[e_value_type.SPOTLIGHT] ? [e_value.LIGHT_SPOT_RADIUS, 0] : null;
                case "spot.sharpness": return tl.value_type[e_value_type.SPOTLIGHT] ? [e_value.LIGHT_SPOT_SHARPNESS, 0] : null;
                case "color": return tl.value_type[e_value_type.LIGHT] ? [e_value.LIGHT_COLOR, 0] : null;
            }
            break;
        case "rig":
            // Native two-segment IK is available only on authored bendable parts.
            if (tl.type != e_tl_type.MODEL_PART || !tl.value_type[e_value_type.TRANSFORM_BEND] ||
                tl.model_part == null || !tl.model_part.ik_supported || tl.value[e_value.IK_TARGET] == null ||
                !instance_exists(tl.value[e_value.IK_TARGET])) return null;
            switch (channel)
            {
                case "ik.blend": return [e_value.IK_BLEND, 0];
                case "ik.pole_offset":
                    return tl.value[e_value.IK_TARGET_ANGLE] != null && instance_exists(tl.value[e_value.IK_TARGET_ANGLE]) ? [e_value.IK_ANGLE_OFFSET, 0] : null;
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
            if (tl.type != e_tl_type.CAMERA_EFFECT || ai_scene_mapped_effect(tl) != effect) return null;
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

function ai_scene_mapped_effect(tl)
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

function ai_scene_has_keys(tl, first, last)
{
    for (var index = 0; index < ds_list_size(tl.keyframe_list); index++)
    {
        var pos = tl.keyframe_list[|index].position;
        if (pos >= first && pos <= last)
            return true;
    }
    return false;
}

function ai_scene_refresh(tl)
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
function ai_scene_write_keys(tl, positions, rows)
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

function action_ai_scene_clip(tl = null, positions = null, rows = null, before = null)
{
    if (history_undo || history_redo)
    {
        var record = history_data;
        tl = save_id_find(record.lumi_timeline);
        if (tl == null || !instance_exists(tl))
            return 0;
        positions = record.lumi_positions;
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
                // Remaining keyframe selection must not point at a removed AI keyframe.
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
                animated = record.lumi_animated;
                for (var channel = 0; channel < e_value.amount; channel++)
                    value[channel] = tl_value_find_save_id(channel, null, record.lumi_before[channel]);
            }
        }
        else
        {
            if (ai_scene_has_keys(tl, positions[0], positions[array_length(positions)-1]))
                return 0;
            ai_scene_write_keys(tl, positions, record.lumi_rows);
        }
    }
    else
    {
        var hobj = history_set(action_ai_scene_clip);
        hobj.lumi_timeline = save_id_get(tl);
        hobj.lumi_positions = positions;
        hobj.lumi_rows = rows;
        hobj.lumi_before = before;
        hobj.lumi_animated = tl.animated;
        ai_scene_write_keys(tl, positions, rows);
    }
    ai_scene_refresh(tl);
}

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
        "material/opacity","material/mix.amount","material/metallic","material/roughness","material/emissive","material/subsurface.radius",
        "rig/ik.blend","rig/ik.pole_offset",
        "light/strength","light/range","light/size","light/fade","light/specular","light/spot.cone","light/spot.sharpness","environment/sky.time","environment/sky.rotation","environment/sun.strength","environment/sun.specular",
        "environment/cloud.speed","environment/brightness","environment/fog.distance","environment/fog.size","environment/fog.height",
        "environment/wind.speed","environment/wind.strength","environment/wind.direction","environment/texture.animation_speed",
        "environment/snow.wind.mode","environment/snow.wind.direction","environment/snow.wind.speed",
        "camera-effect/amount","camera-effect/depth","camera-effect/range","camera-effect/fade","camera-effect/blur","camera-effect/ratio",
        "camera-effect/intensity","camera-effect/radius","camera-effect/threshold","camera-effect/transition",
        "camera-effect/strength","camera-effect/saturation","camera-effect/size","camera-effect/softness",
        "camera-effect/strength.x","camera-effect/strength.y","camera-effect/strength.z",
        "camera-effect/speed.x","camera-effect/speed.y","camera-effect/speed.z",
        "camera-effect/exposure","camera-effect/gamma","camera-effect/brightness","camera-effect/contrast","camera-effect/vibrance",
        "camera-effect/power","camera-effect/blur.amount","camera-effect/red.offset","camera-effect/green.offset","camera-effect/blue.offset",
        "camera-effect/zoom","camera-effect/distortion","camera-effect/noise","camera-effect/scanlines","camera-effect/chroma.shift",
        "camera-effect/frost.opacity","camera-effect/frost.opening"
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
        case e_cam_fx.FROZEN_GLASS: return "frozen-glass";
    }
    return ai_scene_mapped_effect(tl);
}

function ai_scene_kind(tl)
{
    if (tl.type == e_tl_type.CAMERA) return "camera";
    if (tl.type == e_tl_type.CAMERA_EFFECT) return "camera-effect";
    if (tl.type == e_tl_type.ENVIRONMENT) return "environment";
    if (tl.value_type[e_value_type.LIGHT]) return "light";
    if (tl.type == e_tl_type.MODEL || tl.type == e_tl_type.CHARACTER) return "model";
    if (tl.type == e_tl_type.MODEL_PART) return "model-part";
    if (tl.type == e_tl_type.AUDIO_TRACK) return "audio";
    return "model/track";
}

function ai_scene_channel(tl, prop, readonly = false)
{
    if (!array_contains(ai_scene_properties(), prop) || tl == null || !instance_exists(tl) || (tl.lock && !readonly))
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
    if (category == "environment" && tl.type == e_tl_type.ENVIRONMENT)
    {
        switch(channel)
        {
            case "snow.wind.mode": return [e_value.ENV_SNOW_WIND_MODE,0];
            case "snow.wind.direction": return [e_value.ENV_SNOW_WIND_DIRECTION,0];
            case "snow.wind.speed": return [e_value.ENV_SNOW_WIND_SPEED,0];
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
            case "frozen-glass":
                switch(channel)
                {
                    case "frost.opacity": return [e_value.CAM_FX_FROST_OPACITY,0];
                    case "frost.opening": return [e_value.CAM_FX_FROST_OPENING,0];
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
    var field = ai_scene_mapped_channel(tl,category,ai_scene_mapped_effect(tl),channel);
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
        case "timeline/bend.x": case "timeline/bend.y": case "timeline/bend.z": return abs(val)<=180;
        case "camera/fov": return val>=1 && val<=170;
        case "rig/ik.blend": case "light/fade": case "light/spot.sharpness": return val>=0 && val<=1;
        case "rig/ik.pole_offset": return abs(val)<=3600;
        case "light/range": return val>=1.01 && val<=100000;
        case "light/spot.cone": return val>=1 && val<=150;
        case "light/size": case "light/specular": case "material/subsurface.radius": return val>=0 && val<=1000;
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
        case "environment/snow.wind.mode": return val>=0 && val<=2 && val==round(val);
        case "environment/snow.wind.direction": return val>=0 && val<360;
        case "environment/snow.wind.speed": return val>=0 && val<=64;
        case "camera-effect/frost.opacity": return val>=0 && val<=1;
        case "camera-effect/frost.opening": return val>=1 && val<=2;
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
            frame != frame || abs(frame * 10 - round(frame * 10)) > 0.000001 || frame < 0 || frame > 1000000 || !is_real(val) || !ai_scene_bounded(prop,val))
            return "Edit is outside the selected scene or numeric bounds (use 0.1 frame increments).";
        frame = round(frame * 10) / 10;
        if (target != current)
        {
            if (tl != null)
            {
                if (ai_scene_has_keys(tl,positions[0],last)) return "AI edits overlap existing keyframes. Choose an empty frame interval.";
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
        if (ai_scene_has_keys(tl,positions[0],last)) return "AI edits overlap existing keyframes. Choose an empty frame interval.";
        array_add(plans,[tl,positions,rows,before],false);
    }
    // No changes occur until every target, channel and interval has passed.
    for (var i = 0; i < array_length(plans); i++)
    {
        var plan = plans[i];
        action_ai_scene_clip(plan[0],plan[1],plan[2],plan[3]);
    }
    return "";
}

function action_motionforge_ai_chat()
{
    if (!is_cpp() || window_state != "") return 0;
    motionforge_ai_chat("");
}

function ai_scene_key_range(tl, frame)
{
    var total = ds_list_size(tl.keyframe_list), left = 0, right = total;
    while (left < right)
    {
        var mid = floor((left+right)/2);
        if (tl.keyframe_list[|mid].position < frame)
            left = mid + 1
        else
            right = mid
    }
    var previous = left > 0 ? string(tl.keyframe_list[|left-1].position) : "null";
    var next = left < total ? string(tl.keyframe_list[|left].position) : "null";
    var exact = left < total && tl.keyframe_list[|left].position = frame;
    if (exact)
    {
        previous = string(frame)
        next = left+1 < total ? string(tl.keyframe_list[|left+1].position) : "null"
    }
    return "{\"count\":"+string(total)+",\"previous\":"+previous+",\"next\":"+next+",\"atPlayhead\":"+cinematic_json_bool(exact)+"}"
}

function ai_scene_director_range(frame)
{
    var out = "null";
    for (var i = ds_list_size(timeline_marker_list)-1; i >= 0; i--)
    {
        var mark = timeline_marker_list[|i];
        if (mark.shot_length > 0 && mark.shot_camera_id != "" && frame >= mark.pos && frame < mark.pos+mark.shot_length)
        {
            var cam = save_id_find(mark.shot_camera_id);
            if (cam != null && cam.object_index = obj_timeline && cam.type = e_tl_type.CAMERA)
                out = "{\"start\":"+string(mark.pos)+",\"endExclusive\":"+string(mark.pos+mark.shot_length)+"}"
            break
        }
    }
    // Only numeric range metadata, never unselected camera names or IDs.
    return out
}

function ai_panel_tick()
{
    var epoch = lumi_project_epoch, marker = timeline_marker;
    var selected = [], snapshot = "[", props = ai_scene_properties(), count = 0;
    // Prioritize editable selections; offer remaining tracks as explicit read-only attachments.
    for (var pass = 0; pass < 2 && count < 256; pass++)
    for (var i = 0; i < ds_list_size(project_timeline_list); i++)
    {
        var tl = project_timeline_list[|i];
        if ((pass == 0 && !tl.selected) || (pass == 1 && tl.selected)) continue;
        if (count >= 256) break;
        var identity = save_id_get(tl), properties = "";
        if (!is_string(identity) || identity == "") continue;
        for (var c = 0; c < array_length(props); c++)
        {
            var field = ai_scene_channel(tl,props[c],true);
            if (field == null || !is_real(tl.value[field[0]])) continue;
            if (properties != "") properties += ",";
            properties += "\"" + props[c] + "\":" + string(tl.value[field[0]]);
        }
        // A locked or non-editable track may be attached for context, not edited.
        var canedit = tl.selected && !tl.lock && properties != "";
        var modelroot = "", parentid = "";
        if (tl.part_of != null && instance_exists(tl.part_of))
            modelroot = save_id_get(tl.part_of);
        else if (tl.type == e_tl_type.MODEL || tl.type == e_tl_type.CHARACTER)
            modelroot = identity;
        if (tl.parent != null && tl.parent != app && instance_exists(tl.parent))
            parentid = save_id_get(tl.parent);
        if (!is_string(modelroot)) modelroot = "";
        if (!is_string(parentid)) parentid = "";
        if (count > 0) snapshot += ",";
        count++;
        if (canedit) array_add(selected,identity);
        // Imported facial rigs often have blank display names but real,
        // authored part names. Expose those names without guessing channels.
        var partname = tl.type = e_tl_type.MODEL_PART ? tl.model_part_name : "";
        if (!is_string(partname)) partname = "";
        var label = tl.display_name;
        if (!is_string(label) || label = "") label = partname;
        if (label = "") label = identity;
        var characterattach = canedit && character_head_for(tl) != null;
        var assetclip = canedit && tl_edit_amount = 1 && tl_edit = tl && asset_clip_target_for(tl) != null;
        var characterid = tl.type = e_tl_type.FOLDER && character_preset_valid(tl.character_preset_id) ? tl.character_preset_id : "";
        snapshot += "{\"id\":\"" + json_string_encode(identity) + "\",\"name\":\"" + json_string_encode(string_copy(label,1,128)) +
            "\",\"modelPartName\":\"" + json_string_encode(string_copy(partname,1,128)) +
            "\",\"selected\":" + (canedit ? "true" : "false") + ",\"characterAttach\":" + (characterattach ? "true" : "false") + ",\"assetClipTarget\":" + (assetclip ? "true" : "false") + ",\"characterPresetId\":\"" + json_string_encode(characterid) + "\",\"modelRoot\":\"" + json_string_encode(modelroot) + "\",\"parentId\":\"" + json_string_encode(parentid) + "\",\"frame\":" + string(marker) + ",\"kind\":\"" + ai_scene_kind(tl) + "\",\"effect\":\"" + ai_scene_effect(tl) + "\",\"keyframeRange\":" + ai_scene_key_range(tl,marker) + ",\"properties\":{" + properties + "}}";
    }
    snapshot += "]";
    var renderer = "quick";
    if (view_main.renderer == e_renderer.STANDARD) renderer = "standard";
    if (view_main.renderer == e_renderer.REALISTIC) renderer = "realistic";
    var editable = (window_busy = "" && popup_current = null && !timeline_playing);
    var context = "{\"editable\":" + (editable ? "true" : "false") + ",\"application\":\"MotionForge\",\"version\":\"" + json_string_encode(version_get()) +
        "\",\"workspace\":\"Editor / Timeline\",\"project\":\"" + json_string_encode(string_copy(project_name,1,128)) +
        "\",\"epoch\":" + string(epoch) + ",\"frame\":" + string(marker) + ",\"tempo\":" + string(project_tempo) +
        ",\"width\":" + string(project_video_width) + ",\"height\":" + string(project_video_height) +
        ",\"renderer\":\"" + renderer + "\",\"durationFrames\":" + string(timeline_length) +
        ",\"directorRange\":" + ai_scene_director_range(marker) + ",\"nativeWeather\":" + cinematic_json_bool(env_weather_native) +
        ",\"weatherMode\":" + cinematic_json_text(env_weather) + ",\"weatherIntensity\":" + string(env_weather_intensity) +
        ",\"snowWind\":{\"mode\":"+string(env_snow_wind_mode)+",\"direction\":"+string(env_snow_wind_direction)+",\"speed\":"+string(env_snow_wind_speed)+"}}";
    var response = motionforge_ai_panel_poll("{\"context\":" + context + ",\"tracks\":" + snapshot + "}");
    if (response == "") return 0;
    if (!editable || epoch != lumi_project_epoch || marker != timeline_marker || window_state != "")
    {toast_new(e_toast.WARNING,"Project or playhead changed. AI edits discarded."); return 0;}
    var command = json_load_from_string(response,null);
    if (!ds_map_valid(command)) {toast_new(e_toast.WARNING,"AI returned an invalid batch."); return 0;}
    // A separately reviewed catalog action uses the same project import,
    // recovery checkpoint and Undo/Redo pipeline as Character Studio.
    if (ds_map_exists(command,"characterPreset") || ds_map_exists(command,"characterMotion") || ds_map_exists(command,"attachTo"))
    {
        var issue = "Invalid character action.";
        if (ds_map_exists(command,"characterPreset") && !ds_map_exists(command,"characterMotion") && !ds_map_exists(command,"edits"))
        {
            var preset = command[?"characterPreset"], attachid = "";
            var kind = is_string(preset) ? motionforge_asset_preset_kind(preset) : "";
            var valid = kind != "";
            if (ds_map_exists(command,"attachTo"))
            {
                attachid = command[?"attachTo"];
                valid = valid && is_string(attachid) && attachid != "" && array_contains(selected,attachid) &&
                    (kind = "clip" ? asset_clip_target_for(save_id_find(attachid)) != null : character_head_for(save_id_find(attachid)) != null)
            }
            if (valid && (kind != "clip" || attachid != ""))
                issue = character_preset_import(preset,attachid)
        }
        else if (ds_map_exists(command,"characterMotion") && !ds_map_exists(command,"characterPreset") &&
            !ds_map_exists(command,"attachTo") && !ds_map_exists(command,"edits"))
        {
            var motion = command[?"characterMotion"];
            if (ds_map_valid(motion))
            {
                var target = motion[?"target"];
                if (is_string(target) && array_contains(selected,target))
                {
                    var group = save_id_find(target);
                    if (group != null && character_rig_for(group) = group)
                        issue = character_motion_apply(group,motion[?"clip"],motion[?"frames"],motion[?"strength"],
                            value_get_real(motion[?"slot"],-1))
                }
            }
        }
        ds_map_destroy(command)
        if (issue != "") toast_new(e_toast.WARNING,issue);
        else toast_new(e_toast.INFO,"Character action applied. Undo is available.");
        return 0
    }
    var result = ai_scene_apply(command,selected);
    ds_map_destroy(command);
    if (result != "") toast_new(e_toast.WARNING,result);
    else toast_new(e_toast.INFO,"Lumi Agentic keyframes added. Undo each affected track in history.");
}

