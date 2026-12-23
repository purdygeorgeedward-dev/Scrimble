/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimbletoolicons.cpp - toolbox icons in InDesign's style (ANDROID PORT 2026-12-23)
 ***************************************************************************/

#include "scrimbletoolicons.h"

#include <QHash>
#include <QPainter>
#include <QPixmap>
#include <QSvgRenderer>

#include "ui/scrimbleworkspace.h"

namespace
{
	// SVG drawing for each tool, on a 24 x 24 square. INK is replaced by the workspace's text colour.
	// Lines are 1.6 wide with sharp corners unless the shape says otherwise.
	struct Drawing { const char* name; const char* body; };

	const Drawing drawings[] = {
		// Selection: solid arrow
		{ "toolsSelect", R"svg(<path d="M6 2.5 L6 19 L10.2 15.3 L13 21.5 L15.9 20.2 L13.1 14.2 L18.8 14 Z" fill="INK" stroke="none"/>)svg" },
		// Direct Selection: hollow arrow
		{ "toolsEditContents", R"svg(<path d="M6 2.5 L6 19 L10.2 15.3 L13 21.5 L15.9 20.2 L13.1 14.2 L18.8 14 Z" fill="#ffffff"/>)svg" },
		// Type: serif T
		{ "toolsInsertTextFrame", R"svg(<path d="M3.5 3.5 H20.5 V9 H19 C18.7 6.7 17.4 5.9 15.2 5.9 H13.5 V18 C13.5 19.1 14.1 19.5 15.8 19.6 V21 H8.2 V19.6 C9.9 19.5 10.5 19.1 10.5 18 V5.9 H8.8 C6.6 5.9 5.3 6.7 5 9 H3.5 Z" fill="INK" stroke="none"/>)svg" },
		// Story editor: a page of text
		{ "toolsEditWithStoryEditor", R"svg(<rect x="4.5" y="3" width="15" height="18"/><path d="M7.5 7.5 H16.5 M7.5 11 H16.5 M7.5 14.5 H16.5 M7.5 18 H12.5"/>)svg" },
		// Line
		{ "toolsInsertLine", R"svg(<path d="M4 20 L20 4" stroke-width="1.8"/>)svg" },
		// Pen: a nib with its collar
		{ "toolsInsertBezier", R"svg(<path d="M3.5 20.5 L6.5 10.5 L12.8 7.8 L16.2 11.2 L13.5 17.5 Z"/><path d="M3.5 20.5 L9.2 14.8"/><circle cx="10.4" cy="13.6" r="1.7"/><path d="M13.2 5.2 L15.7 2.7 L21.3 8.3 L18.8 10.8 Z" fill="INK"/>)svg" },
		// Pencil
		{ "toolsInsertFreehandLine", R"svg(<path d="M3.5 20.5 L5 15.5 L16.5 4 L20 7.5 L8.5 19 Z"/><path d="M14.2 6.3 L17.7 9.8 M5 15.5 L8.5 19"/><path d="M3.5 20.5 L4.3 17.9 L6.1 19.7 Z" fill="INK"/>)svg" },
		// Calligraphic line: a broad-nib stroke
		{ "toolsInsertCalligraphicLine", R"svg(<path d="M3.5 17.5 C7 8 10.5 20 13 13.5 C14.8 8.8 17 7 19.8 4.5 L21 7.3 C18.3 9.4 17 11.3 15.7 14.5 C12.3 22.5 8.3 12.5 6 20 Z" fill="INK" stroke="none"/>)svg" },
		// Rectangle frame: a box with an X
		{ "toolsInsertImageFrame", R"svg(<rect x="3.5" y="4.5" width="17" height="15"/><path d="M3.5 4.5 L20.5 19.5 M20.5 4.5 L3.5 19.5" stroke-width="1.2"/>)svg" },
		// Render frame: a box with a sum sign
		{ "toolsInsertRenderFrame", R"svg(<rect x="3.5" y="4.5" width="17" height="15"/><path d="M15.5 8 H8.5 L12.8 12 L8.5 16 H15.5"/>)svg" },
		// Rectangle
		{ "toolsInsertShape", R"svg(<rect x="3.5" y="5" width="17" height="14" stroke-width="1.8"/>)svg" },
		// Arc
		{ "toolsInsertArc", R"svg(<path d="M5 19.5 V4.5 C13.5 4.5 20 11 20 19.5 Z"/>)svg" },
		// Polygon
		{ "toolsInsertPolygon", R"svg(<path d="M12 3 L20 7.5 V16.5 L12 21 L4 16.5 V7.5 Z"/>)svg" },
		// Spiral
		{ "toolsInsertSpiral", R"svg(<path d="M12 12 C12 10.4 14.6 10.4 14.6 12.6 C14.6 15.6 9.4 15.6 9.4 11.6 C9.4 7.2 17.6 7 17.6 12.6 C17.6 19.4 6 19.6 6 11.4 C6 3.8 20 3 20.8 12"/>)svg" },
		// Table
		{ "toolsInsertTable", R"svg(<rect x="3.5" y="4.5" width="17" height="15"/><path d="M3.5 9.5 H20.5 M3.5 14.5 H20.5 M9.2 4.5 V19.5 M14.8 4.5 V19.5" stroke-width="1.2"/>)svg" },
		// Thread text frames
		{ "toolsLinkTextFrame", R"svg(<rect x="3" y="3" width="9" height="9"/><rect x="12" y="12" width="9" height="9"/><path d="M12 6 H16.5 V11"/><path d="M14 9.2 L16.5 12 L19 9.2 Z" fill="INK"/>)svg" },
		// Unthread text frames
		{ "toolsUnlinkTextFrame", R"svg(<rect x="3" y="3" width="9" height="9"/><rect x="12" y="12" width="9" height="9"/><path d="M15 4 L20 9 M20 4 L15 9" stroke-width="2"/>)svg" },
		// Rotate
		{ "toolsRotate", R"svg(<path d="M19.5 12 A7.5 7.5 0 1 1 15.7 5.5"/><path d="M14.4 2.3 L19.4 6 L14 8.6 Z" fill="INK" stroke="none"/><rect x="10" y="10" width="4" height="4" fill="INK" stroke="none"/>)svg" },
		// Eyedropper
		{ "toolsEyeDropper", R"svg(<path d="M3.5 20.5 L4.5 16.5 L12.5 8.5 L15.5 11.5 L7.5 19.5 Z"/><path d="M11 6.5 L17.5 13 L19 11.5 L17.7 10.2 C21 8.5 21.8 6 20 4 C18 2.2 15.5 3 13.8 6.3 L12.5 5 Z" fill="INK" stroke="none"/>)svg" },
		// Copy properties: one box's look taken to another
		{ "toolsCopyProperties", R"svg(<rect x="3" y="3" width="9" height="9" fill="INK"/><rect x="12" y="12" width="9" height="9"/><path d="M14 6 H18 V10"/><path d="M15.7 8.8 L18 11.5 L20.3 8.8 Z" fill="INK"/>)svg" },
		// Measure: a slanted ruler
		{ "toolsMeasurements", R"svg(<g transform="rotate(-45 12 12)"><rect x="2.5" y="8.5" width="19" height="7"/><path d="M5.5 8.5 V12.5 M8.5 8.5 V11 M11.5 8.5 V12.5 M14.5 8.5 V11 M17.5 8.5 V12.5" stroke-width="1.2"/></g>)svg" },
		// Zoom
		{ "toolsZoom", R"svg(<circle cx="10" cy="10" r="6.5" stroke-width="1.8"/><path d="M14.8 14.8 L20.8 20.8" stroke-width="2.8"/>)svg" },
		// Undo
		{ "undo", R"svg(<path d="M9 4.5 L4 9.5 L9 14.5"/><path d="M4 9.5 H14.5 C18 9.5 20.3 11.8 20.3 14.8 C20.3 17.8 18 20 14.5 20 H10"/>)svg" },
		// Toolbox settings: three sliders
		{ "options", R"svg(<path d="M3.5 6 H20.5 M3.5 12 H20.5 M3.5 18 H20.5"/><circle cx="9" cy="6" r="2.2" fill="#ffffff"/><circle cx="15.5" cy="12" r="2.2" fill="#ffffff"/><circle cx="8" cy="18" r="2.2" fill="#ffffff"/>)svg" },
	};

	QIcon render(const char* body)
	{
		const QString ink = ScrimbleWorkspace::textColor().name(QColor::HexRgb);
		QString svg = QStringLiteral("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"24\" height=\"24\" viewBox=\"0 0 24 24\">"
									 "<g fill=\"none\" stroke=\"INK\" stroke-width=\"1.6\" stroke-linejoin=\"miter\" stroke-linecap=\"butt\">");
		svg += QString::fromLatin1(body);
		svg += QStringLiteral("</g></svg>");
		svg.replace(QLatin1String("INK"), ink);
		QSvgRenderer renderer(svg.toUtf8());
		// Drawn large; QIcon scales it down to the icon size the user picked, sharp on dense screens.
		QPixmap pix(192, 192);
		pix.fill(Qt::transparent);
		QPainter painter(&pix);
		painter.setRenderHint(QPainter::Antialiasing, true);
		renderer.render(&painter);
		painter.end();
		return QIcon(pix);
	}
}

namespace ScrimbleToolIcons
{

QIcon icon(const QString& name)
{
	static QHash<QString, QIcon> cache;
	const auto it = cache.constFind(name);
	if (it != cache.constEnd())
		return it.value();
	QIcon result;
	for (const Drawing& drawing : drawings)
	{
		if (name == QLatin1String(drawing.name))
		{
			result = render(drawing.body);
			break;
		}
	}
	cache.insert(name, result);
	return result;
}

} // namespace ScrimbleToolIcons
