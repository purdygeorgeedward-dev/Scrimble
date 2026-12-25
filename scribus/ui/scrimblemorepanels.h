/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimblemorepanels.h - more of InDesign's panels (2026-12-24, interface list items 42-47 and 50)

    Layers (with the objects on each layer), Align, Glyphs, Colour, Gradient, Find/Change, and
    Table > Convert Text to Table.
 ***************************************************************************/

#ifndef SCRIMBLEMOREPANELS_H
#define SCRIMBLEMOREPANELS_H

#include "scrimblepanels.h"

class QLineEdit;
class QSlider;
class QSpinBox;
class QTreeWidget;
class QTreeWidgetItem;

class SCRIBUS_API ScrimbleLayersPanel : public ScrimblePanel
{
	Q_OBJECT
public:
	explicit ScrimbleLayersPanel(ScribusMainWindow* mw);
protected:
	void refresh() override;
private:
	/// The object a line stands for, looked up again: the list may be older than the document.
	PageItem* itemOfLine(const QTreeWidgetItem* line) const;
	void lineTapped(QTreeWidgetItem* line, int column);
	void toggle(QTreeWidgetItem* line, int column);
	void redrawLayers();
	QTreeWidget* m_tree {nullptr};
	QList<PageItem*> m_items;
};

class SCRIBUS_API ScrimbleAlignPanel : public ScrimblePanel
{
	Q_OBJECT
public:
	explicit ScrimbleAlignPanel(ScribusMainWindow* mw);
protected:
	void refresh() override;
private:
	QComboBox* m_to {nullptr};
	QLabel* m_hint {nullptr};
};

class SCRIBUS_API ScrimbleGlyphsPanel : public ScrimblePanel
{
	Q_OBJECT
public:
	explicit ScrimbleGlyphsPanel(ScribusMainWindow* mw);
protected:
	void refresh() override;
private:
	void insert(uint code);
	QComboBox* m_range {nullptr};
	QLabel* m_hint {nullptr};
	QListWidget* m_list {nullptr};
	QString m_shown; ///< the font and range the list was filled with
};

class SCRIBUS_API ScrimbleColorPanel : public ScrimblePanel
{
	Q_OBJECT
public:
	explicit ScrimbleColorPanel(ScribusMainWindow* mw);
protected:
	void refresh() override;
private:
	bool cmyk() const;
	QColor shown() const;
	QString swatchName() const;
	void modeChanged();
	void showColor();
	void apply();
	QToolButton* m_fill {nullptr};
	QToolButton* m_stroke {nullptr};
	QComboBox* m_mode {nullptr};
	QList<QLabel*> m_names;
	QList<QSlider*> m_sliders;
	QList<QSpinBox*> m_values;
	QLabel* m_preview {nullptr};
	QLabel* m_label {nullptr};
};

class SCRIBUS_API ScrimbleGradientPanel : public ScrimblePanel
{
	Q_OBJECT
public:
	explicit ScrimbleGradientPanel(ScribusMainWindow* mw);
protected:
	void refresh() override;
private:
	void apply();
	void setAngle(double degrees);
	QComboBox* m_type {nullptr};
	QComboBox* m_from {nullptr};
	QComboBox* m_to {nullptr};
	QDoubleSpinBox* m_angle {nullptr};
	QPushButton* m_reverse {nullptr};
	QPushButton* m_edit {nullptr};
	QLabel* m_hint {nullptr};
};

class SCRIBUS_API ScrimbleFindPanel : public ScrimblePanel
{
	Q_OBJECT
public:
	explicit ScrimbleFindPanel(ScribusMainWindow* mw);
protected:
	void refresh() override;
private:
	/// The first frame of every story on the pages, in page order.
	QList<PageItem*> stories() const;
	Qt::CaseSensitivity sensitivity() const;
	void findNext();
	void changeOne();
	void changeAll();
	void replace(PageItem* head, int pos, int length, const QString& with);
	QLineEdit* m_find {nullptr};
	QLineEdit* m_change {nullptr};
	QCheckBox* m_case {nullptr};
	QLabel* m_status {nullptr};
	PageItem* m_lastStory {nullptr}; ///< only compared, never read, until found in stories()
	int m_lastPos {0};
};

namespace ScrimbleTables
{
	/// InDesign's Table > Convert Text to Table: rows at paragraph ends, columns at the chosen mark.
	void convertTextToTable(ScribusMainWindow* mw);
}

#endif // SCRIMBLEMOREPANELS_H
