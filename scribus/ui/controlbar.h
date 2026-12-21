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

    ANDROID PORT 2026-12-21 (Scrimble workspace, approved mockup): reference
    point button, font family and style, paragraph style; the text controls sit
    on a second tool bar (textBar()) that shares the row in landscape and gets
    its own row when the window is narrow (portrait). Touch sized on phones.
 ***************************************************************************/

#ifndef CONTROLBAR_H
#define CONTROLBAR_H

#include <QList>
#include <QPointer>
#include <QToolBar>

#include "scribusapi.h"

class QAction;
class QDoubleSpinBox;
class QToolButton;
// class FontCombo; // ANDROID PORT 2026-12-21: replaced by FontComboH (family + style)
class FontComboH;
class ParaStyleComboBox;
class BasePointWidget;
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
	/// ANDROID PORT 2026-12-21: the second bar with the text controls. The main window adds it after this bar.
	QToolBar* textBar() const { return m_textBar; }
	/// ANDROID PORT 2026-12-21: true puts the text bar on its own row (narrow window, portrait).
	void setNarrow(bool narrow);

public slots:
	void updateFromSelection();
	void languageChange();

private slots:
	void handleFont(const QString& font);
	void handleFontSize();
	void handleAlignment(int alignment);
	void handleParagraphStyle(const QString& name); // ANDROID PORT 2026-12-21
	void handleUpdateRequest(int updateFlags);      // ANDROID PORT 2026-12-21

protected:
	bool eventFilter(QObject* watched, QEvent* event) override; // ANDROID PORT 2026-12-21: window width -> setNarrow

private:
	QDoubleSpinBox* addMirror(QDoubleSpinBox* source, QAction** labelAction);
	void syncMirror(QDoubleSpinBox* mirror, QDoubleSpinBox* source);

	ScribusMainWindow* m_ScMW {nullptr};
	QPointer<ScribusDoc> m_doc;
	bool m_updating {false};

	QList<QAction*> m_frameActions;
	QList<QAction*> m_textActions;
	QList<QAction*> m_labelActions;

	QDoubleSpinBox* m_xSpin {nullptr};
	QDoubleSpinBox* m_ySpin {nullptr};
	QDoubleSpinBox* m_wSpin {nullptr};
	QDoubleSpinBox* m_hSpin {nullptr};
	QDoubleSpinBox* m_rotSpin {nullptr};

	// FontCombo* m_fontCombo {nullptr}; // ANDROID PORT 2026-12-21: replaced by FontComboH
	FontComboH* m_fontCombo {nullptr};
	ParaStyleComboBox* m_paraStyleCombo {nullptr}; // ANDROID PORT 2026-12-21
	QToolButton* m_refPointButton {nullptr};       // ANDROID PORT 2026-12-21
	BasePointWidget* m_refPointWidget {nullptr};   // ANDROID PORT 2026-12-21
	QToolBar* m_textBar {nullptr};                 // ANDROID PORT 2026-12-21
	bool m_narrow {false};                         // ANDROID PORT 2026-12-21
	QDoubleSpinBox* m_sizeSpin {nullptr};
	QToolButton* m_alignButtons[4] {nullptr, nullptr, nullptr, nullptr};
};

#endif
