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
#include <QByteArray>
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
		// { "toolsSelect", R"svg(<path d="M6 2.5 L6 19 L10.2 15.3 L13 21.5 L15.9 20.2 L13.1 14.2 L18.8 14 Z" fill="INK" stroke="none"/>)svg" },
		// ANDROID PORT 2026-12-24: Selection: Krimble Shape Select arrow (drawn by Timothee Giet for Krita, CC BY-SA 4.0)
		{ "toolsSelect", R"svg(<g transform="translate(3 3) scale(0.5625)" fill="INK" stroke="none" stroke-width="1"><g transform="translate(-.375 .036)"><path style="fill:INK;fill-opacity:1;fill-rule:evenodd;stroke:none;stroke-width:1px;stroke-linecap:butt;stroke-linejoin:miter;stroke-opacity:1" d="M6.375 27.964v-28l19 20h-11z"/><path d="m21.375 29.964-5 2-6-15 5-2" style="fill:INK;fill-opacity:1;stroke:none;stroke-width:1px;stroke-linecap:butt;stroke-linejoin:miter;stroke-opacity:1"/></g></g>)svg" },
		// Direct Selection: hollow arrow
		// { "toolsEditContents", R"svg(<path d="M6 2.5 L6 19 L10.2 15.3 L13 21.5 L15.9 20.2 L13.1 14.2 L18.8 14 Z" fill="#ffffff"/>)svg" },
		// SCRIMBLE 2026-12-24: hollow on the dark theme too (a white fill would look like Selection's solid arrow).
		{ "toolsEditContents", R"svg(<path d="M6 2.5 L6 19 L10.2 15.3 L13 21.5 L15.9 20.2 L13.1 14.2 L18.8 14 Z" fill="none"/>)svg" },
		// Type: serif T
		// { "toolsInsertTextFrame", R"svg(<path d="M3.5 3.5 H20.5 V9 H19 C18.7 6.7 17.4 5.9 15.2 5.9 H13.5 V18 C13.5 19.1 14.1 19.5 15.8 19.6 V21 H8.2 V19.6 C9.9 19.5 10.5 19.1 10.5 18 V5.9 H8.8 C6.6 5.9 5.3 6.7 5 9 H3.5 Z" fill="INK" stroke="none"/>)svg" },
		// ANDROID PORT 2026-12-24: Type: Krimble Text tool
		{ "toolsInsertTextFrame", R"svg(<g transform="translate(12 12) scale(1.4) translate(-8 -8)" fill="INK" stroke="none" stroke-width="1"><g stroke="INK" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round" fill="none"><path d="M3.2 4 V2.4 H12.8 V4 M8 2.4 V13.6 M5.8 13.6 H10.2"/></g></g>)svg" },
		// Story editor: a page of text
		{ "toolsEditWithStoryEditor", R"svg(<rect x="4.5" y="3" width="15" height="18"/><path d="M7.5 7.5 H16.5 M7.5 11 H16.5 M7.5 14.5 H16.5 M7.5 18 H12.5"/>)svg" },
		// Line
		// { "toolsInsertLine", R"svg(<path d="M4 20 L20 4" stroke-width="1.8"/>)svg" },
		// ANDROID PORT 2026-12-24: Line: Krimble Line tool
		{ "toolsInsertLine", R"svg(<g transform="translate(12 12) scale(1.4) translate(-8 -8)" fill="INK" stroke="none" stroke-width="1"><g stroke="INK" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round" fill="none"><path d="M3 13 L13 3"/><circle cx="3" cy="13" r="0.6" fill="INK"/><circle cx="13" cy="3" r="0.6" fill="INK"/></g></g>)svg" },
		// Pen: a nib with its collar
		// { "toolsInsertBezier", R"svg(<path d="M3.5 20.5 L6.5 10.5 L12.8 7.8 L16.2 11.2 L13.5 17.5 Z"/><path d="M3.5 20.5 L9.2 14.8"/><circle cx="10.4" cy="13.6" r="1.7"/><path d="M13.2 5.2 L15.7 2.7 L21.3 8.3 L18.8 10.8 Z" fill="INK"/>)svg" },
		// ANDROID PORT 2026-12-24: Pen: Krimble Bezier Curve tool
		{ "toolsInsertBezier", R"svg(<g transform="translate(12 12) scale(1.3) translate(-8 -8)" fill="INK" stroke="none" stroke-width="1"><g transform="rotate(-40 8 8.5)" fill="INK" stroke="none"><path fill-rule="evenodd" stroke="INK" stroke-width="0.5" stroke-linejoin="round" d="M8 16.3 L6.3 12 C4.8 10.1 3.4 8.5 3.5 6.8 C3.6 5.2 4.8 4.1 6.1 3.6 H9.9 C11.2 4.1 12.4 5.2 12.5 6.8 C12.6 8.5 11.2 10.1 9.7 12 Z M7.35 16.6 V9.3 H8.65 V16.6 Z M8 6.2 a1.25 1.25 0 1 0 0.001 0 Z"/><rect x="5.9" y="0.8" width="4.2" height="1.8" rx="0.6"/></g></g>)svg" },
		// Pencil
		{ "toolsInsertFreehandLine", R"svg(<path d="M3.5 20.5 L5 15.5 L16.5 4 L20 7.5 L8.5 19 Z"/><path d="M14.2 6.3 L17.7 9.8 M5 15.5 L8.5 19"/><path d="M3.5 20.5 L4.3 17.9 L6.1 19.7 Z" fill="INK"/>)svg" },
		// Calligraphic line: a broad-nib stroke
		{ "toolsInsertCalligraphicLine", R"svg(<path d="M3.5 17.5 C7 8 10.5 20 13 13.5 C14.8 8.8 17 7 19.8 4.5 L21 7.3 C18.3 9.4 17 11.3 15.7 14.5 C12.3 22.5 8.3 12.5 6 20 Z" fill="INK" stroke="none"/>)svg" },
		// Rectangle frame: a box with an X
		{ "toolsInsertImageFrame", R"svg(<rect x="3.5" y="4.5" width="17" height="15"/><path d="M3.5 4.5 L20.5 19.5 M20.5 4.5 L3.5 19.5" stroke-width="1.2"/>)svg" },
		// Render frame: a box with a sum sign
		{ "toolsInsertRenderFrame", R"svg(<rect x="3.5" y="4.5" width="17" height="15"/><path d="M15.5 8 H8.5 L12.8 12 L8.5 16 H15.5"/>)svg" },
		// Rectangle
		// { "toolsInsertShape", R"svg(<rect x="3.5" y="5" width="17" height="14" stroke-width="1.8"/>)svg" },
		// ANDROID PORT 2026-12-24: Rectangle: Krimble Rectangle tool
		{ "toolsInsertShape", R"svg(<g transform="translate(12 12) scale(1.35) translate(-8 -8)" fill="INK" stroke="none" stroke-width="1"><g stroke="INK" stroke-width="1.5" stroke-linecap="butt" stroke-linejoin="miter" fill="none"><rect x="2.2" y="3.4" width="11.6" height="9.2" rx="0"/></g></g>)svg" },
		// Arc
		{ "toolsInsertArc", R"svg(<path d="M5 19.5 V4.5 C13.5 4.5 20 11 20 19.5 Z"/>)svg" },
		// Polygon
		// { "toolsInsertPolygon", R"svg(<path d="M12 3 L20 7.5 V16.5 L12 21 L4 16.5 V7.5 Z"/>)svg" },
		// ANDROID PORT 2026-12-24: Polygon: Krimble Polygon tool
		{ "toolsInsertPolygon", R"svg(<g transform="translate(12 12) scale(1.4) translate(-8 -8)" fill="INK" stroke="none" stroke-width="1"><g stroke="INK" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round" fill="none"><path d="M8 1.9 L13.6 5.9 L11.5 12.6 H4.5 L2.4 5.9 Z"/></g></g>)svg" },
		// Spiral
		{ "toolsInsertSpiral", R"svg(<path d="M12 12 C12 10.4 14.6 10.4 14.6 12.6 C14.6 15.6 9.4 15.6 9.4 11.6 C9.4 7.2 17.6 7 17.6 12.6 C17.6 19.4 6 19.6 6 11.4 C6 3.8 20 3 20.8 12"/>)svg" },
		// Table
		{ "toolsInsertTable", R"svg(<rect x="3.5" y="4.5" width="17" height="15"/><path d="M3.5 9.5 H20.5 M3.5 14.5 H20.5 M9.2 4.5 V19.5 M14.8 4.5 V19.5" stroke-width="1.2"/>)svg" },
		// Thread text frames
		{ "toolsLinkTextFrame", R"svg(<rect x="3" y="3" width="9" height="9"/><rect x="12" y="12" width="9" height="9"/><path d="M12 6 H16.5 V11"/><path d="M14 9.2 L16.5 12 L19 9.2 Z" fill="INK"/>)svg" },
		// Unthread text frames
		{ "toolsUnlinkTextFrame", R"svg(<rect x="3" y="3" width="9" height="9"/><rect x="12" y="12" width="9" height="9"/><path d="M15 4 L20 9 M20 4 L15 9" stroke-width="2"/>)svg" },
		// Rotate
		// { "toolsRotate", R"svg(<path d="M19.5 12 A7.5 7.5 0 1 1 15.7 5.5"/><path d="M14.4 2.3 L19.4 6 L14 8.6 Z" fill="INK" stroke="none"/><rect x="10" y="10" width="4" height="4" fill="INK" stroke="none"/>)svg" },
		// ANDROID PORT 2026-12-24: Rotate: Krimble Free Rotate
		{ "toolsRotate", R"svg(<g transform="translate(3 3) scale(0.8858) translate(-1.84 -1.84)" fill="INK" stroke="none" stroke-width="1"><path style="fill:INK;fill-rule:evenodd" d="M19.30 17.60 L19.54 17.28 L19.76 16.94 L19.97 16.60 L20.16 16.25 L20.34 15.89 L20.50 15.52 L20.65 15.15 L20.77 14.77 L20.89 14.38 L20.98 13.99 L21.06 13.60 L21.12 13.20 L21.16 12.80 L21.19 12.40 L21.20 12.00 L21.19 11.60 L21.16 11.20 L21.12 10.80 L21.06 10.40 L20.98 10.01 L20.89 9.62 L20.77 9.23 L20.65 8.85 L20.50 8.48 L20.34 8.11 L20.16 7.75 L19.97 7.40 L19.76 7.06 L19.54 6.72 L19.30 6.40 L19.05 6.09 L18.78 5.78 L18.51 5.49 L18.22 5.22 L17.91 4.95 L17.60 4.70 L17.28 4.46 L16.94 4.24 L16.60 4.03 L17.75 2.04 L10.33 3.30 L12.95 10.35 L14.10 8.36 L14.28 8.43 L14.45 8.50 L14.63 8.58 L14.80 8.67 L14.97 8.76 L15.13 8.87 L15.30 8.98 L15.46 9.10 L15.61 9.23 L15.77 9.36 L15.91 9.51 L16.05 9.66 L16.19 9.82 L16.32 9.98 L16.45 10.16 L16.57 10.34 L16.68 10.52 L16.78 10.72 L16.88 10.92 L16.97 11.12 L17.06 11.33 L17.13 11.55 L17.20 11.77 L17.26 12.00 L17.31 12.23 L17.35 12.47 L17.38 12.71 L17.40 12.95 L17.42 13.20 L17.42 13.45 L17.42 13.71 L17.40 13.97 L17.38 14.23 L17.35 14.49 L17.31 14.76 L17.26 15.04 L17.21 15.32 L17.15 15.61 L17.10 15.91 L17.13 16.31 L19.05 17.91ZM4.70 6.40 L4.46 6.72 L4.24 7.06 L4.03 7.40 L3.84 7.75 L3.66 8.11 L3.50 8.48 L3.35 8.85 L3.23 9.23 L3.11 9.62 L3.02 10.01 L2.94 10.40 L2.88 10.80 L2.84 11.20 L2.81 11.60 L2.80 12.00 L2.81 12.40 L2.84 12.80 L2.88 13.20 L2.94 13.60 L3.02 13.99 L3.11 14.38 L3.23 14.77 L3.35 15.15 L3.50 15.52 L3.66 15.89 L3.84 16.25 L4.03 16.60 L4.24 16.94 L4.46 17.28 L4.70 17.60 L4.95 17.91 L5.22 18.22 L5.49 18.51 L5.78 18.78 L6.09 19.05 L6.40 19.30 L6.72 19.54 L7.06 19.76 L7.40 19.97 L6.25 21.96 L13.67 20.70 L11.05 13.65 L9.90 15.64 L9.72 15.57 L9.55 15.50 L9.37 15.42 L9.20 15.33 L9.03 15.24 L8.87 15.13 L8.70 15.02 L8.54 14.90 L8.39 14.77 L8.23 14.64 L8.09 14.49 L7.95 14.34 L7.81 14.18 L7.68 14.02 L7.55 13.84 L7.43 13.66 L7.32 13.48 L7.22 13.28 L7.12 13.08 L7.03 12.88 L6.94 12.67 L6.87 12.45 L6.80 12.23 L6.74 12.00 L6.69 11.77 L6.65 11.53 L6.62 11.29 L6.60 11.05 L6.58 10.80 L6.58 10.55 L6.58 10.29 L6.60 10.03 L6.62 9.77 L6.65 9.51 L6.69 9.24 L6.74 8.96 L6.79 8.68 L6.85 8.39 L6.90 8.09 L6.87 7.69 L4.95 6.09Z"/></g>)svg" },
		// Eyedropper
		// { "toolsEyeDropper", R"svg(<path d="M3.5 20.5 L4.5 16.5 L12.5 8.5 L15.5 11.5 L7.5 19.5 Z"/><path d="M11 6.5 L17.5 13 L19 11.5 L17.7 10.2 C21 8.5 21.8 6 20 4 C18 2.2 15.5 3 13.8 6.3 L12.5 5 Z" fill="INK" stroke="none"/>)svg" },
		// ANDROID PORT 2026-12-24: Eyedropper: Krimble Color Sampler
		{ "toolsEyeDropper", R"svg(<g transform="translate(12 12) scale(1.3) translate(-8 -8)" fill="INK" stroke="none" stroke-width="1"><g transform="translate(8 8) scale(1.2) translate(-8 -8)"><g transform="rotate(45 8 8)"><path d="M6.6 5.0 V2.0 A1.4 1.4 0 0 1 9.4 2.0 V5.0 Z" fill="INK"/><rect x="5.3" y="4.9" width="5.4" height="1.5" rx="0.35" fill="INK"/><path d="M7.05 6.4 V12.5 L7.65 13.3 V14.9 H8.35 V13.3 L8.95 12.5 V6.4" stroke="INK" stroke-width="0.9" stroke-linecap="round" stroke-linejoin="round" fill="none"/></g></g></g>)svg" },
		// Copy properties: one box's look taken to another
		{ "toolsCopyProperties", R"svg(<rect x="3" y="3" width="9" height="9" fill="INK"/><rect x="12" y="12" width="9" height="9"/><path d="M14 6 H18 V10"/><path d="M15.7 8.8 L18 11.5 L20.3 8.8 Z" fill="INK"/>)svg" },
		// Measure: a slanted ruler
		// { "toolsMeasurements", R"svg(<g transform="rotate(-45 12 12)"><rect x="2.5" y="8.5" width="19" height="7"/><path d="M5.5 8.5 V12.5 M8.5 8.5 V11 M11.5 8.5 V12.5 M14.5 8.5 V11 M17.5 8.5 V12.5" stroke-width="1.2"/></g>)svg" },
		// ANDROID PORT 2026-12-24: Measure: Krimble Measure (set square)
		{ "toolsMeasurements", R"svg(<g transform="translate(12 12) scale(1.25) translate(-8 -8)" fill="INK" stroke="none" stroke-width="1"><path fill="INK" fill-rule="evenodd" d="M2.01 14.79L1.88 14.77L1.72 14.62L1.56 14.47L1.56 14.27L1.56 14.07L1.65 13.95L1.74 13.83L2.03 13.49L2.32 13.16L2.69 12.79L3.05 12.43L3.30 12.16L3.54 11.88L3.78 11.63L4.03 11.39L4.35 11.05L4.67 10.71L4.99 10.37L5.31 10.03L5.61 9.70L5.91 9.38L6.45 8.82L7.00 8.26L7.26 7.98L7.52 7.70L8.34 6.84L9.16 5.97L9.61 5.51L10.05 5.05L10.33 4.75L10.61 4.45L10.89 4.17L11.17 3.88L11.85 3.17L12.53 2.45L12.87 2.09L13.22 1.73L13.41 1.55L13.61 1.36L13.71 1.29L13.82 1.22L14.00 1.22L14.18 1.22L14.24 1.27L14.30 1.32L14.39 1.45L14.48 1.57L14.48 7.98L14.48 14.38L14.42 14.49L14.37 14.60L14.26 14.70L14.15 14.80L8.15 14.80L2.14 14.81L2.01 14.79ZM12.03 12.11L12.07 12.01L12.07 9.63L12.07 7.25L12.05 7.00L12.02 6.76L11.97 6.76L11.93 6.76L10.95 7.76L9.97 8.76L9.95 8.79L9.93 8.83L8.88 9.91L7.84 10.99L7.48 11.37L7.12 11.75L6.94 11.94L6.77 12.12L6.79 12.17L6.82 12.21L9.41 12.21L11.99 12.21L12.03 12.11Z"/></g>)svg" },
		// Zoom
		// { "toolsZoom", R"svg(<circle cx="10" cy="10" r="6.5" stroke-width="1.8"/><path d="M14.8 14.8 L20.8 20.8" stroke-width="2.8"/>)svg" },
		// ANDROID PORT 2026-12-24: Zoom: Krimble Zoom
		{ "toolsZoom", R"svg(<g transform="translate(12 12) scale(1.3) translate(-8 -8)" fill="INK" stroke="none" stroke-width="1"><g stroke="INK" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round" fill="none"><circle cx="6.7" cy="6.7" r="4.5"/><path d="M10.2 10.2 L14 14" stroke-width="2.2"/></g></g>)svg" },
		// SCRIMBLE 2026-12-24: Hand tool, screen mode and the fill/stroke commands under the tools, as InDesign has them.
		{ "toolsPan", R"svg(<path d="M8 13 V6 C8 4 10.8 4 10.8 6 V11 V4 C10.8 2 13.6 2 13.6 4 V11 V5 C13.6 3 16.4 3 16.4 5 V12 V8.5 C16.4 6.5 19.2 6.5 19.2 8.5 V14.5 C19.2 19 16.8 21.5 13.2 21.5 C10.4 21.5 9 20.4 7.4 18 L4.2 13.4 C3.2 11.8 5 10.4 6.4 11.8 L8 13.6"/>)svg" },
		{ "screenMode", R"svg(<rect x="3.5" y="5" width="17" height="14"/><rect x="7" y="8.5" width="10" height="7" fill="INK"/>)svg" },
		{ "colorDefault", R"svg(<rect x="10" y="10" width="10" height="10" stroke-width="3.2"/><rect x="3" y="3" width="11" height="11" fill="#ffffff"/><path d="M3.5 13.5 L13.5 3.5" stroke="#e02020" stroke-width="1.8"/>)svg" },
		{ "colorSwap", R"svg(<path d="M5 7 H13 C16 7 17 8 17 11 V19"/><path d="M8.5 3.5 L5 7 L8.5 10.5"/><path d="M13.5 15.5 L17 19 L20.5 15.5"/>)svg" },
		{ "applyColor", R"svg(<rect x="4" y="4" width="16" height="16" fill="INK"/>)svg" },
		{ "applyNone", R"svg(<rect x="4" y="4" width="16" height="16" fill="#ffffff"/><path d="M4.5 19.5 L19.5 4.5" stroke="#e02020" stroke-width="2.4"/>)svg" },
		// SCRIMBLE 2026-12-24: the toolbox handle, as Krimble's
		{ "grip", R"svg(<path d="M4 7 H20 M4 12 H20 M4 17 H20" stroke-width="2.2"/>)svg" },
		// SCRIMBLE 2026-12-24: third ten's tools
		{ "scrimbleOvalFrame", R"svg(<ellipse cx="12" cy="12" rx="9.5" ry="9.5"/><path d="M5.3 5.3 L18.7 18.7 M18.7 5.3 L5.3 18.7"/>)svg" },
		{ "scrimblePolygonFrame", R"svg(<path d="M12 2.5 L20.5 7.25 V16.75 L12 21.5 L3.5 16.75 V7.25 Z"/><path d="M3.5 7.25 L20.5 16.75 M20.5 7.25 L3.5 16.75"/>)svg" },
		{ "scrimbleTypeOnPath", R"svg(<path d="M3 19 C7 13 11 23 21 17"/><path d="M8 4 H18 M13 4 V14"/>)svg" },
		{ "scrimbleAnchorAdd", R"svg(<path d="M3 21 L6 12 L11 8 L16 13 L12 18 Z M3 21 L9 15"/><path d="M17 3 V10 M13.5 6.5 H20.5"/>)svg" },
		{ "scrimbleAnchorDelete", R"svg(<path d="M3 21 L6 12 L11 8 L16 13 L12 18 Z M3 21 L9 15"/><path d="M13.5 6.5 H20.5"/>)svg" },
		{ "scrimbleScissors", R"svg(<circle cx="6" cy="18" r="3"/><circle cx="18" cy="18" r="3"/><path d="M8 15.8 L18 3 M16 15.8 L6 3"/>)svg" },
		{ "scrimbleGradient", R"svg(<defs><linearGradient id="g" x1="0" y1="0" x2="1" y2="0"><stop offset="0" stop-color="#ffffff"/><stop offset="1" stop-color="#000000"/></linearGradient></defs><rect x="3.5" y="5" width="17" height="14" fill="url(#g)"/>)svg" },
		// SCRIMBLE 2026-12-24: list items 48 and 49
		{ "scrimbleEllipse", R"svg(<ellipse cx="12" cy="12" rx="9.5" ry="9.5"/>)svg" },
		{ "scrimblePageTool", R"svg(<path d="M5 3 H15 L19 7 V21 H5 Z M15 3 V7 H19"/><path d="M9 12 H15 M12 9 V15"/>)svg" },
		// SCRIMBLE 2026-12-24: list items 58-60
		{ "scrimbleDirectSelect", R"svg(<path d="M7 2.5 L18 13.5 L12.8 14 L15.6 20.4 L12.8 21.6 L10 15.2 L7 18.5 Z" fill="#ffffff" stroke-width="1.6"/>)svg" },
		{ "scrimbleGapTool", R"svg(<path d="M3 4 H7 V20 H3 Z M17 4 H21 V20 H17 Z"/><path d="M8.5 12 H15.5 M10.5 9.5 L8 12 L10.5 14.5 M13.5 9.5 L16 12 L13.5 14.5"/>)svg" },
		{ "scrimbleScaleTool", R"svg(<rect x="3.5" y="10.5" width="10" height="10"/><path d="M10 10.5 V3.5 H20.5 V14 H13.5"/><path d="M11 13 L18 6 M14.5 6 H18 V9.5"/>)svg" },
		{ "scrimbleShearTool", R"svg(<path d="M8 5 H21 L16 19 H3 Z"/><path d="M6 12 H18" stroke-dasharray="2 2"/>)svg" },
		// SCRIMBLE 2026-12-24: application bar
		{ "home", R"svg(<path d="M3.5 11.5 L12 4 L20.5 11.5 M6 10 V20 H10 V14.5 H14 V20 H18 V10"/>)svg" },
		{ "search", R"svg(<circle cx="10" cy="10" r="6"/><path d="M14.5 14.5 L20.5 20.5" stroke-width="2.4"/>)svg" },
		// SCRIMBLE 2026-12-24: Control panel
		{ "referencePoint", R"svg(<path d="M4 4h4v4h-4z M10 4h4v4h-4z M16 4h4v4h-4z M4 10h4v4h-4z M10 10h4v4h-4z M16 10h4v4h-4z M4 16h4v4h-4z M10 16h4v4h-4z M16 16h4v4h-4z" stroke-width="1.2"/>)svg" },
		{ "rotateCw", R"svg(<path d="M19 12 A7 7 0 1 1 12 5"/><path d="M11 1.5 L17 5 L11 8.5 Z" fill="INK" stroke="none"/>)svg" },
		{ "rotateCcw", R"svg(<path d="M5 12 A7 7 0 1 0 12 5"/><path d="M13 1.5 L7 5 L13 8.5 Z" fill="INK" stroke="none"/>)svg" },
		{ "flipH", R"svg(<path d="M12 3 V21" stroke-dasharray="2 2"/><path d="M9 7 L3.5 17 H9 Z"/><path d="M15 7 L20.5 17 H15 Z" fill="INK"/>)svg" },
		{ "flipV", R"svg(<path d="M3 12 H21" stroke-dasharray="2 2"/><path d="M7 9 L17 3.5 V9 Z"/><path d="M7 15 L17 20.5 V15 Z" fill="INK"/>)svg" },
		{ "wrapNone", R"svg(<path d="M3 4 H21 M3 8 H21 M3 12 H21 M3 16 H21 M3 20 H21"/>)svg" },
		{ "wrapBox", R"svg(<path d="M3 4 H21 M3 20 H21 M3 8 H5 M3 12 H5 M3 16 H5 M19 8 H21 M19 12 H21 M19 16 H21"/><rect x="8" y="8" width="8" height="8" fill="INK"/>)svg" },
		{ "wrapShape", R"svg(<path d="M3 4 H21 M3 20 H21 M3 8 H7 M3 12 H5.5 M3 16 H7 M17 8 H21 M18.5 12 H21 M17 16 H21"/><circle cx="12" cy="12" r="4.5" fill="INK"/>)svg" },
		{ "fitFrame", R"svg(<rect x="4" y="4" width="16" height="16" stroke-dasharray="3 2"/><path d="M8 8 L11 11 M16 8 L13 11 M8 16 L11 13 M16 16 L13 13" stroke-width="2"/>)svg" },
		{ "fitContent", R"svg(<rect x="4" y="4" width="16" height="16"/><path d="M11 11 L7 7 M13 11 L17 7 M11 13 L7 17 M13 13 L17 17" stroke-width="2"/>)svg" },
		{ "fitText", R"svg(<rect x="4" y="3" width="16" height="18"/><path d="M7 7 H17 M7 10 H17 M12 13 V18 M9.5 15.5 L12 18.5 L14.5 15.5"/>)svg" },
		// Undo
		// { "undo", R"svg(<path d="M9 4.5 L4 9.5 L9 14.5"/><path d="M4 9.5 H14.5 C18 9.5 20.3 11.8 20.3 14.8 C20.3 17.8 18 20 14.5 20 H10"/>)svg" },
		// ANDROID PORT 2026-12-24: Undo: the owner's UNDO lettering from the Krimble toolbox button
		{ "undo", R"svg(<g transform="translate(2 2) scale(1.25)" fill="INK" stroke="none" stroke-width="1"><path fill="INK" fill-rule="evenodd" d="M0.799 8.686 L0.799 15.750 L3.894 15.725 L4.743 15.513 L5.167 15.314 L5.516 15.089 L6.103 14.565 L6.502 14.041 L6.739 13.579 L6.927 12.967 L6.989 12.505 L6.989 11.931 L6.939 11.544 L6.739 10.858 L6.402 10.246 L6.078 9.847 L5.516 9.348 L4.892 8.986 L4.406 8.811 L3.632 8.686 Z M2.646 10.234 L3.207 10.234 L3.544 10.271 L3.919 10.371 L4.181 10.496 L4.493 10.721 L4.705 10.945 L4.905 11.270 L5.017 11.582 L5.067 11.819 L5.092 12.094 L5.080 12.543 L4.992 12.967 L4.867 13.267 L4.668 13.554 L4.356 13.828 L4.031 14.016 L3.707 14.128 L3.257 14.203 L2.633 14.190 Z M11.282 8.449 L10.421 8.562 L9.635 8.836 L9.011 9.198 L8.412 9.735 L8.025 10.246 L7.725 10.833 L7.538 11.532 L7.501 12.306 L7.601 13.080 L7.838 13.803 L8.225 14.465 L8.724 15.014 L9.335 15.463 L10.022 15.775 L10.633 15.925 L11.507 15.988 L12.443 15.875 L13.117 15.651 L13.754 15.289 L14.390 14.715 L14.814 14.128 L15.114 13.466 L15.289 12.680 L15.314 11.807 L15.189 11.108 L14.902 10.421 L14.465 9.797 L14.003 9.348 L13.317 8.899 L12.630 8.624 L11.906 8.474 Z M11.045 10.246 L11.532 10.222 L11.844 10.259 L12.168 10.359 L12.468 10.509 L12.768 10.733 L13.080 11.070 L13.292 11.445 L13.379 11.719 L13.417 11.994 L13.379 12.543 L13.267 12.942 L13.117 13.242 L12.892 13.541 L12.668 13.766 L12.505 13.891 L12.156 14.078 L11.832 14.178 L11.482 14.215 L10.995 14.178 L10.633 14.066 L10.284 13.866 L9.959 13.579 L9.735 13.292 L9.548 12.930 L9.448 12.580 L9.410 12.331 L9.410 11.906 L9.435 11.744 L9.535 11.432 L9.735 11.083 L9.997 10.783 L10.334 10.521 L10.683 10.346 Z M8.012 0.000 L8.012 7.064 L9.835 7.064 L9.847 2.733 L13.229 7.064 L15.064 7.064 L15.064 0.000 L13.242 0.000 L13.229 4.331 L9.835 0.000 Z M0.674 0.000 L0.699 4.768 L0.861 5.629 L1.198 6.240 L1.610 6.652 L2.134 6.964 L2.758 7.164 L3.382 7.251 L4.119 7.251 L4.805 7.151 L5.342 6.977 L5.878 6.665 L6.477 5.991 L6.665 5.566 L6.764 5.092 L6.839 4.069 L6.839 0.012 L5.005 0.000 L5.005 4.168 L4.942 4.668 L4.780 5.142 L4.555 5.404 L4.206 5.591 L3.682 5.654 L3.232 5.566 L2.933 5.392 L2.746 5.179 L2.559 4.655 L2.496 4.019 L2.496 0.000 Z"/></g>)svg" },
		// Toolbox settings: three sliders
		{ "options", R"svg(<path d="M3.5 6 H20.5 M3.5 12 H20.5 M3.5 18 H20.5"/><circle cx="9" cy="6" r="2.2" fill="#ffffff"/><circle cx="15.5" cy="12" r="2.2" fill="#ffffff"/><circle cx="8" cy="18" r="2.2" fill="#ffffff"/>)svg" },
	};

	QByteArray document(const char* body)
	{
		const QString ink = ScrimbleWorkspace::textColor().name(QColor::HexRgb);
		QString svg = QStringLiteral("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"24\" height=\"24\" viewBox=\"0 0 24 24\">"
									 "<g fill=\"none\" stroke=\"INK\" stroke-width=\"1.6\" stroke-linejoin=\"miter\" stroke-linecap=\"butt\">");
		svg += QString::fromLatin1(body);
		svg += QStringLiteral("</g></svg>");
		svg.replace(QLatin1String("INK"), ink);
		return svg.toUtf8();
	}

	QIcon render(const char* body)
	{
		// QSvgRenderer renderer(svg.toUtf8());   (2026-12-24: the text now comes from document())
		QSvgRenderer renderer(document(body));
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

// ANDROID PORT 2026-12-24: the same art under Scribus's own icon names, so menus, the history
// panel, the story editor and the layer list show it too, not only the toolbox.
QPixmap iconsetPixmap(const QString& iconId, const QSize& size, qreal devicePixelRatio)
{
	static const struct { const char* id; const char* drawing; } names[] = {
		{ "edit-undo", "undo" },
		{ "u_undo", "undo" },
		{ "tool-select", "toolsSelect" },
		{ "tool-insert-text-frame", "toolsInsertTextFrame" },
		{ "tool-insert-line", "toolsInsertLine" },
		{ "tool-draw-bezier", "toolsInsertBezier" },
		{ "tool-insert-polygon", "toolsInsertPolygon" },
		{ "tool-rotate", "toolsRotate" },
		{ "tool-color-picker", "toolsEyeDropper" },
		{ "tool-measure", "toolsMeasurements" },
		{ "tool-zoom", "toolsZoom" },
	};
	for (const auto& entry : names)
	{
		if (iconId != QLatin1String(entry.id))
			continue;
		for (const Drawing& drawing : drawings)
		{
			if (qstrcmp(drawing.name, entry.drawing) != 0)
				continue;
			const int asked = qMax(size.width(), size.height());
			const int side = asked > 0 ? asked : 16;
			QPixmap pix(QSize(side, side) * devicePixelRatio);
			pix.setDevicePixelRatio(devicePixelRatio);
			pix.fill(Qt::transparent);
			QPainter painter(&pix);
			painter.setRenderHint(QPainter::Antialiasing, true);
			QSvgRenderer renderer(document(drawing.body));
			// Menu icons have no button round them: crop the toolbox margin.
			renderer.setViewBox(QRectF(2, 2, 20, 20));
			renderer.render(&painter, QRectF(0, 0, side, side));
			painter.end();
			return pix;
		}
	}
	return QPixmap();
}

} // namespace ScrimbleToolIcons
