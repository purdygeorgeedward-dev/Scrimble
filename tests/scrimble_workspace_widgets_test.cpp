// Qt 6.8 offscreen harness: mirrors the production widget construction with test actions.
// It does not start the Scribus document engine.
#include <QApplication>
#include <QMainWindow>
#include <QToolBar>
#include <QToolButton>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QScrollArea>
#include <QScroller>
#include <QScrollBar>
#include <QActionGroup>
#include <QMenu>
#include <QMap>
#include <QPalette>
#include <cassert>
#include <iostream>
#include "../scribus/ui/factories/scrimblestudiopalettes.h"

struct PrefsContext {
 QMap<QString,int> saved;
 int getInt(const QString& key,int f){return saved.value(key,f);}
 void set(const QString& key,int value){saved[key]=value;}
};
struct PrefsFile { PrefsContext c; PrefsContext* getContext(const QString&) {return &c;} };
struct PrefsManager { PrefsFile f; PrefsFile* prefsFile=&f; static PrefsManager& instance(){static PrefsManager p;return p;} };
struct FakeMain {QMap<QString,QAction*> scrActions;};
class TestRail : public QToolBar {
 FakeMain *m_ScMW;
public:
 TestRail(FakeMain *m, QWidget *parent):QToolBar(parent),m_ScMW(m) {
  for(auto* a:m->scrActions) addAction(a);
	// Match the supplied two-column design references with existing Scribus
	// actions/icons. Pair common tools first; retain every extended Scribus tool.
	// The rail scrolls rather than imposing a tall minimum editor window.
	const char* toolOrder[] = {
		"toolsPan", "toolsSelect", "toolsEditContents",
		"toolsInsertTextFrame", "toolsInsertLine",
		"toolsInsertBezier", "toolsInsertFreehandLine",
		"toolsInsertImageFrame", "toolsInsertShape",
		"toolsInsertPolygon", "toolsRotate",
		"toolsInsertArc", "toolsInsertSpiral",
		"toolsMeasurements", "toolsEyeDropper",
		"toolsCopyProperties", "toolsZoom",
		"toolsInsertTable", "toolsInsertRenderFrame",
		"toolsLinkTextFrame", "toolsUnlinkTextFrame",
		"toolsEditWithStoryEditor", "toolsInsertCalligraphicLine"
	};
	// The mode actions are owned by the main window. Reuse their enabled,
	// checked, keyboard shortcut and signal state; no new editor commands.
	const auto originalActions = actions();
	for (QAction* action : originalActions)
		removeAction(action);
	auto* gridWidget = new QWidget(this);
	auto* toolGrid = new QGridLayout(gridWidget);
	toolGrid->setContentsMargins(2, 2, 2, 2);
	toolGrid->setHorizontalSpacing(2);
	toolGrid->setVerticalSpacing(2);
	toolGrid->setAlignment(Qt::AlignTop);
	toolGrid->setSizeConstraint(QLayout::SetMinimumSize);
	QList<QToolButton*> buttons;
	auto* toolboxMenu = new QMenu(gridWidget);
	auto* columnMenu = new QMenu(tr("Columns"), toolboxMenu);
	toolboxMenu->addMenu(columnMenu);
	auto* columnGroup = new QActionGroup(columnMenu);
	columnGroup->setExclusive(true);
	auto* prefsFile = PrefsManager::instance().prefsFile;
	auto* toolboxPrefs = prefsFile ? prefsFile->getContext("scrimble") : nullptr;
	const int initialColumns = qBound(1, toolboxPrefs ? toolboxPrefs->getInt("toolboxColumns", 2) : 2, 4);
	for (int columns = 1; columns <= 4; ++columns)
	{
		auto* action = columnMenu->addAction(columns == 1 ? tr("1 column") : tr("%1 columns").arg(columns));
		action->setCheckable(true);
		action->setData(columns);
		action->setChecked(columns == initialColumns);
		columnGroup->addAction(action);
	}
	auto* sizeMenu = new QMenu(tr("Tool size"), toolboxMenu);
	toolboxMenu->addMenu(sizeMenu);
	auto* sizeGroup = new QActionGroup(sizeMenu);
	sizeGroup->setExclusive(true);
	const int initialSize = qBound(30, toolboxPrefs ? toolboxPrefs->getInt("toolboxButtonSize", 34) : 34, 42);
	const int toolSizes[] = {30, 34, 42};
	const QString sizeLabels[] = {tr("Compact"), tr("Standard"), tr("Large")};
	for (int i = 0; i < 3; ++i)
	{
		auto* action = sizeMenu->addAction(sizeLabels[i]);
		action->setCheckable(true);
		action->setData(toolSizes[i]);
		action->setChecked(toolSizes[i] == initialSize);
		sizeGroup->addAction(action);
	}
	auto* settingsButton = new QToolButton(gridWidget);
	settingsButton->setText(QStringLiteral("⋮"));
	settingsButton->setToolTip(tr("Toolbox settings"));
	settingsButton->setAccessibleName(tr("Toolbox settings"));
	settingsButton->setMenu(toolboxMenu);
	settingsButton->setPopupMode(QToolButton::InstantPopup);
	settingsButton->setAutoRaise(true);
	for (const char* name : toolOrder)
	{
		QAction* action = m_ScMW->scrActions[QString::fromLatin1(name)];
		if (!action || !originalActions.contains(action))
			continue;
		auto* button = new QToolButton(gridWidget);
		button->setIconSize(iconSize());
		button->setAutoRaise(true);
		button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
		// Keep native shape, polygon and calligraphy menus; on other tools,
		// a long press opens the toolbox settings, a tap executes the action.
		button->setObjectName(QString::fromLatin1(name));
		if (QMenu* nativeMenu = action->menu())
		{
			// QAction-associated menus can take over QToolButton's default
			// action. For these three, explicitly mirror the same native
			// action so a tap still selects the tool and a hold opens its menu.
			const auto sync = [button, action]() {
				button->setText(action->text());
				button->setIcon(action->icon());
				button->setToolTip(action->toolTip());
				button->setCheckable(action->isCheckable());
				button->setChecked(action->isChecked());
				button->setEnabled(action->isEnabled());
			};
			sync();
			connect(action, &QAction::changed, button, sync);
			connect(button, &QToolButton::clicked, action, &QAction::trigger);
			button->setMenu(nativeMenu);
		}
		else
		{
			button->setMenu(toolboxMenu);
			button->setDefaultAction(action);
		}
		button->setPopupMode(QToolButton::DelayedPopup);
		buttons << button;
	}
	auto* strip = new QScrollArea(this);
	strip->setFrameShape(QFrame::NoFrame);
	strip->setWidgetResizable(true);
	strip->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	strip->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
	strip->setWidget(gridWidget);
	strip->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
	QScroller::grabGesture(strip->viewport(), QScroller::TouchGesture);
	// Relayout the existing buttons rather than destroying them, so current
	// mode, shortcuts and popup settings remain intact.
	auto applyLayout = [buttons, toolGrid, gridWidget, strip, settingsButton](int columns, int size) {
		toolGrid->removeWidget(settingsButton);
		toolGrid->addWidget(settingsButton, 0, 0, 1, columns);
		for (int i = 0; i < buttons.size(); ++i)
		{
			QToolButton* button = buttons.at(i);
			toolGrid->removeWidget(button);
			button->setFixedSize(size, size);
			button->setIconSize(QSize(size - 10, size - 10));
			toolGrid->addWidget(button, 1 + i / columns, i % columns);
		}
		toolGrid->invalidate();
		toolGrid->activate();
		const int barWidth = columns * size + 2 * (columns - 1) + 4 + strip->verticalScrollBar()->sizeHint().width();
		strip->setFixedWidth(barWidth);
	};
	applyLayout(initialColumns, initialSize);
	connect(columnGroup, &QActionGroup::triggered, this, [applyLayout, sizeGroup, initialSize, toolboxPrefs](QAction* action) {
		const int columns = action->data().toInt();
		const int size = sizeGroup->checkedAction() ? sizeGroup->checkedAction()->data().toInt() : initialSize;
		if (toolboxPrefs) toolboxPrefs->set("toolboxColumns", columns);
		applyLayout(columns, size);
	});
	connect(sizeGroup, &QActionGroup::triggered, this, [applyLayout, columnGroup, initialColumns, toolboxPrefs](QAction* action) {
		const int size = action->data().toInt();
		const int columns = columnGroup->checkedAction() ? columnGroup->checkedAction()->data().toInt() : initialColumns;
		if (toolboxPrefs) toolboxPrefs->set("toolboxButtonSize", size);
		applyLayout(columns, size);
	});
	setAllowedAreas(Qt::LeftToolBarArea);
	setMovable(false);
	addWidget(strip);
 }
};
QPalette createDarkPalette(const QString& key = QString())
{
	QPalette darkPalette;
	const auto sampled = ScrimbleStudioPalette::spec(key);
	const QColor chrome = sampled.chrome.isValid() ? sampled.chrome : QColor(53, 53, 53);
	const QColor field = sampled.field.isValid() ? sampled.field : QColor(42, 42, 42);
	darkPalette.setColor(QPalette::Window, chrome);
	darkPalette.setColor(QPalette::WindowText, Qt::white);
	darkPalette.setColor(QPalette::Base, field);
	darkPalette.setColor(QPalette::AlternateBase, chrome);
	darkPalette.setColor(QPalette::ToolTipBase, Qt::white);
	darkPalette.setColor(QPalette::ToolTipText, Qt::black);
	darkPalette.setColor(QPalette::Text, Qt::white);
	QColor placeholderTextColor = darkPalette.color(QPalette::Text);
	placeholderTextColor.setAlpha(128);
	darkPalette.setColor(QPalette::PlaceholderText, placeholderTextColor);
	darkPalette.setColor(QPalette::Button, chrome);
	darkPalette.setColor(QPalette::ButtonText, Qt::white);
	darkPalette.setColor(QPalette::BrightText, Qt::red);
	darkPalette.setColor(QPalette::Link, QColor(42, 130, 218));
	darkPalette.setColor(QPalette::Highlight, QColor(42, 130, 218));
	darkPalette.setColor(QPalette::HighlightedText, sampled.chrome.isValid() ? Qt::white : Qt::black);
	darkPalette.setColor(QPalette::Shadow, Qt::black);

	// Keep the palette's shading roles consistent with dark button surfaces.
	const QColor buttonColor = darkPalette.color(QPalette::Button);
	darkPalette.setColor(QPalette::Light, buttonColor.lighter(150));
	darkPalette.setColor(QPalette::Midlight, buttonColor.lighter(120));
	darkPalette.setColor(QPalette::Dark, buttonColor.darker(150));
	darkPalette.setColor(QPalette::Mid, buttonColor.darker(120));

	darkPalette.setColor(QPalette::Disabled, QPalette::Text, Qt::darkGray);
	darkPalette.setColor(QPalette::Disabled, QPalette::ButtonText, Qt::darkGray);

	return darkPalette;
}

