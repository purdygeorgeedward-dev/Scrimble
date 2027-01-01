#ifndef SCRIMBLEPORTRAITGEOMETRY_H
#define SCRIMBLEPORTRAITGEOMETRY_H

#include <QRect>

namespace ScrimblePhone
{
// Android's top-level editor must fill portrait's available work area. The
// screen rect (not the editor or its keyboard-reduced available rect) decides
// orientation. An empty rect means to leave the existing landscape path alone.
inline QRect portraitWindowTarget(const QRect& screenRect, const QRect& availableRect)
{
	if (screenRect.isEmpty() || availableRect.isEmpty() || screenRect.width() >= screenRect.height())
		return QRect();
	return availableRect;
}
}

#endif
