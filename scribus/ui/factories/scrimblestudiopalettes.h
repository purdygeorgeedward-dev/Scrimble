#ifndef SCRIMBLESTUDIOPALETTES_H
#define SCRIMBLESTUDIOPALETTES_H
#include <QColor>
#include <QString>
namespace ScrimbleStudioPalette
{
struct Spec { QColor chrome, field, ruler, pasteboard; };
inline Spec spec(const QString& key)
{
	// Flat pixel RGB samples from the owner's four interface screenshots.
	if (key == "studio2020")
		return { QColor("#545454"), QColor("#454545"), QColor("#212121"), QColor("#5d5d5d") };
	if (key == "studio2021")
		return { QColor("#4b474b"), QColor("#3d3c3e"), QColor("#201c20"), QColor("#b4b0b4") };
	if (key == "classicgray")
		return { QColor("#494949"), QColor("#393939"), QColor("#1f1f1f"), QColor("#606060") };
	return {};
}
inline QColor rulerColor(const QString& key, const QColor& fallback)
{
	const QColor color = spec(key).ruler;
	return color.isValid() ? color : fallback;
}
}
#endif
