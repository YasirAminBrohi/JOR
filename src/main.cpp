#include "DuoSound/MainWindow.h"
#include <QApplication>
#include <windows.h>
int main(int argc,char** argv){const HRESULT hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);int result=0;{QApplication app(argc,argv);app.setApplicationName("JOR");app.setOrganizationName("JOR");duosound::MainWindow window;window.show();result=app.exec();}if(SUCCEEDED(hr))CoUninitialize();return result;}
