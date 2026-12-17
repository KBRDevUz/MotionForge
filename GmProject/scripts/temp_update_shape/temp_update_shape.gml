function temp_update_shape()
{
	if (shape_vbuffer)
		vbuffer_destroy(shape_vbuffer)
	
	var shapetype, rad, thflip, tvflip, tex1, tex2;
	shapetype = (id = app.bench_settings ? shape_type : type - e_temp_type.CUBE)
	if (shapetype = e_shape_type.SPHERE && shape_profile >= e_shape_type.TORUS)
        shapetype = shape_profile
    rad = 8
	
	// Set texture
	thflip = negate(shape_tex_hmirror)
	tvflip = negate(shape_tex_vmirror)
	if (shape_invert)
		thflip *= -1
	
	tex1 = point2D(shape_tex_hoffset, shape_tex_voffset)
	tex2 = point2D(shape_tex_hoffset + shape_tex_hrepeat, shape_tex_voffset + shape_tex_vrepeat)
	
	if (thflip < 0)
	{
		tex1[X] = 1.0 - tex1[X]
		tex2[X] = 1.0 - tex2[X]
	}
	if (tvflip < 0)
	{
		tex1[Y] = 1.0 - tex1[Y]
		tex2[Y] = 1.0 - tex2[Y]
	}
	
	switch (shapetype)
	{
		case e_shape_type.SURFACE:
			shape_vbuffer = vbuffer_create_surface(rad, tex1, tex2, shape_invert)
			break
		
		case e_shape_type.CUBE:
			shape_vbuffer = vbuffer_create_cube(rad, tex1, tex2, thflip, tvflip, shape_invert, shape_tex_mapped)
			break
		
		case e_shape_type.CONE:
			shape_vbuffer = vbuffer_create_cone(rad, tex1, tex2, thflip, tvflip, shape_detail, shape_smooth, shape_closed, shape_invert, shape_tex_mapped)
			break
		
		case e_shape_type.CYLINDER:
			shape_vbuffer = vbuffer_create_cylinder(rad, tex1, tex2, thflip, tvflip, shape_detail, shape_smooth, shape_closed, shape_invert, shape_tex_mapped)
			break
		
        case e_shape_type.TORUS:
        case e_shape_type.CAPSULE:
            shape_vbuffer = vbuffer_create_profile(shapetype, rad, tex1, tex2, shape_detail, shape_smooth, shape_invert, shape_profile_ratio)
            break

		case e_shape_type.SPHERE:
			shape_vbuffer = vbuffer_create_sphere(rad, tex1, tex2, shape_detail, shape_smooth, shape_invert)
			break
	}
}

// Extended shapes share the sphere's existing renderer, transforms and timeline type.
function shape_base_template(profile)
{
    return profile >= e_shape_type.TORUS ? e_temp_type.SPHERE : e_temp_type.CUBE + profile
}

function shape_display_name(profile)
{
    if (profile = e_shape_type.TORUS) return "Torus";
    if (profile = e_shape_type.CAPSULE) return "Capsule";
    return text_get("type/" + tl_type_name_list[|e_tl_type.CUBE + profile])
}

// Return native position and analytic normal; shapes fit the native 16-unit bounds.
function shape_profile_point(profile, u, v, rad, ratio)
{
    var theta = u * 2 * pi;
    var rr, zz, nr, nz;
    if (profile = e_shape_type.TORUS)
    {
        var tube = rad * clamp(ratio, .05, .48);
        var angle = v * 2 * pi;
        nr = cos(angle)
        nz = sin(angle)
        rr = rad - tube + tube * nr
        zz = tube * nz
    }
    else
    {
        var cap = rad * (1 - clamp(ratio, .05, .9));
        var half = rad - cap;
        if (v < .25)
        {
            var angle = -pi / 2 + v * 2 * pi;
            nr = cos(angle)
            nz = sin(angle)
            zz = -half + cap * nz
        }
        else if (v > .75)
        {
            var angle = (v - .75) * 2 * pi;
            nr = cos(angle)
            nz = sin(angle)
            zz = half + cap * nz
        }
        else
        {
            nr = 1
            nz = 0
            zz = lerp(-half, half, (v - .25) * 2)
        }
        rr = cap * nr
    }
    return [sin(theta) * rr, -cos(theta) * rr, zz, sin(theta) * nr, -cos(theta) * nr, nz]
}

function vbuffer_create_profile(profile, rad, tex1, tex2, detail, smooth, invert, ratio)
{
    var sides = clamp(round(detail), 8, 128);
    var rings = clamp(round(sides / 8) * 4, 8, 64);
    vbuffer_start()
    for (var i = 0; i < sides; i++)
    {
        var u0 = i / sides, u1 = (i + 1) / sides;
        for (var j = 0; j < rings; j++)
        {
            var v0 = j / rings, v1 = (j + 1) / rings;
            var a = shape_profile_point(profile, u0, v0, rad, ratio);
            var b = shape_profile_point(profile, u1, v0, rad, ratio);
            var c = shape_profile_point(profile, u1, v1, rad, ratio);
            var d = shape_profile_point(profile, u0, v1, rad, ratio);
            var unitnormal = vec3_normalize(vec3(a[3]+b[3]+c[3]+d[3], a[4]+b[4]+c[4]+d[4], a[5]+b[5]+c[5]+d[5]));
            var normal = [unitnormal[X], unitnormal[Y], unitnormal[Z]];
            var texa = [lerp(tex1[X], tex2[X], u0), lerp(tex2[Y], tex1[Y], v0)];
            var texb = [lerp(tex1[X], tex2[X], u1), texa[1]];
            var texc = [texb[0], lerp(tex2[Y], tex1[Y], v1)];
            var texd = [texa[0], texc[1]];
            if (profile = e_shape_type.TORUS || j > 0)
                shape_profile_triangle(a,b,c,texa,texb,texc,normal,smooth,invert)
            if (profile = e_shape_type.TORUS || j < rings - 1)
                shape_profile_triangle(a,c,d,texa,texc,texd,normal,smooth,invert)
        }
    }
    return vbuffer_done()
}

function shape_profile_triangle(a,b,c,ta,tb,tc,n,smooth,invert)
{
    shape_profile_vertex(a,ta,n,smooth,invert)
    if (invert)
    {
        shape_profile_vertex(c,tc,n,smooth,invert)
        shape_profile_vertex(b,tb,n,smooth,invert)
    }
    else
    {
        shape_profile_vertex(b,tb,n,smooth,invert)
        shape_profile_vertex(c,tc,n,smooth,invert)
    }
}
function shape_profile_vertex(p,t,n,smooth,invert)
{
    var sign = invert ? -1 : 1;
    vertex_add_real(p[0], p[1], p[2], sign * (smooth ? p[3] : n[X]), sign * (smooth ? p[4] : n[Y]), sign * (smooth ? p[5] : n[Z]), t[0], t[1])
}

