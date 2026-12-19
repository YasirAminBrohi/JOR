#include "DuoSound/Branding.h"
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QSvgWidget>
namespace duosound {
Branding::Branding(QWidget* parent):QWidget(parent){
    setAttribute(Qt::WA_TranslucentBackground);auto* row=new QHBoxLayout(this);row->setContentsMargins(0,0,0,0);row->setSpacing(5);
    auto* caption=new QLabel("POWERED BY",this);caption->setObjectName("overline");row->addWidget(caption,0,Qt::AlignVCenter);
    auto* logo=new QSvgWidget(":/brand/zavni.svg",this);logo->setAttribute(Qt::WA_TranslucentBackground);logo->setFixedSize(70,54);logo->setToolTip("ZAVNI");logo->setAccessibleName("ZAVNI logo");
    auto* halo=new QGraphicsDropShadowEffect(logo);halo->setBlurRadius(12);halo->setOffset(0,0);halo->setColor(QColor(245,245,235,175));logo->setGraphicsEffect(halo);
    row->addWidget(logo,0,Qt::AlignVCenter);row->addStretch();
}
}
