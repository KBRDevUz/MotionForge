function physics_setting_clamp(index, value)
{
	switch (index)
	{
		case 0: return clamp(round(value), 0, 2)
		case 1: return clamp(round(value), 0, 5)
		case 2: return clamp(value, 0.001, 100000)
		case 3: return clamp(value, 0, 1)
		case 4: return clamp(value, 0, 2)
		case 5: return clamp(value, 0, 10)
		case 6:
		case 7:
		case 8: return clamp(value, -10000, 10000)
		case 9: return clamp(value, 0, 10)
		case 10: return clamp(round(value), 1, 900)
		case 11: return clamp(round(value), 0, 900)
        case 12:
        case 13: return clamp(value, 0, 1)
        case 14: return clamp(round(value), 0, 1)
        case 15:
        case 16:
        case 17: return clamp(value, -10000, 10000)
	}
	return 0
}


