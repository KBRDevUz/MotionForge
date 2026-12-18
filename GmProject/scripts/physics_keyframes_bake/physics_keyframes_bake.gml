/// @desc Merge sampled physics positions with original keys, retaining fractional and out-of-range keys
function physics_keyframes_bake(before, positions, offset, start, frames, additive = false)
{
	var oldentries, entries, cursor;
	oldentries = before[2]
	entries = []
	cursor = 0

	for (var frame = 0; frame <= frames; frame++)
	{
		var time = start + frame;
		while (cursor < array_length(oldentries) && oldentries[cursor][0] < time)
		{
			var oldrecord = oldentries[cursor];
			if (oldrecord[0] >= start)
				oldrecord = physics_bake_record(oldrecord[0], start, positions, offset, oldrecord[1], additive)
			if (oldrecord = null)
				return null
			array_add(entries, oldrecord)
			cursor++
		}

		var selected = false;
		if (cursor < array_length(oldentries) && oldentries[cursor][0] = time)
		{
			selected = oldentries[cursor][1]
			cursor++
		}
		var record = physics_bake_record(time, start, positions, offset, selected, additive);
		if (record = null)
			return null
		array_add(entries, record)
	}
	while (cursor < array_length(oldentries))
	{
		array_add(entries, oldentries[cursor])
		cursor++
	}
	return [ true, before[1], entries ]
}