class TestControl : public QToolBar {
 QHBoxLayout* m_row=nullptr; QLabel* m_emptyLabel=nullptr;
public:
 TestControl(QWidget* parent):QToolBar(parent) {
	setObjectName("ControlBar");
	setMovable(false);
	setAllowedAreas(Qt::TopToolBarArea | Qt::BottomToolBarArea);
	setToolButtonStyle(Qt::ToolButtonIconOnly);
	// On a narrow phone the context controls remain real widgets in a horizontal
	// scroller, rather than inaccessible QWidgetActions in an overflow menu.
	auto* scroll = new QScrollArea(this);
	scroll->setFrameShape(QFrame::NoFrame);
	scroll->setWidgetResizable(true);
	scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
	scroll->setMinimumHeight(42);
	scroll->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
	auto* content = new QWidget(scroll);
	m_row = new QHBoxLayout(content);
	m_row->setContentsMargins(4, 2, 4, 2);
	m_row->setSpacing(4);
	m_row->setSizeConstraint(QLayout::SetMinimumSize);
	m_emptyLabel = new QLabel(tr("Control"), content);
	m_row->addWidget(m_emptyLabel);
	scroll->setWidget(content);
	QScroller::grabGesture(scroll->viewport(), QScroller::TouchGesture);
	addWidget(scroll);
 for(int i=0;i<10;++i) {auto* f=new QDoubleSpinBox(this);f->setMinimumWidth(76);m_row->addWidget(f);}
 m_row->addStretch(1);
 }
};
int main(int argc,char**argv){
 QApplication app(argc,argv);
 for(const auto& key:{QString("studio2020"),QString("studio2021"),QString("classicgray")}){
  auto expected=ScrimbleStudioPalette::spec(key);
  assert(createDarkPalette(key).color(QPalette::Window)==expected.chrome);
  assert(createDarkPalette(key).color(QPalette::Base)==expected.field);
  assert(ScrimbleStudioPalette::rulerColor(key,QColor("black"))==expected.ruler);
  assert(expected.pasteboard.isValid());
 }
 assert(!ScrimbleStudioPalette::spec("auto").chrome.isValid());
 QMainWindow w;
 FakeMain m;
 const char* names[]={"toolsPan","toolsSelect","toolsInsertTextFrame","toolsInsertImageFrame","toolsInsertRenderFrame","toolsInsertTable","toolsInsertShape","toolsInsertPolygon","toolsInsertArc","toolsInsertSpiral","toolsInsertLine","toolsInsertBezier","toolsInsertFreehandLine","toolsInsertCalligraphicLine","toolsRotate","toolsZoom","toolsEditContents","toolsEditWithStoryEditor","toolsLinkTextFrame","toolsUnlinkTextFrame","toolsMeasurements","toolsCopyProperties","toolsEyeDropper"};
 for(auto n:names){auto* act=new QAction(n,&w);m.scrActions[n]=act;}
 QMenu shapeMenu;shapeMenu.addAction("Existing shape");m.scrActions["toolsInsertShape"]->setMenu(&shapeMenu);
 auto* top=new TestControl(&w);w.addToolBar(Qt::TopToolBarArea,top); auto* rail=new TestRail(&m,&w);w.addToolBar(Qt::LeftToolBarArea,rail);w.setCentralWidget(new QWidget(&w));w.resize(360,450);w.show();app.processEvents();
 QScrollArea* strip=rail->findChild<QScrollArea*>();
 assert(strip);
 auto* topScroll=top->findChild<QScrollArea*>();assert(topScroll && topScroll->horizontalScrollBar()->maximum()>0);
 auto* grid=static_cast<QGridLayout*>(strip->widget()->layout());
 assert(grid->count()==24);
 auto* tool=rail->findChild<QToolButton*>("",Qt::FindChildrenRecursively);
 assert(tool);
 auto actions=rail->findChildren<QActionGroup*>();
 assert(actions.size()==2);
 QActionGroup *columns=nullptr;
 for(auto* g:actions)if(g->actions().size()==4)columns=g;
 assert(columns);
 int before=strip->width();
 columns->actions().at(0)->trigger();app.processEvents();
 assert(PrefsManager::instance().f.c.saved["toolboxColumns"]==1);
 assert(strip->width()<before);
 assert(strip->verticalScrollBar()->maximum()>0);
 columns->actions().at(3)->trigger();app.processEvents();
 assert(PrefsManager::instance().f.c.saved["toolboxColumns"]==4);
 assert(strip->width()>before);
 int taps=0;QObject::connect(m.scrActions["toolsSelect"],&QAction::triggered,[&](){++taps;});
 for(auto* button:rail->findChildren<QToolButton*>())if(button->defaultAction()==m.scrActions["toolsSelect"]){assert(button->popupMode()==QToolButton::DelayedPopup);button->click();}
 assert(taps==1);
 bool nativeMenu=false;for(auto* button:rail->findChildren<QToolButton*>())if(button->objectName()=="toolsInsertShape"){nativeMenu=button->menu()==&shapeMenu;}
 assert(nativeMenu); int shapeTaps=0;QObject::connect(m.scrActions["toolsInsertShape"],&QAction::triggered,[&](){++shapeTaps;});rail->findChild<QToolButton*>("toolsInsertShape")->click();assert(shapeTaps==1);
 std::cout<<"Three sampled palettes, all 23 action buttons, vertical/horizontal scroll overflow, 1 to 4 columns, persisted setting, short click and native alternate menu passed\n";
}
