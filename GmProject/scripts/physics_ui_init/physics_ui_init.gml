function physics_ui_init()
{
	tbx_physics = []
	for (var i = 0; i < 12; i++)
		array_add(tbx_physics, new_textbox_ndecimals())
	for (var i = 6; i <= 8; i++)
		tbx_physics[i].suffix = " /s"
	tbx_physics[2].suffix = " kg"
}

