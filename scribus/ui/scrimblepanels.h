/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimblepanels.h - InDesign's everyday panels (2026-12-24, interface list items 31-37)

    Swatches, Stroke, Paragraph Styles, Character Styles, Links, Effects and Text Wrap. Each is a small panel over
    Scribus's own functions, opened from the panel strip.
 ***************************************************************************/

#ifndef SCRIMBLEPANELS_H
#define SCRIMBLEPANELS_H

#include <QPointer>
#include <QScrollArea>

#include "scribusapi.h"
#include "scribusdoc.h"

class ComboBlendMode;
class PageItem;
class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QListWidget;
class QPushButton;
class QToolButton;
class QVBoxLayout;
class ScribusMainWindow;

/// A panel that follows the open document and its selection while it is shown.
class SCRIBUS_API ScrimblePanel : public QScrollArea
{
	Q_OBJECT

public:
	explicit ScrimblePanel(ScribusMainWindow* mw);

public slots:
	void scheduleRefresh();

protected:
	void showEvent(QShowEvent* e) override;
	/// Fills the controls from m_doc (which may be null) and the selection.
	virtual void refresh() = 0;
	bool ready() const;          ///< there is a document and the controls are not being filled
	PageItem* firstItem() const; ///< the first selected item, or null
	void changed();              ///< marks the document changed and redraws it

	ScribusMainWindow* m_ScMW {nullptr};
	QPointer<ScribusDoc> m_doc;
	QVBoxLayout* m_layout {nullptr};
	bool m_updating {false};

private:
	void follow();

	bool m_pending {false};
};

class SCRIBUS_API ScrimbleSwatchesPanel : public ScrimblePanel
{
	Q_OBJECT
public:
	explicit ScrimbleSwatchesPanel(ScribusMainWindow* mw);
protected:
	void refresh() override;
private:
	void apply(const QString& colorName);
	QToolButton* m_fill {nullptr};
	QToolButton* m_stroke {nullptr};
	QListWidget* m_list {nullptr};
};

class SCRIBUS_API ScrimbleStrokePanel : public ScrimblePanel
{
	Q_OBJECT
public:
	explicit ScrimbleStrokePanel(ScribusMainWindow* mw);
protected:
	void refresh() override;
private:
	QDoubleSpinBox* m_weight {nullptr};
	QComboBox* m_type {nullptr};
	QComboBox* m_cap {nullptr};
	QComboBox* m_join {nullptr};
	QComboBox* m_start {nullptr};
	QComboBox* m_end {nullptr};
};

/// Paragraph Styles or Character Styles: a list, tap to apply.
class SCRIBUS_API ScrimbleStylesPanel : public ScrimblePanel
{
	Q_OBJECT
public:
	ScrimbleStylesPanel(ScribusMainWindow* mw, bool paragraph);
protected:
	void refresh() override;
private:
	bool m_paragraph {true};
	QLabel* m_hint {nullptr};
	QListWidget* m_list {nullptr};
};

class SCRIBUS_API ScrimbleLinksPanel : public ScrimblePanel
{
	Q_OBJECT
public:
	explicit ScrimbleLinksPanel(ScribusMainWindow* mw);
protected:
	void refresh() override;
private:
	PageItem* listed() const; ///< the frame of the chosen line
	void goTo();
	void relink();
	void updateLink();
	QLabel* m_hint {nullptr};
	QListWidget* m_list {nullptr};
	QList<PageItem*> m_items;
};

class SCRIBUS_API ScrimbleEffectsPanel : public ScrimblePanel
{
	Q_OBJECT
public:
	explicit ScrimbleEffectsPanel(ScribusMainWindow* mw);
protected:
	void refresh() override;
private:
	void applyShadow();
	QDoubleSpinBox* m_opacity {nullptr};
	ComboBlendMode* m_blend {nullptr};
	QCheckBox* m_shadow {nullptr};
	QDoubleSpinBox* m_x {nullptr};
	QDoubleSpinBox* m_y {nullptr};
	QDoubleSpinBox* m_blur {nullptr};
	QDoubleSpinBox* m_shadowOpacity {nullptr};
	QComboBox* m_color {nullptr};
};

class SCRIBUS_API ScrimbleTextWrapPanel : public ScrimblePanel
{
	Q_OBJECT
public:
	explicit ScrimbleTextWrapPanel(ScribusMainWindow* mw);
protected:
	void refresh() override;
private:
	QList<QToolButton*> m_buttons;
};

#endif // SCRIMBLEPANELS_H
