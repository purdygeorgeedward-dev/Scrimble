#include "../scribus/ui/scrimblecanvastouch.h"
#include <QApplication>
#include <cassert>
#include <iostream>
#include <vector>

int main(int argc, char** argv)
{
	QApplication app(argc, argv);
	using Kind = ScrimbleCanvasTouch::Kind;
	using State = QEventPoint::State;
	ScrimbleCanvasTouch touch;
	std::vector<ScrimbleCanvasTouch::Step> steps;
	auto point = [](int id, State state, int x, int y) {
		QPointF pos(x,y);
		return QEventPoint(id,state,pos,pos);
	};
	auto send = [&](QEvent::Type type, bool pan, QList<QEventPoint> points) {
		QTouchEvent event(type, QPointingDevice::primaryPointingDevice(), Qt::NoModifier, points);
		touch.handle(event, pan, 10, 400, [&](const auto& step) { steps.push_back(step); });
	};
	auto count = [&](Kind kind) {
		int n = 0;
		for (const auto& step : steps) if (step.kind == kind) ++n;
		return n;
	};
	// Pan without editing; a second contact can take over for pinch.
	send(QEvent::TouchBegin,true,{point(1,State::Pressed,100,100)});
	send(QEvent::TouchUpdate,true,{point(1,State::Updated,120,110)});
	assert(steps.size()==1 && steps[0].kind == Kind::Pan);
	assert(steps[0].from - steps[0].to == QPointF(-20,-10));
	send(QEvent::TouchUpdate,true,{point(1,State::Stationary,120,110),point(2,State::Pressed,220,110)});
	send(QEvent::TouchUpdate,true,{point(1,State::Updated,90,120),point(2,State::Updated,290,120)});
	assert(count(Kind::Pinch)==1 && steps.back().ratio==2.0);
	assert(steps.back().from==QPointF(170,110) && steps.back().to==QPointF(190,120));
	send(QEvent::TouchUpdate,true,{point(1,State::Updated,140,120),point(2,State::Updated,240,120)});
	assert(steps.back().ratio==0.5);
	send(QEvent::TouchUpdate,true,{point(1,State::Stationary,140,120),point(2,State::Released,240,120)});
	send(QEvent::TouchUpdate,true,{point(1,State::Updated,160,120)});
	send(QEvent::TouchEnd,true,{point(1,State::Released,160,120)});
	assert(steps.size()==3 && count(Kind::Press)==0 && count(Kind::Release)==0);
	// Two quick Pan taps fit the page; taps and jitter do not scroll.
	steps.clear();
	send(QEvent::TouchBegin,true,{point(12,State::Pressed,100,100)});
	send(QEvent::TouchUpdate,true,{point(12,State::Updated,102,100)});
	send(QEvent::TouchEnd,true,{point(12,State::Released,102,100)});
	send(QEvent::TouchBegin,true,{point(13,State::Pressed,100,100)});
	send(QEvent::TouchEnd,true,{point(13,State::Released,100,100)});
	assert(steps.size()==1 && steps[0].kind==Kind::FitPage);
	// Pinch in Select/Draw does not deliver any editing input.
	steps.clear();
	send(QEvent::TouchBegin,false,{point(3,State::Pressed,100,100)});
	send(QEvent::TouchUpdate,false,{point(3,State::Updated,104,100)});
	send(QEvent::TouchUpdate,false,{point(3,State::Stationary,104,100),point(4,State::Pressed,204,100)});
	send(QEvent::TouchUpdate,false,{point(3,State::Updated,80,100),point(4,State::Updated,230,100)});
	send(QEvent::TouchEnd,false,{point(3,State::Released,80,100),point(4,State::Released,230,100)});
	assert(steps.size()==1 && steps[0].kind==Kind::Pinch && steps[0].ratio==1.5);
	// Explicit one-finger editing tap and double tap go through unchanged.
	steps.clear();
	send(QEvent::TouchBegin,false,{point(5,State::Pressed,100,100)});
	send(QEvent::TouchEnd,false,{point(5,State::Released,101,101)});
	assert(steps.size()==2 && steps[0].kind==Kind::Press && steps[1].kind==Kind::Release);
	send(QEvent::TouchBegin,false,{point(6,State::Pressed,100,100)});
	send(QEvent::TouchEnd,false,{point(6,State::Released,100,100)});
	assert(count(Kind::DoubleClick)==1 && count(Kind::Release)==2);
	// An active editing drag is not repurposed when another finger lands.
	steps.clear();
	send(QEvent::TouchBegin,false,{point(7,State::Pressed,100,100)});
	send(QEvent::TouchUpdate,false,{point(7,State::Updated,120,100)});
	send(QEvent::TouchUpdate,false,{point(7,State::Updated,130,100),point(8,State::Pressed,220,100)});
	send(QEvent::TouchUpdate,false,{point(7,State::Released,130,100),point(8,State::Stationary,220,100)});
	send(QEvent::TouchEnd,false,{point(8,State::Released,220,100)});
	assert(count(Kind::Press)==1 && count(Kind::Move)==2 && count(Kind::Release)==1 && count(Kind::Pinch)==0);
	// Cancel a pending tap and a pinch without leaking synthetic clicks.
	steps.clear();
	send(QEvent::TouchBegin,false,{point(9,State::Pressed,100,100)});
	send(QEvent::TouchCancel,false,{});
	assert(steps.empty());
	send(QEvent::TouchBegin,false,{point(10,State::Pressed,100,100),point(11,State::Pressed,200,100)});
	send(QEvent::TouchCancel,false,{});
	assert(steps.empty());
	std::cout << "Canvas touch routing: pan, pinch in/out, moving center, pinch isolation, Pan double-tap fit, editing taps/drags, cancellation PASS\n";
}
