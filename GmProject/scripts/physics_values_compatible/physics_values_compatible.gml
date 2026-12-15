/// @desc A baked position must not be overridden by another positional driver
function physics_values_compatible()
{
	return value[e_value.PATH_OBJ] = null && value[e_value.POS_TARGET] = null &&
		!value[e_value.MODIFIER_FRAMESKIP] &&
		!(value[e_value.MODIFIER_SHAKE] && value[e_value.MODIFIER_SHAKE_POSITION])
}
