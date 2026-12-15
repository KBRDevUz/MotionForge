/// @arg [startup]

function project_recovery_open(startup = false)
{
	if (!is_cpp() || benchmark_mode)
		return false
	var fn = motionforge_recovery_choose(startup);
	if (fn = "")
		return false
	if (!action_toolbar_open(fn))
		return false
	window_state = ""
	return true
}
