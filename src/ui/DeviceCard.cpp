#include "DuoSound/DeviceCard.h"
#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QStyle>
#include <QVBoxLayout>
namespace duosound {
DeviceCard::DeviceCard(const DeviceInfo& device,QWidget* parent):QFrame(parent),device_(device){
    setObjectName("deviceCard");auto* outer=new QVBoxLayout(this);outer->setContentsMargins(12,10,12,10);outer->setSpacing(8);auto* row=new QHBoxLayout;row->setSpacing(10);
    select_=new QCheckBox(this);select_->setAccessibleName("Select "+device.name);row->addWidget(select_);
    auto* icon=new QLabel(device.likelyBluetooth?QStringLiteral("◉"):QStringLiteral("▣"),this);icon->setObjectName("deviceIcon");icon->setAlignment(Qt::AlignCenter);icon->setFixedSize(34,34);row->addWidget(icon);
    auto* identity=new QVBoxLayout;identity->setSpacing(2);auto* name=new QLabel(device.name.size()>32?device.name.left(29)+"…":device.name,this);name->setToolTip(device.name);name->setObjectName("deviceName");health_=new QLabel(device.stateText()+"  ·  "+device.type,this);health_->setObjectName("muted");identity->addWidget(name);identity->addWidget(health_);row->addLayout(identity,1);
    meter_=new QProgressBar(this);meter_->setRange(0,100);meter_->setTextVisible(false);meter_->setFixedSize(54,5);meter_->setToolTip("Measured output signal peak");row->addWidget(meter_);
    volume_=new QSlider(Qt::Horizontal,this);volume_->setAccessibleName("Volume for "+device.name);volume_->setRange(0,100);volume_->setValue(100);volume_->setFixedWidth(90);row->addWidget(volume_);volumeValue_=new QLabel("100%",this);volumeValue_->setFixedWidth(36);volumeValue_->setObjectName("muted");row->addWidget(volumeValue_);
    auto* more=new QPushButton("⋯",this);more->setObjectName("iconButton");more->setToolTip("Show device options");more->setAccessibleName("Device options for "+device.name);more->setCheckable(true);more->setFixedSize(30,30);row->addWidget(more);outer->addLayout(row);
    details_=new QWidget(this);auto* detailsLayout=new QHBoxLayout(details_);detailsLayout->setContentsMargins(42,2,0,0);detailsLayout->setSpacing(10);auto* delayLabel=new QLabel("Delay",details_);delayLabel->setObjectName("muted");detailsLayout->addWidget(delayLabel);delay_=new QSlider(Qt::Horizontal,details_);delay_->setAccessibleName("Delay for "+device.name);delay_->setRange(0,1000);delay_->setFixedWidth(150);delay_->setToolTip("Configured compensation, not measured Bluetooth latency.");detailsLayout->addWidget(delay_);delayValue_=new QLabel("0 ms",details_);delayValue_->setObjectName("muted");delayValue_->setFixedWidth(55);detailsLayout->addWidget(delayValue_);resetDelay_=new QPushButton("Reset",details_);resetDelay_->setObjectName("secondaryButton");connect(resetDelay_,&QPushButton::clicked,delay_,[this]{delay_->setValue(0);});detailsLayout->addWidget(resetDelay_);format_=new QLabel(device.mixFormat.description(),details_);format_->setObjectName("muted");detailsLayout->addWidget(format_,1);bufferLabel_=new QLabel(details_);bufferLabel_->setObjectName("muted");bufferLabel_->setToolTip("Missing input frames include startup and quiet periods where Windows sends no loopback packets.");detailsLayout->addWidget(bufferLabel_);outer->addWidget(details_);details_->hide();
    connect(more,&QPushButton::toggled,details_,&QWidget::setVisible);connect(select_,&QCheckBox::toggled,this,[this](bool on){setProperty("selected",on);style()->unpolish(this);style()->polish(this);emit selectionChanged(device_.id,on);});connect(volume_,&QSlider::valueChanged,this,[this](int v){volumeValue_->setText(QString::number(v)+"%");emit volumeChanged(device_.id,v/100.0f);});connect(delay_,&QSlider::valueChanged,this,[this](int v){delayValue_->setText(QString::number(v)+" ms");emit delayChanged(device_.id,static_cast<uint32_t>(v));});
}
bool DeviceCard::selected() const{return select_->isChecked();}void DeviceCard::setSelected(bool s){select_->setChecked(s);}float DeviceCard::volume() const{return volume_->value()/100.0f;}uint32_t DeviceCard::delay() const{return delay_->value();}void DeviceCard::setVolume(float v){volume_->setValue(qRound(v*100));}void DeviceCard::setDelay(uint32_t v){delay_->setValue(static_cast<int>(std::min(v,1000u)));}void DeviceCard::setExpanded(bool value){details_->setVisible(value);}
void DeviceCard::updateStatus(const BufferStatistics& b,float level,const QString& error){meter_->setValue(qBound(0,qRound(level*100),100));bufferLabel_->setText(QString("Missing %1 · dropped %2").arg(b.underrunFrames).arg(b.droppedFrames));health_->setText(error.isEmpty()?QString("JOR Playback · %1 · queue %2 · drops %3").arg(device_.stateText()).arg(b.queuedFrames).arg(b.droppedFrames):error);}
void DeviceCard::setVolumeSilently(float value){QSignalBlocker blocker(volume_);setVolume(value);volumeValue_->setText(QString::number(volume_->value())+"%");}
void DeviceCard::setDirectPlayback(bool direct,bool){delay_->setEnabled(!direct);resetDelay_->setEnabled(!direct);delay_->setToolTip(direct?"Windows plays the primary device directly, so JOR cannot delay it.":"Configured compensation, not measured Bluetooth latency.");meter_->setEnabled(!direct);health_->setText(device_.stateText()+"  ·  "+(!selected()?"Not selected":direct?"Primary — Direct Playback":"JOR Playback"));}
}
