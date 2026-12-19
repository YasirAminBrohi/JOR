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
namespace {
class ElidedLabel : public QLabel {
public:
    ElidedLabel(const QString& value,QWidget* parent):QLabel(parent),full_(value){setToolTip(value);setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);setMinimumWidth(40);}
protected:
    void resizeEvent(QResizeEvent* event) override {QLabel::resizeEvent(event);setText(fontMetrics().elidedText(full_,Qt::ElideRight,width()));}
private:QString full_;
};
}
DeviceCard::DeviceCard(const DeviceInfo& device,QWidget* parent):QFrame(parent),device_(device){
    setObjectName("deviceCard");auto* outer=new QVBoxLayout(this);outer->setContentsMargins(12,10,12,10);outer->setSpacing(8);auto* row=new QHBoxLayout;row->setSpacing(10);
    select_=new QCheckBox(this);select_->setAccessibleName("Select "+device.name);row->addWidget(select_);
    auto* icon=new QLabel(this);icon->setPixmap(QIcon(isHeadphone()?":/brand/headphones.svg":":/brand/speaker.svg").pixmap(22,22));icon->setObjectName("deviceIcon");icon->setAlignment(Qt::AlignCenter);icon->setFixedSize(38,38);row->addWidget(icon);
    auto* identity=new QVBoxLayout;identity->setSpacing(2);auto* name=new ElidedLabel(device.name,this);name->setObjectName("deviceName");health_=new QLabel(device.stateText()+"  ·  "+device.type,this);health_->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);health_->setObjectName("muted");identity->addWidget(name);identity->addWidget(health_);row->addLayout(identity,1);
    meter_=new QProgressBar(this);meter_->setRange(0,100);meter_->setTextVisible(false);meter_->setFixedSize(68,7);meter_->setToolTip("Measured output signal peak");row->addWidget(meter_);
    volume_=new QSlider(Qt::Horizontal,this);volume_->setAccessibleName("Volume for "+device.name);volume_->setRange(0,100);volume_->setValue(100);volume_->setFixedWidth(90);row->addWidget(volume_);volumeValue_=new QLabel("100%",this);volumeValue_->setFixedWidth(36);volumeValue_->setObjectName("muted");row->addWidget(volumeValue_);
    options_=new QPushButton("⋯",this);options_->setObjectName("moreButton");options_->setToolTip("Show device options");options_->setAccessibleName("Device options for "+device.name);options_->setCheckable(true);options_->setFixedSize(34,34);row->addWidget(options_);outer->addLayout(row);
    details_=new QWidget(this);auto* detailsLayout=new QVBoxLayout(details_);detailsLayout->setContentsMargins(48,2,0,0);detailsLayout->setSpacing(8);delayControls_=new QWidget(details_);auto* delayRow=new QHBoxLayout(delayControls_);delayRow->setContentsMargins(0,0,0,0);delayRow->setSpacing(10);auto* delayLabel=new QLabel("Delay",delayControls_);delayLabel->setObjectName("muted");delayRow->addWidget(delayLabel);delay_=new QSlider(Qt::Horizontal,delayControls_);delay_->setAccessibleName("Delay for "+device.name);delay_->setRange(0,1000);delay_->setMaximumWidth(180);delay_->setToolTip("Configured compensation, not measured Bluetooth latency.");delayRow->addWidget(delay_);delayValue_=new QLabel("0 ms",delayControls_);delayValue_->setObjectName("muted");delayValue_->setFixedWidth(55);delayRow->addWidget(delayValue_);resetDelay_=new QPushButton("Reset",delayControls_);resetDelay_->setObjectName("secondaryButton");connect(resetDelay_,&QPushButton::clicked,delay_,[this]{delay_->setValue(0);});delayRow->addWidget(resetDelay_);delayRow->addStretch();detailsLayout->addWidget(delayControls_);format_=new QLabel(device.mixFormat.description(),details_);format_->setObjectName("muted");format_->setWordWrap(true);detailsLayout->addWidget(format_);bufferLabel_=new QLabel(details_);bufferLabel_->setObjectName("muted");bufferLabel_->setWordWrap(true);bufferLabel_->setToolTip("Missing input frames include startup and quiet periods where Windows sends no loopback packets.");detailsLayout->addWidget(bufferLabel_);outer->addWidget(details_);details_->hide();
    connect(options_,&QPushButton::toggled,details_,&QWidget::setVisible);connect(select_,&QCheckBox::toggled,this,[this](bool on){setProperty("selected",on);style()->unpolish(this);style()->polish(this);emit selectionChanged(device_.id,on);});connect(volume_,&QSlider::valueChanged,this,[this](int v){volumeValue_->setText(QString::number(v)+"%");emit volumeChanged(device_.id,v/100.0f);});connect(delay_,&QSlider::valueChanged,this,[this](int v){delayValue_->setText(QString::number(v)+" ms");emit delayChanged(device_.id,static_cast<uint32_t>(v));});
}
bool DeviceCard::selected() const{return select_->isChecked();}void DeviceCard::setSelected(bool s){select_->setChecked(s);}float DeviceCard::volume() const{return volume_->value()/100.0f;}uint32_t DeviceCard::delay() const{return delay_->value();}void DeviceCard::setVolume(float v){volume_->setValue(qRound(v*100));}void DeviceCard::setDelay(uint32_t v){delay_->setValue(static_cast<int>(std::min(v,1000u)));}void DeviceCard::setExpanded(bool value){options_->setChecked(value);}
bool DeviceCard::isHeadphone() const {const QString name=device_.name.toLower();if(name.contains("speaker"))return false;return device_.likelyBluetooth||name.contains("headphone")||name.contains("headset")||name.contains("earbud");}
void DeviceCard::updateStatus(const BufferStatistics& b,float level,const QString& error){meter_->setValue(qBound(0,qRound(level*100),100));bufferLabel_->setText(QString("Queue %1 frames · missing %2 · dropped %3").arg(b.queuedFrames).arg(b.underrunFrames).arg(b.droppedFrames));health_->setText(error.isEmpty()?"Connected  ·  JOR Playback":error);health_->setToolTip(error);}
void DeviceCard::clearTelemetry(){meter_->setValue(0);bufferLabel_->setText("No active stream");health_->setToolTip(QString());}
void DeviceCard::setVolumeSilently(float value){QSignalBlocker blocker(volume_);setVolume(value);volumeValue_->setText(QString::number(volume_->value())+"%");}
void DeviceCard::setDirectPlayback(bool direct,bool){delayControls_->setVisible(!direct);delay_->setEnabled(!direct);resetDelay_->setEnabled(!direct);meter_->setEnabled(!direct);health_->setText(device_.stateText()+"  ·  "+(!selected()?"Not selected":direct?"Primary — Direct Playback":"JOR Playback"));if(direct)details_->setToolTip("Direct playback cannot be delayed by JOR.");else details_->setToolTip(QString());}
}
