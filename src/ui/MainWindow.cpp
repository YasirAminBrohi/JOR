#include "DuoSound/MainWindow.h"
#include "DuoSound/DeviceCard.h"
#include "DuoSound/SettingsWindow.h"
#include "DuoSound/Routing.h"
#include <QAction>
#include <QSignalBlocker>
#include <QSet>
#include <cmath>
#include <QComboBox>
#include <QApplication>
#include <QDesktopServices>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QStyle>
#include <QTextEdit>
#include <QUrl>
#include <QVBoxLayout>

namespace duosound {
namespace { const char* darkStyle=R"(QMainWindow{background:#111827;color:#e5e7eb;}QFrame#deviceCard{background:#1f2937;border:1px solid #374151;border-radius:9px;}QLabel{color:#e5e7eb;}QLabel#muted{color:#9ca3af;}QPushButton{background:#2563eb;color:white;border:0;border-radius:6px;padding:8px 14px;}QPushButton:disabled{background:#4b5563;}QTextEdit{background:#0b1220;color:#cbd5e1;border:1px solid #374151;}QSlider::groove:horizontal{height:5px;background:#4b5563;border-radius:2px;}QSlider::handle:horizontal{width:14px;margin:-5px 0;background:#60a5fa;border-radius:7px;}QProgressBar{background:#374151;border:0;border-radius:3px;}QProgressBar::chunk{background:#34d399;border-radius:3px;})"; }
MainWindow::MainWindow(){buildUi();recoverPrimaryVolume();{QString recoveryError;if(!routingSession_.restore(recoveryError))QMessageBox::warning(this,"Audio recovery",recoveryError);}master_->setValue(qRound(config_.masterVolume()*100));devices_.setChangedCallback([this]{QMetaObject::invokeMethod(this,[this]{if(routingBusy_)return;if(!engine_.isRunning())refreshDevices();else if(devices_.defaultOutputDevice().id!=defaultAtStart_){stopSharing();QMessageBox::warning(this,"Windows output changed","Sharing stopped because the Windows default output changed. Check your routing and restart sharing.");refreshDevices();}},Qt::QueuedConnection);});refreshDevices();connect(&timer_,&QTimer::timeout,this,&MainWindow::updateTelemetry);timer_.start(300);tray_.setIcon(style()->standardIcon(QStyle::SP_MediaVolume));tray_.setToolTip("JOR");tray_.show();}
MainWindow::~MainWindow(){devices_.setChangedCallback({});engine_.stop();restorePrimaryVolume();if(ownsRouting_){QString error;routingSession_.restore(error);}}
void MainWindow::buildUi(){setWindowTitle("JOR");resize(930,720);qApp->setStyleSheet(darkStyle);auto* central=new QWidget(this);setCentralWidget(central);auto* layout=new QVBoxLayout(central);layout->setContentsMargins(24,20,24,20);auto* titleRow=new QHBoxLayout;auto* title=new QLabel("JOR",this);QFont font=title->font();font.setPointSize(22);font.setBold(true);title->setFont(font);status_=new QLabel("Ready — select one or more outputs",this);status_->setObjectName("muted");titleRow->addWidget(title);auto* brand=new QLabel("POWERED BY ZAVNI",this);brand->setObjectName("muted");titleRow->addWidget(brand);titleRow->addStretch();titleRow->addWidget(status_);layout->addLayout(titleRow);auto* info=new QLabel("Choose outputs and optionally a primary device. Windows plays the primary directly; JOR mirrors it to the other selected outputs. Primary delay cannot be changed.",this);info->setWordWrap(true);info->setObjectName("muted");layout->addWidget(info);auto* sourceRow=new QHBoxLayout; sourceRow->addWidget(new QLabel("Primary device",this)); captureSource_=new QComboBox(this); sourceRow->addWidget(captureSource_,1); layout->addLayout(sourceRow);connect(captureSource_,qOverload<int>(&QComboBox::activated),this,[this](int){primaryExplicit_=true;}); connect(captureSource_, &QComboBox::currentIndexChanged, this, [this](int){const auto id=captureSource_->currentData().toString(); const auto list=devices_.outputDevices(); for(auto* c:cards_) {auto it=std::find_if(list.begin(),list.end(),[&](const auto& d){return d.id==c->deviceId();}); c->setDirectPlayback(c->deviceId()==id,it!=list.end() && it->isDefault);}});auto* controls=new QHBoxLayout;start_=new QPushButton("Start Sharing",this);stop_=new QPushButton("Stop Sharing",this);stop_->setEnabled(false);auto* refresh=new QPushButton("Refresh devices",this);auto* bluetooth=new QPushButton("Bluetooth settings",this);controls->addWidget(start_);controls->addWidget(stop_);controls->addWidget(refresh);controls->addWidget(bluetooth);controls->addStretch();controls->addWidget(new QLabel("Master volume",this));master_=new QSlider(Qt::Horizontal,this);master_->setRange(0,100);master_->setFixedWidth(160);controls->addWidget(master_);layout->addLayout(controls);auto* scroll=new QScrollArea(this);scroll->setWidgetResizable(true);auto* content=new QWidget(scroll);cardsLayout_=new QVBoxLayout(content);cardsLayout_->setContentsMargins(1,1,1,1);cardsLayout_->setSpacing(9);cardsLayout_->addStretch();scroll->setWidget(content);layout->addWidget(scroll,1);auto* diagLabel=new QLabel("Audio diagnostics",this);diagLabel->setObjectName("muted");layout->addWidget(diagLabel);diagnostics_=new QTextEdit(this);diagnostics_->setReadOnly(true);diagnostics_->setFixedHeight(100);diagnostics_->setText("No stream running. Buffer statistics appear here after sharing starts.");layout->addWidget(diagnostics_);connect(start_,&QPushButton::clicked,this,&MainWindow::startSharing);connect(stop_,&QPushButton::clicked,this,&MainWindow::stopSharing);connect(refresh,&QPushButton::clicked,this,&MainWindow::refreshDevices);connect(bluetooth,&QPushButton::clicked,this,&MainWindow::openBluetoothSettings);connect(master_,&QSlider::valueChanged,this,[this](int v){const float volume=v/100.f;config_.setMasterVolume(volume);engine_.setMasterVolume(volume);});auto* settings=menuBar()->addMenu("Settings");auto* preferences=settings->addAction("Preferences");connect(preferences,&QAction::triggered,this,[this]{SettingsWindow(this).exec();});auto* light=settings->addAction("Light mode");light->setCheckable(true);connect(light,&QAction::toggled,this,[](bool on){qApp->setStyleSheet(on?QString():QString::fromUtf8(darkStyle));});}
void MainWindow::refreshDevices(){if(engine_.isRunning()){status_->setText("Stop sharing before refreshing devices");return;}QSet<QString> previousSelected;for(auto* card:cards_)if(card->selected())previousSelected.insert(card->deviceId());while(cardsLayout_->count()>1){auto* item=cardsLayout_->takeAt(0);delete item->widget();delete item;}cards_.clear();const auto list=devices_.outputDevices();const QString previous=captureSource_->currentData().toString(); captureSource_->blockSignals(true);captureSource_->clear();for(const auto& d:list)captureSource_->addItem(d.name+(d.isDefault?" — System Default":""),d.id);int sourceIndex=primaryExplicit_?captureSource_->findData(previous):-1;if(primaryExplicit_ && sourceIndex<0)primaryExplicit_=false;if(sourceIndex<0){for(int i=0;i<static_cast<int>(list.size());++i)if(list[i].isDefault){sourceIndex=i;break;}}captureSource_->setCurrentIndex(sourceIndex);captureSource_->blockSignals(false);for(const auto& d:list){auto* card=new DeviceCard(d,this);card->setSelected(previousSelected.contains(d.id));card->setVolume(config_.volume(d.id));card->setDelay(config_.delay(d.id));card->setDirectPlayback(d.id==captureSource_->currentData().toString(),d.isDefault);connect(card,&DeviceCard::selectionChanged,this,[this](const QString& id,bool selected){if(!engine_.isRunning())return;if(!selected && id==primaryId_){for(auto* c:cards_)if(c->deviceId()==id){QSignalBlocker blocker(c);c->setSelected(true);break;}QMessageBox::information(this,"Primary device","Stop sharing before removing the primary device.");return;}const auto list=devices_.outputDevices();auto it=std::find_if(list.begin(),list.end(),[&](const auto& d){return d.id==id;});if(selected&&it!=list.end()){QString error;if(!engine_.addOutput(*it,error)){QMessageBox::warning(this,"Could not add output",error);for(auto* c:cards_)if(c->deviceId()==id){c->setSelected(false);break;}}else{engine_.setOutputVolume(id,config_.volume(id));engine_.setOutputDelay(id,config_.delay(id));}}else if(!selected)engine_.removeOutput(id);});connect(card,&DeviceCard::volumeChanged,this,[this](const QString& id,float v){if(engine_.isRunning() && id==primaryId_)setPrimaryVolume(v);else{config_.saveOutput(id,v,config_.delay(id));engine_.setOutputVolume(id,v);}});connect(card,&DeviceCard::delayChanged,this,[this](const QString& id,uint32_t v){config_.saveOutput(id,config_.volume(id),static_cast<int>(v));engine_.setOutputDelay(id,v);});cardsLayout_->insertWidget(cardsLayout_->count()-1,card);cards_.push_back(card);}status_->setText(QString("%1 active output endpoints found").arg(cards_.size()));}
std::vector<DeviceInfo> MainWindow::selectedDevices() const{std::vector<DeviceInfo> result;const auto all=devices_.outputDevices();for(auto* card:cards_)if(card->selected())for(const auto& d:all)if(d.id==card->deviceId())result.push_back(d);return result;}
void MainWindow::startSharing(){
    const auto selected=selectedDevices();if(selected.empty()){QMessageBox::warning(this,"Select output","Select at least one output device.");return;}
    const auto systemDefault=devices_.defaultOutputDevice();
    const auto chosenId=captureSource_->currentData().toString();
    const QString primary=selectPrimary(selected,systemDefault.id,chosenId,primaryExplicit_);
    if(primary.isEmpty()){QMessageBox::warning(this,"Select primary","Select the chosen primary device in the output list.");return;}
    routingBusy_=true;QString error;
    if(!routingSession_.begin(primary,error)){routingBusy_=false;QMessageBox::warning(this,"Could not switch Windows output",error+"\n\nOpen Windows Sound settings, set the selected primary as default, and retry.");return;}
    ownsRouting_=true;primaryId_=primary;defaultAtStart_=primary;
    captureSource_->setCurrentIndex(captureSource_->findData(primary));
    if(!engine_.start(selected,primary,error)){QString rollbackError;routingSession_.restore(rollbackError);ownsRouting_=false;primaryId_.clear();routingBusy_=false;QMessageBox::warning(this,"JOR could not start",error+(rollbackError.isEmpty()?QString():"\nRecovery: "+rollbackError));return;}
    float primaryVolume=0;if(routingBackend_.endpointVolume(primary,primaryVolume,error))for(auto* card:cards_)if(card->deviceId()==primary)card->setVolumeSilently(primaryVolume);
    for(auto* card:cards_)if(card->deviceId()!=primary){engine_.setOutputVolume(card->deviceId(),card->volume());engine_.setOutputDelay(card->deviceId(),card->delay());}
    setRunningUi(true);routingBusy_=false;status_->setText("Sharing system audio to selected endpoints");tray_.showMessage("JOR","Audio sharing started.");
}
void MainWindow::stopSharing(){
    routingBusy_=true;engine_.stop();restorePrimaryVolume();QString error;
    if(ownsRouting_ && !routingSession_.restore(error))QMessageBox::warning(this,"Audio recovery required",error);
    ownsRouting_=false;primaryId_.clear();primaryExplicit_=false;setRunningUi(false);routingBusy_=false;status_->setText("Stopped — select outputs to start again");diagnostics_->setText("Sharing stopped.");
}
void MainWindow::setRunningUi(bool running){start_->setEnabled(!running);stop_->setEnabled(running);captureSource_->setEnabled(!running);}
void MainWindow::setPrimaryVolume(float value){
    QString error;float current=0;if(!routingBackend_.endpointVolume(primaryId_,current,error)){status_->setText(error);return;}
    if(!primaryVolumeChanged_)originalPrimaryVolume_=current;
    routingSettings_.setValue("routing/primaryVolume",QStringList{primaryId_,QString::number(originalPrimaryVolume_,'g',9),QString::number(value,'g',9)});routingSettings_.sync();
    if(routingSettings_.status()!=QSettings::NoError){status_->setText("Could not save volume recovery data; volume unchanged.");return;}
    if(!routingBackend_.setEndpointVolume(primaryId_,value,error)){status_->setText(error);return;}
    lastPrimaryVolume_=value;primaryVolumeChanged_=true;
}
void MainWindow::recoverPrimaryVolume(){
    routingSettings_.sync();if(!routingSettings_.contains("routing/primaryVolume"))return;
    const auto values=routingSettings_.value("routing/primaryVolume").toStringList();bool oldOk=false,lastOk=false;
    if(values.size()!=3){status_->setText("Volume recovery record is invalid.");return;}
    const float original=values[1].toFloat(&oldOk),last=values[2].toFloat(&lastOk);QString error;float current=0;
    if(!oldOk||!lastOk||!routingBackend_.endpointVolume(values[0],current,error)){status_->setText("Could not recover prior primary volume: "+error);return;}
    if(std::abs(current-last)<0.01f&&!routingBackend_.setEndpointVolume(values[0],original,error)){status_->setText("Could not restore primary volume: "+error);return;}
    routingSettings_.remove("routing/primaryVolume");routingSettings_.sync();
}
void MainWindow::restorePrimaryVolume(){if(primaryVolumeChanged_ || routingSettings_.contains("routing/primaryVolume"))recoverPrimaryVolume();primaryVolumeChanged_=false;}
void MainWindow::updateTelemetry(){if(!engine_.isRunning())return;QString lines="Direct playback / capture: "+primaryId_+"\nCapture format: "+engine_.captureFormat().description()+"\n";for(const auto& s:engine_.statuses()){lines+=QString("%1 — %2 | queued %3 | underruns %4 | dropped %5%6\n").arg(s.id.left(48),s.format.description()).arg(s.buffer.queuedFrames).arg(s.buffer.underrunFrames).arg(s.buffer.droppedFrames).arg(s.error.isEmpty()?QString():" | "+s.error);for(auto* c:cards_)if(c->deviceId()==s.id)c->updateStatus(s.buffer,s.level,s.error);}diagnostics_->setText(lines);}
void MainWindow::openBluetoothSettings(){QDesktopServices::openUrl(QUrl("ms-settings:bluetooth"));}
}
