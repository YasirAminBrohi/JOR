#pragma once
#include <QWidget>
#include <QStringList>
#include <QVector>
namespace duosound {
struct RoutingNode { QString id; QString name; bool primary = false; float level = 0; bool headphone = false; bool connected = false; };
class AudioRoutingView : public QWidget {
    Q_OBJECT
public:
    explicit AudioRoutingView(QWidget* parent=nullptr);
    void setNodes(const QVector<RoutingNode>& nodes, bool running);
signals:
    void deviceClicked(const QString& id);
protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void resizeEvent(QResizeEvent*) override;
    bool event(QEvent*) override;
private:
    void updateCanvasHeight();
    QVector<RoutingNode> nodes_; QVector<QPair<QRectF,QString>> hitboxes_; bool running_=false; qreal phase_=0;
};
}
