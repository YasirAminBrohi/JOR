#include "DuoSound/MainWindow.h"
#include <QApplication>
#include <windows.h>
int main(int argc,char** argv){CoInitializeEx(nullptr,COINIT_MULTITHREADED);QApplication app(argc,argv);app.setApplicationName("JOR");app.setOrganizationName("JOR");duosound::MainWindow window;window.show();const int result=app.exec();CoUninitialize();return result;}
