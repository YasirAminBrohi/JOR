#include "DuoSound/AudioRoutingView.h"
#include <QPainter>
#include <QMouseEvent>
#include <QApplication>
#include <algorithm>
namespace duosound {
AudioRoutingView::AudioRoutingView(QWidget* parent):QWidget(parent){setMinimumHeight(160);setAccessibleName("Audio routing diagram");}
void AudioRoutingView::setNodes(const QVector<RoutingNode>& nodes,bool running){nodes_=nodes;running_=running;if(qApp->property("jorAnimations").toBool()&&running_&&std::any_of(nodes_.begin(),nodes_.end(),[](const auto& n){return n.level>0.002f;})){phase_+=0.18;if(phase_>1)phase_=0;}update();}
void AudioRoutingView::paintEvent(QPaintEvent*){
    QPainter p(this);p.setRenderHint(QPainter::Antialiasing);hitboxes_.clear();const bool light=qApp->property("jorLight").toBool();const QColor text(light?"#192226":"#F4F0E6"),muted(light?"#5C6970":"#9CA8B3"),line("#52616a"),green("#00D9A0");const qreal w=width(), h=height();
    p.setPen(muted);p.setFont(QFont("Segoe UI",9));p.drawText(QRectF(0,0,w,20),Qt::AlignCenter,"WINDOWS SYSTEM AUDIO");
    const QString primary=std::any_of(nodes_.begin(),nodes_.end(),[](const auto& n){return n.primary;})?std::find_if(nodes_.begin(),nodes_.end(),[](const auto& n){return n.primary;})->name:QStringLiteral("Select a primary device");
    QRectF primaryRect(w/2-104,27,208,34);p.setBrush(QColor(light?"#E2EAE5":"#232C32"));p.setPen(QPen(QColor(light?"#D4DCD8":"#303A42")));p.drawRoundedRect(primaryRect,8,8);p.setPen(text);p.drawText(primaryRect.adjusted(8,0,-8,0),Qt::AlignCenter,p.fontMetrics().elidedText(primary,Qt::ElideRight,190));
    for(const auto& node:nodes_)if(node.primary)hitboxes_.append({primaryRect,node.id});
    p.setPen(QPen(line,1.5));p.drawLine(QPointF(w/2,61),QPointF(w/2,78));p.setPen(muted);p.drawText(QRectF(0,65,w,18),Qt::AlignCenter,"WASAPI LOOPBACK");p.setPen(QPen(line,1.5));p.drawLine(QPointF(w/2,82),QPointF(w/2,95));
    QRectF hub(w/2-38,96,76,30);p.setBrush(QColor(light?"#FFFFFF":"#1A2126"));p.setPen(QPen(running_?green:line,1.2));p.drawRoundedRect(hub,8,8);const QPixmap logo(":/brand/jor.png");const QPixmap scaled=logo.scaled(22,22,Qt::KeepAspectRatio,Qt::SmoothTransformation);p.drawPixmap(QPointF(hub.left()+5,hub.top()+4),scaled);p.setPen(text);p.drawText(hub.adjusted(25,0,0,0),Qt::AlignCenter,"JOR");
    QVector<RoutingNode> secondary;for(const auto& n:nodes_)if(!n.primary)secondary.append(n);
    if(secondary.isEmpty()){p.setPen(muted);p.drawText(QRectF(0,133,w,std::max<qreal>(18,h-133)),Qt::AlignCenter,"Add an output to mirror audio");return;}
    const int count=secondary.size();const qreal cell=w/count;const qreal y=std::max<qreal>(145,h-28);p.setPen(QPen(line,1.2));p.drawLine(QPointF(w/2,126),QPointF(w/2,134));if(count>1)p.drawLine(QPointF(cell/2,134),QPointF(w-cell/2,134));
    for(int i=0;i<count;++i){const qreal x=cell*(i+0.5);p.setPen(QPen(line,1.2));p.drawLine(QPointF(x,134),QPointF(x,y-3));const bool active=running_&&secondary[i].level>0.002f;if(active){p.setPen(Qt::NoPen);p.setBrush(green);p.drawEllipse(QPointF(w/2+(x-w/2)*phase_,134),2.5,2.5);}QRectF r(cell*i+4,y,std::max<qreal>(0,cell-8),24);p.setPen(active?green:muted);p.drawText(r,Qt::AlignCenter,p.fontMetrics().elidedText(secondary[i].name,Qt::ElideRight,static_cast<int>(r.width())));hitboxes_.append({r,secondary[i].id});}
}
void AudioRoutingView::mousePressEvent(QMouseEvent* event){for(const auto& h:hitboxes_)if(h.first.contains(event->position())){emit deviceClicked(h.second);return;}QWidget::mousePressEvent(event);}
}
