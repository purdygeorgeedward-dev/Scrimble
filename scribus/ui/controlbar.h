/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    controlbar.h - InDesign-style Control bar (ANDROID PORT 2026-12-11)

    A horizontal bar under the menu bar that shows the main settings of the
    selection: position, size and rotation of frames, and font, size and
    alignment of text frames. The position and size fields drive the
    Properties panel's own fields, so units, anchor point, undo and
    multiple selections work exactly as they do there.
 ***************************************************************************/

#ifndef CONTROLBAR_H
#define CONTROLBAR_H

#include <QList>
#include <QPointer>
#include <QToolBar>

#include "scribusapi.h"

class QAction;
class QDoubleSpinBox;
class QHBoxLayout;
class QLabel;
class QToolButton;
class FontCombo;
class ScribusDoc;
class ScribusMainWindow;

class SCRIBUS_API ControlBar : public QToolBar
{
	Q_OBJECT

public:
	explicit ControlBar(ScribusMainWindow* mw);
	~ControlBar() override = default;

	/// Connect the Properties panel fields. Call after the palettes exist.
	void connectToPalettes();
	void setDoc(ScribusDoc* doc);
	void unsetDoc();

public slots:
	void updateFromSelection();
	void languageChange();

private slots:
	void handleFont(const QString& font);
	void handleFontSize();
	void handleAlignment(int alignment);

private:
	QDoubleSpinBox* addMirror(QDoubleSpinBox* source, QLabel** labelWidget);
	void syncMirror(QDoubleSpinBox* mirror, QDoubleSpinBox* source);

	ScribusMainWindow* m_ScMW {nullptr};
	QPointer<ScribusDoc> m_doc;
	bool m_updating {false};

	QHBoxLayout* m_row {nullptr};
	QLabel* m_emptyLabel {nullptr};
	QList<QWidget*> m_frameWidgets;
	QList<QWidget*> m_textWidgets;
	QList<QLabel*> m_labels;

	QDoubleSpinBox* m_xSpin {nullptr};
	QDoubleSpinBox* m_ySpin {nullptr};
	QDoubleSpinBox* m_wSpin {nullptr};
	QDoubleSpinBox* m_hSpin {nullptr};
	QDoubleSpinBox* m_rotSpin {nullptr};

	FontCombo* m_fontCombo {nullptr};
	QDoubleSpinBox* m_sizeSpin {nullptr};
	QToolButton* m_alignButtons[4] {nullptr, nullptr, nullptr, nullptr};
};

#endif
