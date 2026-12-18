#include "DuoSound/SettingsWindow.h"
#include <QDialogButtonBox>
#include <QLabel>
#include <QVBoxLayout>
namespace duosound { SettingsWindow::SettingsWindow(QWidget* p):QDialog(p){setWindowTitle("JOR settings");auto* l=new QVBoxLayout(this);l->addWidget(new QLabel("JOR stores volume and manual delay per endpoint.\nAutomatic acoustic latency calibration requires a microphone measurement and is not enabled in this version.",this));auto* b=new QDialogButtonBox(QDialogButtonBox::Close,this);connect(b,&QDialogButtonBox::rejected,this,&QDialog::reject);l->addWidget(b);} }
