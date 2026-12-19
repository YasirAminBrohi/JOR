#include "DuoSound/MainWindow.h"
#include "DuoSound/DeviceCard.h"
#include "DuoSound/SettingsWindow.h"
#include "DuoSound/Routing.h"
#include "DuoSound/AudioRoutingView.h"
#include "DuoSound/Branding.h"
#include <QAction>
#include <QCloseEvent>
#include <QStackedWidget>
#include <QSvgWidget>
#include <QFileDialog>
#include <QFile>
#include <QStyleHints>
#include <QCheckBox>
#include <QDateTime>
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
MainWindow::MainWindow(){buildUi();recoverPrimaryVolume();{QString recoveryError;if(!routingSession_.restore(recoveryError))QMessageBox::warning(this,"Audio recovery",recoveryError);}master_->setValue(qRound(config_.masterVolume()*100));devices_.setChangedCallback([this]{QMetaObject::invokeMethod(this,[this]{if(routingBusy_)return;if(!engine_.isRunning())refreshDevices();else if(devices_.defaultOutputDevice().id!=defaultAtStart_){stopSharing();QMessageBox::warning(this,"Windows output changed","Sharing stopped because the Windows default output changed. Check your routing and restart sharing.");refreshDevices();}},Qt::QueuedConnection);});refreshDevices();connect(&timer_,&QTimer::timeout,this,&MainWindow::updateTelemetry);timer_.start(300);tray_.setIcon(QIcon(":/brand/jor.png"));tray_.setToolTip("JOR");auto* trayMenu=new QMenu(this);auto* showAction=trayMenu->addAction("Open JOR");connect(showAction,&QAction::triggered,this,[this]{showNormal();activateWindow();});auto* quitAction=trayMenu->addAction("Quit");connect(quitAction,&QAction::triggered,this,[this]{minimizeToTray_=false;close();});tray_.setContextMenu(trayMenu);connect(&tray_,&QSystemTrayIcon::activated,this,[this](QSystemTrayIcon::ActivationReason reason){if(reason==QSystemTrayIcon::Trigger){showNormal();activateWindow();}});tray_.show();restoreGeometry(routingSettings_.value("ui/windowGeometry").toByteArray());updateDashboard();}
MainWindow::~MainWindow(){devices_.setChangedCallback({});engine_.stop();restorePrimaryVolume();if(ownsRouting_){QString error;routingSession_.restore(error);}}
void MainWindow::buildUi(){
    setWindowTitle("JOR");setWindowIcon(QIcon(":/brand/jor.png"));resize(1100,740);setMinimumSize(850,600);
    auto* root=new QWidget(this);root->setObjectName("root");setCentralWidget(root);auto* base=new QHBoxLayout(root);base->setContentsMargins(0,0,0,0);base->setSpacing(0);
    auto* sidebar=new QFrame(root);sidebar->setObjectName("sidebar");sidebar->setFixedWidth(202);auto* side=new QVBoxLayout(sidebar);side->setContentsMargins(20,24,20,18);side->setSpacing(8);
    auto* brand=new QHBoxLayout;auto* logo=new QLabel(sidebar);logo->setPixmap(QPixmap(":/brand/jor.png").scaled(42,42,Qt::KeepAspectRatio,Qt::SmoothTransformation));logo->setFixedSize(44,44);brand->addWidget(logo);auto* wordmark=new QLabel("JOR",sidebar);wordmark->setObjectName("wordmark");brand->addWidget(wordmark);brand->addStretch();side->addLayout(brand);
    side->addWidget(new Branding(sidebar));side->addSpacing(30);
    const QStringList navNames{"Home","Devices","Settings","About"};const QStringList navGlyphs{"⌂","◉","⚙","ⓘ"};for(int i=0;i<navNames.size();++i){auto* button=new QPushButton(navGlyphs[i]+"     "+navNames[i],sidebar);button->setObjectName("navButton");button->setCheckable(true);button->setAccessibleName(navNames[i]);navigation_.push_back(button);side->addWidget(button);connect(button,&QPushButton::clicked,this,[this,i]{setPage(i);});}side->addStretch();
    status_=new QLabel("●  Ready",sidebar);status_->setWordWrap(true);status_->setObjectName("sideStatus");side->addWidget(status_);auto* version=new QLabel("JOR  0.1.0",sidebar);version->setObjectName("muted");side->addWidget(version);base->addWidget(sidebar);
    pages_=new QStackedWidget(root);base->addWidget(pages_,1);
    auto makePage=[&](const QString& heading,const QString& sub){auto* page=new QWidget;page->setObjectName("page");auto* layout=new QVBoxLayout(page);layout->setContentsMargins(32,26,32,24);layout->setSpacing(14);auto* label=new QLabel(heading,page);label->setObjectName("pageTitle");layout->addWidget(label);auto* desc=new QLabel(sub,page);desc->setWordWrap(true);desc->setObjectName("muted");layout->addWidget(desc);return page;};
    auto* home=makePage("Audio Sharing","One source. Multiple connections.");auto* homeLayout=qobject_cast<QVBoxLayout*>(home->layout());pages_->addWidget(home);homeScroll_=new QScrollArea(home);homeScroll_->setObjectName("mainScroll");homeScroll_->setWidgetResizable(true);homeScroll_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);auto* homeContent=new QWidget(homeScroll_);homeContent->setObjectName("page");auto* homeBody=new QVBoxLayout(homeContent);homeBody->setContentsMargins(0,0,8,0);homeBody->setSpacing(14);homeScroll_->setWidget(homeContent);homeLayout->addWidget(homeScroll_,1);
    auto* metrics=new QHBoxLayout;metrics->setSpacing(10);auto metric=[&](const QString& caption,QLabel*& value){auto* frame=new QFrame(home);frame->setObjectName("metric");auto* l=new QVBoxLayout(frame);l->setContentsMargins(14,10,14,10);l->setSpacing(4);auto* c=new QLabel(caption,frame);c->setObjectName("overline");value=new QLabel("—",frame);value->setObjectName("metricValue");l->addWidget(c);l->addWidget(value);metrics->addWidget(frame);};metric("CONNECTED OUTPUTS",count_);metric("CAPTURE FORMAT",formatLabel_);metric("SESSION",sessionLabel_);metric("SHARING",liveLabel_);homeBody->addLayout(metrics);
    auto* routePanel=new QFrame(home);routePanel->setObjectName("panel");auto* routeLayout=new QVBoxLayout(routePanel);routeLayout->setContentsMargins(16,12,16,12);auto* routeTitle=new QHBoxLayout;auto* routeHeading=new QLabel("Audio routing",routePanel);routeHeading->setObjectName("sectionTitle");routeTitle->addWidget(routeHeading);routeTitle->addStretch();auto* routeHint=new QLabel("Direct playback + mirrored outputs",routePanel);routeHint->setObjectName("muted");routeTitle->addWidget(routeHint);routeLayout->addLayout(routeTitle);routingView_=new AudioRoutingView(routePanel);routeLayout->addWidget(routingView_);homeBody->addWidget(routePanel);
    auto* outHeading=new QHBoxLayout;auto* outTitle=new QLabel("Output devices",home);outTitle->setObjectName("sectionTitle");outHeading->addWidget(outTitle);outHeading->addStretch();auto* manage=new QPushButton("Manage devices  →",home);manage->setObjectName("textButton");connect(manage,&QPushButton::clicked,this,[this]{setPage(1);});outHeading->addWidget(manage);homeBody->addLayout(outHeading);
    homeDeviceLayout_=new QVBoxLayout;homeDeviceLayout_->setContentsMargins(0,0,0,0);deviceList_=new QWidget(homeContent);deviceList_->setObjectName("deviceList");cardsLayout_=new QVBoxLayout(deviceList_);cardsLayout_->setContentsMargins(0,0,0,0);cardsLayout_->setSpacing(6);cardsLayout_->addStretch();homeDeviceLayout_->addWidget(deviceList_);homeBody->addLayout(homeDeviceLayout_);homeBody->addStretch();devicesScroll_=homeScroll_;
    auto* playback=new QFrame(home);playback->setObjectName("playback");auto* control=new QHBoxLayout(playback);control->setContentsMargins(14,10,14,10);control->setSpacing(12);auto* primaryLabel=new QLabel("Primary",playback);primaryLabel->setObjectName("muted");control->addWidget(primaryLabel);captureSource_=new QComboBox(playback);captureSource_->setMinimumWidth(160);captureSource_->setMaximumWidth(230);control->addWidget(captureSource_);connect(captureSource_,qOverload<int>(&QComboBox::activated),this,[this](int){primaryExplicit_=true;updateDashboard();});connect(captureSource_,&QComboBox::currentIndexChanged,this,[this](int){const auto id=captureSource_->currentData().toString();const auto list=devices_.outputDevices();for(auto* c:cards_){auto it=std::find_if(list.begin(),list.end(),[&](const auto& d){return d.id==c->deviceId();});c->setDirectPlayback(c->deviceId()==id,it!=list.end()&&it->isDefault);}updateDashboard();});control->addStretch();auto* masterLabel=new QLabel("Master",playback);masterLabel->setObjectName("muted");masterLabel->setToolTip("Master controls mirrored outputs.");control->addWidget(masterLabel);master_=new QSlider(Qt::Horizontal,playback);master_->setRange(0,100);master_->setFixedWidth(100);master_->setToolTip("Master controls mirrored outputs.");control->addWidget(master_);masterValue_=new QLabel("100%",playback);masterValue_->setObjectName("muted");masterValue_->setFixedWidth(36);control->addWidget(masterValue_);start_=new QPushButton("▶   Start Sharing",playback);start_->setObjectName("primaryButton");start_->setMinimumWidth(150);control->addWidget(start_);homeLayout->addWidget(playback);
    connect(start_,&QPushButton::clicked,this,[this]{if(engine_.isRunning())stopSharing();else{start_->setEnabled(false);start_->setText("Connecting…");QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);startSharing();if(!engine_.isRunning())setRunningUi(false);}});connect(master_,&QSlider::valueChanged,this,[this](int v){masterValue_->setText(QString::number(v)+"%");config_.setMasterVolume(v/100.f);engine_.setMasterVolume(v/100.f);});
    auto* managePage=makePage("Devices","Choose the outputs you want to share audio with.");auto* manageLayout=qobject_cast<QVBoxLayout*>(managePage->layout());pages_->addWidget(managePage);auto* actions=new QHBoxLayout;auto* refresh=new QPushButton("Refresh devices",managePage);refresh->setObjectName("secondaryButton");auto* bluetooth=new QPushButton("Bluetooth settings  ↗",managePage);bluetooth->setObjectName("secondaryButton");actions->addWidget(refresh);actions->addWidget(bluetooth);actions->addStretch();manageLayout->addLayout(actions);manageScroll_=new QScrollArea(managePage);manageScroll_->setObjectName("mainScroll");manageScroll_->setWidgetResizable(true);manageScroll_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);auto* manageContent=new QWidget(manageScroll_);manageContent->setObjectName("page");manageDeviceLayout_=new QVBoxLayout(manageContent);manageDeviceLayout_->setContentsMargins(0,0,8,0);manageDeviceLayout_->setAlignment(Qt::AlignTop);manageScroll_->setWidget(manageContent);manageLayout->addWidget(manageScroll_,1);connect(refresh,&QPushButton::clicked,this,&MainWindow::refreshDevices);connect(bluetooth,&QPushButton::clicked,this,&MainWindow::openBluetoothSettings);
    auto* settings=makePage("Settings","Make JOR feel at home on your desktop.");auto* settingsLayout=qobject_cast<QVBoxLayout*>(settings->layout());pages_->addWidget(settings);auto* appearance=new QFrame(settings);appearance->setObjectName("panel");auto* appearanceLayout=new QVBoxLayout(appearance);appearanceLayout->setContentsMargins(20,16,20,16);auto* appearanceTitle=new QLabel("Appearance",appearance);appearanceTitle->setObjectName("sectionTitle");appearanceLayout->addWidget(appearanceTitle);auto* themeRow=new QHBoxLayout;themeRow->addWidget(new QLabel("Color theme",appearance));themeRow->addStretch();auto* theme=new QComboBox(appearance);theme->addItems({"Dark","Light","Follow system"});theme->setCurrentIndex(routingSettings_.value("ui/theme",0).toInt());themeRow->addWidget(theme);appearanceLayout->addLayout(themeRow);auto* animations=new QCheckBox("Animate active audio signals",appearance);animations->setChecked(routingSettings_.value("ui/animations",true).toBool());qApp->setProperty("jorAnimations",animations->isChecked());connect(animations,&QCheckBox::toggled,this,[this](bool on){qApp->setProperty("jorAnimations",on);routingSettings_.setValue("ui/animations",on);});appearanceLayout->addWidget(animations);settingsLayout->addWidget(appearance);auto* application=new QFrame(settings);application->setObjectName("panel");auto* appLayout=new QVBoxLayout(application);appLayout->setContentsMargins(20,16,20,16);auto* appTitle=new QLabel("Application",application);appTitle->setObjectName("sectionTitle");appLayout->addWidget(appTitle);auto* trayOption=new QCheckBox("Minimize to system tray when closing",application);trayOption->setChecked(routingSettings_.value("ui/minimizeToTray",false).toBool());minimizeToTray_=trayOption->isChecked();appLayout->addWidget(trayOption);settingsLayout->addWidget(application);connect(trayOption,&QCheckBox::toggled,this,[this](bool on){minimizeToTray_=on;routingSettings_.setValue("ui/minimizeToTray",on);});connect(theme,qOverload<int>(&QComboBox::currentIndexChanged),this,[this](int t){routingSettings_.setValue("ui/theme",t);applyTheme(t);});connect(qApp->styleHints(),&QStyleHints::colorSchemeChanged,this,[this,theme](Qt::ColorScheme){if(theme->currentIndex()==2)applyTheme(2);});applyTheme(theme->currentIndex());
    auto* diagLabel=new QLabel("Audio diagnostics",settings);diagLabel->setObjectName("sectionTitle");settingsLayout->addWidget(diagLabel);diagnostics_=new QTextEdit(settings);diagnostics_->setReadOnly(true);diagnostics_->setMinimumHeight(100);diagnostics_->setText("No stream running. Buffer statistics appear here after sharing starts.");settingsLayout->addWidget(diagnostics_,1);auto* exportButton=new QPushButton("Export diagnostics",settings);exportButton->setObjectName("secondaryButton");settingsLayout->addWidget(exportButton,0,Qt::AlignLeft);connect(exportButton,&QPushButton::clicked,this,[this]{const QString path=QFileDialog::getSaveFileName(this,"Export diagnostics","JOR-diagnostics.txt","Text files (*.txt)");if(path.isEmpty())return;QFile file(path);if(file.open(QIODevice::WriteOnly|QIODevice::Text))file.write(diagnostics_->toPlainText().toUtf8());else QMessageBox::warning(this,"Export failed",file.errorString());});
    auto* about=makePage("About JOR","Designed for sharing.");auto* aboutLayout=qobject_cast<QVBoxLayout*>(about->layout());pages_->addWidget(about);auto* aboutPanel=new QFrame(about);aboutPanel->setObjectName("panel");auto* a=new QVBoxLayout(aboutPanel);a->setContentsMargins(28,28,28,28);auto* aboutLogo=new QLabel(aboutPanel);aboutLogo->setPixmap(QPixmap(":/brand/jor.png").scaled(100,100,Qt::KeepAspectRatio,Qt::SmoothTransformation));a->addWidget(aboutLogo);auto* aboutTitle=new QLabel("JOR",aboutPanel);aboutTitle->setObjectName("pageTitle");a->addWidget(aboutTitle);auto* tagline=new QLabel("One source. Multiple connections.",aboutPanel);tagline->setObjectName("sectionTitle");a->addWidget(tagline);auto* description=new QLabel("JOR connects multiple audio devices to a single Windows computer, allowing users to share audio seamlessly without additional drivers.",aboutPanel);description->setWordWrap(true);description->setObjectName("muted");a->addWidget(description);a->addWidget(new Branding(aboutPanel));auto* link=new QLabel("<a href='https://github.com/YasirAminBrohi/JOR'>GitHub repository ↗</a>   ·   Version 0.1.0   ·   MIT License",aboutPanel);link->setOpenExternalLinks(true);link->setTextInteractionFlags(Qt::TextBrowserInteraction);a->addWidget(link);auto* credits=new QLabel("Built with Qt 6 and the Windows Audio Session API.",aboutPanel);credits->setObjectName("muted");a->addWidget(credits);aboutLayout->addWidget(aboutPanel);aboutLayout->addStretch();
    connect(routingView_,&AudioRoutingView::deviceClicked,this,[this](const QString& id){setPage(1);for(auto* c:cards_)if(c->deviceId()==id){c->setExpanded(true);devicesScroll_->ensureWidgetVisible(c);break;}});
    // Keep one vertical scroll region per page; the home playback bar remains fixed.
    auto wrapPage=[this](QWidget* content){const int index=pages_->indexOf(content);pages_->removeWidget(content);auto* scroll=new QScrollArea(pages_);scroll->setObjectName("mainScroll");scroll->setWidgetResizable(true);scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);scroll->setWidget(content);pages_->insertWidget(index,scroll);};
    wrapPage(settings);wrapPage(about);
    setPage(0);
}
void MainWindow::refreshDevices(){if(engine_.isRunning()){status_->setText("Stop sharing before refreshing devices");return;}QSet<QString> previousSelected;for(auto* card:cards_)if(card->selected())previousSelected.insert(card->deviceId());while(cardsLayout_->count()>1){auto* item=cardsLayout_->takeAt(0);delete item->widget();delete item;}cards_.clear();const auto list=devices_.outputDevices();cachedDefaultId_.clear();for(const auto& d:list)if(d.isDefault)cachedDefaultId_=d.id;const QString previous=captureSource_->currentData().toString(); captureSource_->blockSignals(true);captureSource_->clear();for(const auto& d:list)captureSource_->addItem(d.name+(d.isDefault?" — System Default":""),d.id);int sourceIndex=primaryExplicit_?captureSource_->findData(previous):-1;if(primaryExplicit_ && sourceIndex<0)primaryExplicit_=false;if(sourceIndex<0){for(int i=0;i<static_cast<int>(list.size());++i)if(list[i].isDefault){sourceIndex=i;break;}}captureSource_->setCurrentIndex(sourceIndex);captureSource_->blockSignals(false);for(const auto& d:list){auto* card=new DeviceCard(d,this);card->setSelected(previousSelected.contains(d.id));card->setVolume(config_.volume(d.id));card->setDelay(config_.delay(d.id));card->setDirectPlayback(d.id==captureSource_->currentData().toString(),d.isDefault);connect(card,&DeviceCard::selectionChanged,this,[this](const QString& id,bool selected){updateDashboard();if(!engine_.isRunning())return;if(!selected && id==primaryId_){for(auto* c:cards_)if(c->deviceId()==id){QSignalBlocker blocker(c);c->setSelected(true);break;}QMessageBox::information(this,"Primary device","Stop sharing before removing the primary device.");return;}const auto list=devices_.outputDevices();auto it=std::find_if(list.begin(),list.end(),[&](const auto& d){return d.id==id;});if(selected&&it!=list.end()){QString error;if(!engine_.addOutput(*it,error)){QMessageBox::warning(this,"Could not add output",error);for(auto* c:cards_)if(c->deviceId()==id){c->setSelected(false);break;}}else{engine_.setOutputVolume(id,config_.volume(id));engine_.setOutputDelay(id,config_.delay(id));}}else if(!selected)engine_.removeOutput(id);});connect(card,&DeviceCard::volumeChanged,this,[this](const QString& id,float v){if(engine_.isRunning() && id==primaryId_)setPrimaryVolume(v);else{config_.saveOutput(id,v,config_.delay(id));engine_.setOutputVolume(id,v);}});connect(card,&DeviceCard::delayChanged,this,[this](const QString& id,uint32_t v){config_.saveOutput(id,config_.volume(id),static_cast<int>(v));engine_.setOutputDelay(id,v);});cardsLayout_->insertWidget(cardsLayout_->count()-1,card);cards_.push_back(card);}status_->setText(QString("●  %1 connected").arg(cards_.size()));updateDashboard();}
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
    sessionTimer_.start();setRunningUi(true);routingBusy_=false;status_->setText("Sharing system audio to selected endpoints");tray_.showMessage("JOR","Audio sharing started.");
}
void MainWindow::stopSharing(){
    routingBusy_=true;engine_.stop();for(auto* card:cards_)card->clearTelemetry();restorePrimaryVolume();QString error;
    if(ownsRouting_ && !routingSession_.restore(error))QMessageBox::warning(this,"Audio recovery required",error);
    ownsRouting_=false;primaryId_.clear();primaryExplicit_=false;setRunningUi(false);routingBusy_=false;status_->setText("Stopped — select outputs to start again");diagnostics_->setText("Sharing stopped.");
}
void MainWindow::setRunningUi(bool running){start_->setEnabled(true);start_->setProperty("running",running);start_->setText(running?"■   Stop Sharing":"▶   Start Sharing");start_->style()->unpolish(start_);start_->style()->polish(start_);captureSource_->setEnabled(!running);updateDashboard();}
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
void MainWindow::setPage(int page){
    if(!pages_||page<0||page>=pages_->count())return;
    if(page==1){homeDeviceLayout_->removeWidget(deviceList_);manageDeviceLayout_->addWidget(deviceList_);devicesScroll_=manageScroll_;}else if(pages_->currentIndex()==1){manageDeviceLayout_->removeWidget(deviceList_);homeDeviceLayout_->addWidget(deviceList_);devicesScroll_=homeScroll_;}
    pages_->setCurrentIndex(page);for(size_t i=0;i<navigation_.size();++i)navigation_[i]->setChecked(static_cast<int>(i)==page);
}
void MainWindow::applyTheme(int choice){
    const bool light=choice==1 || (choice==2 && qApp->styleHints()->colorScheme()==Qt::ColorScheme::Light);
    const QString bg=light?"#F4F0E6":"#101417",side=light?"#E9E4DA":"#14191D",panel=light?"#FFFFFF":"#1A2126",text=light?"#192226":"#F4F0E6",muted=light?"#5C6970":"#9CA8B3",border=light?"#D4DCD8":"#303A42",hover=light?"#E2EAE5":"#232C32";
    qApp->setProperty("jorLight",light);
    qApp->setStyleSheet(QString(R"(
QWidget { color:%1; font-family:'Segoe UI'; font-size:13px; }
QWidget#root,QWidget#page,QWidget#deviceList { background:%2; }
QFrame#sidebar { background:%3; border-right:1px solid %4; }
QFrame#panel,QFrame#metric,QFrame#deviceCard,QFrame#playback { background:%5; border:1px solid %4; border-radius:9px; }
QFrame#deviceCard[selected="true"] { border:1px solid #00A67B; }
QLabel#wordmark { font-size:26px; font-weight:700; letter-spacing:2px; }
QLabel#pageTitle { font-size:29px; font-weight:700; }
QLabel#sectionTitle { font-size:17px; font-weight:600; }
QLabel#metricValue { font-size:15px; font-weight:600; }
QLabel#deviceName { font-size:14px; font-weight:600; }
QLabel#muted,QLabel#overline { color:%6; } QLabel#overline { font-size:10px; font-weight:600; letter-spacing:1px; }
QLabel#sideStatus { color:#00A67B; font-size:11px; } QLabel#deviceIcon { background:%7; border-radius:7px; color:#00B687; font-size:18px; }

QPushButton { border:0; border-radius:7px; padding:8px 12px; }
QPushButton#navButton { background:transparent; color:%6; text-align:left; padding:11px 12px; font-weight:600; }
QPushButton#navButton:hover { background:%7; } QPushButton#navButton:checked { background:#143D33; color:#00D9A0; border-left:3px solid #00D9A0; }
QPushButton#primaryButton { background:#00D9A0; color:#10251E; font-weight:700; padding:11px 15px; } QPushButton#primaryButton:hover { background:#37E3B5; }
QPushButton#primaryButton[running="true"] { background:#FF6B00; color:#FFFFFF; } QPushButton#primaryButton:disabled { background:#505A63; color:#D1D6D8; }
QPushButton#moreButton { background:%7; color:%1; border:1px solid %4; font-size:21px; padding:0px; } QPushButton#moreButton:hover { border:1px solid #00D9A0; }\nQPushButton#secondaryButton,QPushButton#iconButton { background:%7; color:%1; border:1px solid %4; } QPushButton#secondaryButton:hover,QPushButton#iconButton:hover { border:1px solid #00D9A0; }
QPushButton#textButton { color:#00A67B; background:transparent; font-weight:600; }
QComboBox,QTextEdit { background:%5; color:%1; border:1px solid %4; border-radius:6px; padding:6px; } QComboBox QAbstractItemView { background:%5; color:%1; selection-background-color:#14674F; }
QScrollArea#mainScroll { border:0; background:transparent; } QScrollBar:vertical { background:transparent; width:8px; } QScrollBar::handle:vertical { background:#65747B; border-radius:4px; min-height:22px; }
QSlider::groove:horizontal { height:4px; border-radius:2px; background:%4; } QSlider::sub-page:horizontal { background:#00B888; border-radius:2px; } QSlider::handle:horizontal { width:12px; margin:-5px 0; border-radius:6px; background:#F4F0E6; }
QProgressBar { background:%4; border:0; border-radius:2px; } QProgressBar::chunk { background:#00D9A0; border-radius:2px; }
QCheckBox::indicator { width:16px; height:16px; border:1px solid %6; border-radius:4px; background:%5; } QCheckBox::indicator:checked { background:#00D9A0; border:1px solid #00D9A0; image:url(:/brand/check.svg); }
QWidget:focus { outline:1px solid #00D9A0; }
)").arg(text,bg,side,border,panel,muted,hover));if(routingView_)routingView_->update();
}
void MainWindow::updateDashboard(){
    if(!routingView_||!count_)return;count_->setText(QString::number(cards_.size()));const bool running=engine_.isRunning();formatLabel_->setText(running?QString("%1 kHz · %2 ch").arg(engine_.captureFormat().sampleRate/1000.0,0,'f',1).arg(engine_.captureFormat().channels):"Not active");liveLabel_->setText(running?"●  Live":"○  Ready");sessionLabel_->setText(running?QString("%1:%2").arg(sessionTimer_.elapsed()/60000,2,10,QChar('0')).arg((sessionTimer_.elapsed()/1000)%60,2,10,QChar('0')):"00:00");
    std::vector<DeviceInfo> selected;for(auto* card:cards_)if(card->selected()){DeviceInfo d;d.id=card->deviceId();d.name=card->deviceName();selected.push_back(d);}const QString primary=running?primaryId_:selectPrimary(selected,cachedDefaultId_,captureSource_->currentData().toString(),primaryExplicit_);const auto statuses=running?engine_.statuses():std::vector<OutputStatus>{};for(auto* card:cards_)card->setDirectPlayback(card->selected()&&card->deviceId()==primary,card->deviceId()==cachedDefaultId_);QVector<RoutingNode> nodes;for(const auto& d:selected){float level=0;bool connected=running&&d.id==primary;for(const auto& st:statuses)if(st.id==d.id){level=st.level;connected=st.error.isEmpty();}bool headphone=false;for(auto* card:cards_)if(card->deviceId()==d.id)headphone=card->isHeadphone();nodes.append({d.id,d.name,d.id==primary,level,headphone,connected});}routingView_->setNodes(nodes,running);
}
void MainWindow::closeEvent(QCloseEvent* event){routingSettings_.setValue("ui/windowGeometry",saveGeometry());if(minimizeToTray_ && QSystemTrayIcon::isSystemTrayAvailable()){hide();event->ignore();return;}QMainWindow::closeEvent(event);}
void MainWindow::updateTelemetry(){updateDashboard();if(!engine_.isRunning())return;QString lines="Direct playback / capture: "+primaryId_+"\nCapture format: "+engine_.captureFormat().description()+"\n";for(const auto& s:engine_.statuses()){lines+=QString("%1 — %2 | queued %3 | missing input frames %4 (includes startup / no loopback packets) | dropped %5%6\n").arg(s.id.left(48),s.format.description()).arg(s.buffer.queuedFrames).arg(s.buffer.underrunFrames).arg(s.buffer.droppedFrames).arg(s.error.isEmpty()?QString():" | "+s.error);for(auto* c:cards_)if(c->deviceId()==s.id)c->updateStatus(s.buffer,s.level,s.error);}diagnostics_->setText(lines);}
void MainWindow::openBluetoothSettings(){QDesktopServices::openUrl(QUrl("ms-settings:bluetooth"));}
}
