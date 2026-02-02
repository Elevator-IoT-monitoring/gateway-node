#pragma once

struct Press
{
	bool pressingPrevUpdate = false;
	bool pressingCurrUpdate = false;
	bool newlyPressed       = false;
	bool newlyReleased      = false;

	void update(bool pressing);
};