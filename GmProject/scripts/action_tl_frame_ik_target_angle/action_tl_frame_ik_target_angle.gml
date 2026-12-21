function action_tl_frame_ik_target_angle(target)
{
    if (!ik_selection_target_valid(target))
    {
        toast_new(e_toast.WARNING, "IK target must be outside the selected joint hierarchy.")
        return 0
    }
	tl_value_set_start(action_tl_frame_ik_target_angle, false)
	tl_value_set(e_value.IK_TARGET_ANGLE, target, false)
	tl_value_set_done()
}

