#include "Press.hpp"

void Press::update(bool pressing)
{
	pressingPrevUpdate = pressingCurrUpdate;
	pressingCurrUpdate = pressing;
	newlyPressed       =  pressingCurrUpdate && !pressingPrevUpdate;
	newlyReleased      = !pressingCurrUpdate &&  pressingPrevUpdate;
}