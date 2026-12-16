function version_get()
{
	if (is_cpp())
		return motionforge_version()
	return "MotionForge development"
}
