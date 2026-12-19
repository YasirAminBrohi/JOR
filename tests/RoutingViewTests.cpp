#include "DuoSound/AudioRoutingView.h"
#include <QApplication>
#include <QMouseEvent>
#include <iostream>
using namespace duosound;
int main(int argc,char** argv){
    QApplication app(argc,argv);AudioRoutingView view;view.resize(720,200);
    QVector<RoutingNode> nodes{{"primary","Primary headphones",true,0,true},{"other","Secondary headset",false,0,true}};
    view.setNodes(nodes,false);const int shortHeight=view.minimumHeight();
    for(int i=0;i<8;++i)nodes.append({QString::number(i),"Very long output device name for wrapping and responsive layout",false,0,true});
    view.setNodes(nodes,false);if(view.minimumHeight()<=shortHeight)return 1;
    for(int width:{640,850,1100,1700}){view.resize(width,view.minimumHeight());app.processEvents();if(view.minimumHeight()<180)return 3;}
    view.resize(720,view.minimumHeight());view.show();app.processEvents();
    bool clicked=false;QObject::connect(&view,&AudioRoutingView::deviceClicked,[&](const QString& id){clicked=id=="primary";});
    const QPointF point(view.width()*0.25,view.height()/2.0);QMouseEvent click(QEvent::MouseButtonPress,point,point,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);QApplication::sendEvent(&view,&click);if(!clicked)return 2;
    std::cout<<"Routing view layout and hit testing passed\n";return 0;
}
