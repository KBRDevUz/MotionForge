/// Native timeline editing helpers shared by animation and camera commands.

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

