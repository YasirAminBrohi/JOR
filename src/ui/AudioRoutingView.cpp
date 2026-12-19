#include "DuoSound/AudioRoutingView.h"
#include <QApplication>
#include <QHelpEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QSvgRenderer>
#include <QToolTip>
#include <algorithm>
namespace duosound {
namespace {
int heightForName(const QString& name,int width,const QFontMetrics& metrics){return std::max(58,metrics.boundingRect(QRect(0,0,std::max(50,width),2000),Qt::TextWordWrap|Qt::TextWrapAnywhere,name).height()+35);}
void drawIcon(QPainter& p,const QRectF& rect,bool headphones){QSvgRenderer icon(headphones?QStringLiteral(":/brand/headphones.svg"):QStringLiteral(":/brand/speaker.svg"));icon.render(&p,rect);}
}
AudioRoutingView::AudioRoutingView(QWidget* parent):QWidget(parent){setMinimumHeight(180);setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Minimum);setAccessibleName("Audio routing diagram");}
void AudioRoutingView::updateCanvasHeight(){
    const int textWidth=std::max(70,static_cast<int>(width()*0.31)-48);const QFontMetrics fm(QFont("Segoe UI",9));int total=16,primaryHeight=58;
    for(const auto& node:nodes_)if(!node.primary)total+=heightForName(node.name,textWidth,fm)+10;else primaryHeight=heightForName(node.name,std::max(70,static_cast<int>(width()*0.21)-44),fm);
    setMinimumHeight(std::max({180,total+8,primaryHeight+42}));
}
void AudioRoutingView::resizeEvent(QResizeEvent* e){QWidget::resizeEvent(e);updateCanvasHeight();}
void AudioRoutingView::setNodes(const QVector<RoutingNode>& nodes,bool running){nodes_=nodes;running_=running;if(qApp->property("jorAnimations").toBool()&&running_&&std::any_of(nodes_.begin(),nodes_.end(),[](const auto& n){return n.level>0.002f;})){phase_+=0.18;if(phase_>1)phase_=0;}updateCanvasHeight();update();}
void AudioRoutingView::paintEvent(QPaintEvent*){
    QPainter p(this);p.setRenderHint(QPainter::Antialiasing);hitboxes_.clear();const bool light=qApp->property("jorLight").toBool();const QColor ink(light?"#192226":"#F4F0E6"),muted(light?"#5C6970":"#9CA8B3"),line(light?"#A9B6B2":"#52616a"),border(light?"#D4DCD8":"#39454a"),surface(light?"#F5F8F5":"#202A2D"),green("#00D9A0");
    const qreal w=width(),h=height(),center=h/2;const qreal systemX=6,systemW=std::max(90.0,w*0.16),primaryX=w*0.19,primaryW=w*0.22,hubX=w*0.52,rightX=w*0.68,rightW=w-rightX-8;
    const auto primary=std::find_if(nodes_.begin(),nodes_.end(),[](const auto& n){return n.primary;});QVector<RoutingNode> others;for(const auto& node:nodes_)if(!node.primary)others.append(node);
    const QFont small("Segoe UI",8),regular("Segoe UI",9);p.setFont(regular);const QFontMetrics fm(regular);const QString primaryName=primary==nodes_.end()?QStringLiteral("Choose an output"):primary->name;const int primaryHeight=heightForName(primaryName,static_cast<int>(primaryW)-44,fm);
    const QRectF system(systemX,center-28,systemW,56),primaryRect(primaryX,center-primaryHeight/2.0,primaryW,primaryHeight),hub(hubX-30,center-30,60,60);
    auto lineBetween=[&](QPointF a,QPointF b,bool connected,bool signal){QPainterPath path(a);const qreal delta=(b.x()-a.x())*0.48;path.cubicTo(a+QPointF(delta,0),b-QPointF(delta,0),b);p.setPen(QPen(connected?green:line,1.5));p.setBrush(Qt::NoBrush);p.drawPath(path);if(signal&&qApp->property("jorAnimations").toBool()){p.setPen(Qt::NoPen);p.setBrush(green);p.drawEllipse(path.pointAtPercent(phase_),2.4,2.4);}};
    const bool measured=running_&&std::any_of(others.begin(),others.end(),[](const auto& n){return n.connected&&n.level>0.002f;});lineBetween(system.topRight()+QPointF(0,28),primaryRect.topLeft()+QPointF(0,primaryRect.height()/2),running_,false);lineBetween(primaryRect.topRight()-QPointF(0,-primaryRect.height()/2),QPointF(hub.left(),center),running_,measured);
    auto box=[&](const QRectF& r){p.setPen(QPen(border));p.setBrush(surface);p.drawRoundedRect(r,8,8);};
    box(system);drawIcon(p,QRectF(system.left()+8,center-11,22,22),false);p.setPen(ink);p.setFont(small);p.drawText(system.adjusted(34,0,-4,0),Qt::AlignVCenter|Qt::TextWordWrap,"Windows\nsystem audio");
    box(primaryRect);drawIcon(p,QRectF(primaryRect.left()+9,primaryRect.top()+11,22,22),primary!=nodes_.end()&&primary->headphone);p.setPen(ink);p.setFont(regular);p.drawText(primaryRect.adjusted(37,7,-6,-22),Qt::AlignLeft|Qt::AlignVCenter|Qt::TextWordWrap|Qt::TextWrapAnywhere,primaryName);p.setPen(muted);p.setFont(small);p.drawText(primaryRect.adjusted(37,0,-4,-5),Qt::AlignLeft|Qt::AlignBottom,"Direct playback");if(primary!=nodes_.end())hitboxes_.append({primaryRect,primary->id});
    p.setPen(muted);p.setFont(small);p.drawText(QRectF(primaryRect.right(),center+31,hub.left()-primaryRect.right(),18),Qt::AlignCenter,"LOOPBACK");
    p.setBrush(surface);p.setPen(QPen(measured?green:border,1.2));p.drawEllipse(hub);QPixmap logo(":/brand/jor.png");logo=logo.scaled(40,40,Qt::KeepAspectRatio,Qt::SmoothTransformation);p.drawPixmap(QPointF(hub.center().x()-logo.width()/2.0,hub.center().y()-logo.height()/2.0),logo);
    if(others.isEmpty()){p.setPen(muted);p.setFont(regular);p.drawText(QRectF(rightX,center-30,rightW,60),Qt::AlignCenter|Qt::TextWordWrap,"Select another output to mirror audio");return;}
    int total=0;for(const auto& node:others)total+=heightForName(node.name,static_cast<int>(rightW)-48,fm)+10;qreal y=std::max(4.0,(h-total+10)/2.0);
    for(const auto& node:others){const int nh=heightForName(node.name,static_cast<int>(rightW)-48,fm);const QRectF r(rightX,y,rightW,nh);const bool active=running_&&node.connected&&node.level>0.002f;lineBetween(QPointF(hub.right(),center),QPointF(r.left(),r.center().y()),running_&&node.connected,active);box(r);drawIcon(p,QRectF(r.left()+10,r.top()+11,22,22),node.headphone);p.setPen(ink);p.setFont(regular);p.drawText(r.adjusted(40,6,-8,-22),Qt::AlignLeft|Qt::AlignVCenter|Qt::TextWordWrap|Qt::TextWrapAnywhere,node.name);p.setPen(muted);p.setFont(small);p.drawText(r.adjusted(40,0,-6,-5),Qt::AlignLeft|Qt::AlignBottom,running_&&!node.connected?"Output unavailable":"Mirrored playback");hitboxes_.append({r,node.id});y+=nh+10;}
}
void AudioRoutingView::mousePressEvent(QMouseEvent* event){for(const auto& h:hitboxes_)if(h.first.contains(event->position())){emit deviceClicked(h.second);return;}QWidget::mousePressEvent(event);}
bool AudioRoutingView::event(QEvent* event){if(event->type()==QEvent::ToolTip){auto* help=static_cast<QHelpEvent*>(event);for(const auto& h:hitboxes_)if(h.first.contains(help->pos()))for(const auto& n:nodes_)if(n.id==h.second){QToolTip::showText(help->globalPos(),n.name,this);return true;}}return QWidget::event(event);}
}
