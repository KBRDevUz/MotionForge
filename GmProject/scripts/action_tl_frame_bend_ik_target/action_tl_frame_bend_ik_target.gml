/// action_tl_frame_bend_ik_target(target)
function action_tl_frame_bend_ik_target(target)
{
    if (!ik_selection_target_valid(target))
    {
        toast_new(e_toast.WARNING, "Bend IK target must be outside the selected joint hierarchy.")
        return 0
    }
	tl_value_set_start(action_tl_frame_bend_ik_target, false)
	tl_value_set(e_value.BEND_IK_TARGET, target, false)
	tl_value_set_done()
}
