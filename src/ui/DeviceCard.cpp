#include "DuoSound/DeviceCard.h"
#include <QCheckBox>
#include <QGridLayout>
#include <QLabel>
#include <QProgressBar>
#include <QSlider>
#include <QSignalBlocker>

namespace duosound {
DeviceCard::DeviceCard(const DeviceInfo& device,QWidget* parent):QFrame(parent),device_(device){
    setObjectName("deviceCard");setFrameShape(QFrame::StyledPanel);auto* grid=new QGridLayout(this);grid->setContentsMargins(14,12,14,12);grid->setHorizontalSpacing(10);
    select_=new QCheckBox(device.name,this);select_->setToolTip(device.id);auto* kind=new QLabel(device.type+(device.isDefault?" • Current system default":""),this);kind->setObjectName("muted");format_=new QLabel(device.mixFormat.description(),this);format_->setObjectName("muted");health_=new QLabel(device.stateText(),this);health_->setObjectName("muted");meter_=new QProgressBar(this);meter_->setRange(0,100);meter_->setTextVisible(false);meter_->setMaximumWidth(110);volume_=new QSlider(Qt::Horizontal,this);volume_->setRange(0,100);volume_->setValue(100);delay_=new QSlider(Qt::Horizontal,this);delay_->setRange(0,1000);delay_->setValue(0);
    grid->addWidget(select_,0,0,1,2);grid->addWidget(kind,1,0);grid->addWidget(health_,1,1,Qt::AlignRight);grid->addWidget(format_,2,0,1,2);grid->addWidget(new QLabel("Volume",this),3,0);grid->addWidget(volume_,3,1);grid->addWidget(new QLabel("Delay",this),4,0);grid->addWidget(delay_,4,1);grid->addWidget(meter_,5,0);auto* meters=new QLabel("Signal level",this);meters->setObjectName("muted");grid->addWidget(meters,5,1);
    connect(select_,&QCheckBox::toggled,this,[this](bool on){emit selectionChanged(device_.id,on);});connect(volume_,&QSlider::valueChanged,this,[this](int v){emit volumeChanged(device_.id,v/100.0f);});connect(delay_,&QSlider::valueChanged,this,[this](int v){emit delayChanged(device_.id,static_cast<uint32_t>(v));});
}
bool DeviceCard::selected() const{return select_->isChecked();}void DeviceCard::setSelected(bool s){select_->setChecked(s);}float DeviceCard::volume() const{return volume_->value()/100.0f;}uint32_t DeviceCard::delay() const{return delay_->value();}void DeviceCard::setVolume(float v){volume_->setValue(qRound(v*100));}void DeviceCard::setDelay(uint32_t v){delay_->setValue(static_cast<int>(std::min(v,1000u)));}
void DeviceCard::updateStatus(const BufferStatistics& b,float level,const QString& error){meter_->setValue(qBound(0,qRound(level*100),100));health_->setText(error.isEmpty()?QString("JOR Playback • %1 • queue %2 • drops %3").arg(device_.stateText()).arg(b.queuedFrames).arg(b.droppedFrames):error);}
void DeviceCard::setVolumeSilently(float value){QSignalBlocker blocker(volume_);setVolume(value);}
void DeviceCard::setDirectPlayback(bool direct, bool isDefault){volume_->setEnabled(true);delay_->setEnabled(!direct);meter_->setEnabled(!direct);health_->setText(direct ? (isDefault ? "Direct Playback — System Default" : "Direct Playback — Primary") : "JOR Playback");setToolTip(direct ? "Windows plays this device directly. Volume changes its Windows endpoint level; delay cannot be applied to direct playback." : "JOR renders captured audio to this output.");}
}
