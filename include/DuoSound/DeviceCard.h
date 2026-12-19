#pragma once
#include "DuoSound/DeviceInfo.h"
#include "DuoSound/AudioTypes.h"
#include <QFrame>
class QCheckBox; class QSlider; class QLabel; class QProgressBar; class QWidget; class QPushButton;
namespace duosound {
class DeviceCard : public QFrame {
    Q_OBJECT
public:
    explicit DeviceCard(const DeviceInfo& device, QWidget* parent = nullptr);
    QString deviceId() const { return device_.id; }
    bool selected() const;
    void setSelected(bool selected);
    float volume() const;
    uint32_t delay() const;
    void setVolume(float value);
    void setVolumeSilently(float value);
    void setDelay(uint32_t ms);
    void setDirectPlayback(bool direct, bool isDefault);
    void updateStatus(const BufferStatistics& buffer, float level, const QString& error);
    void clearTelemetry();
    void setExpanded(bool expanded);
    QString deviceName() const { return device_.name; }
    bool isHeadphone() const;
signals:
    void selectionChanged(const QString&, bool);
    void volumeChanged(const QString&, float);
    void delayChanged(const QString&, uint32_t);
private:
    DeviceInfo device_;
    QCheckBox* select_ = nullptr; QSlider* volume_ = nullptr; QSlider* delay_ = nullptr;
    QLabel* format_ = nullptr; QLabel* health_ = nullptr; QProgressBar* meter_ = nullptr;
    QLabel* volumeValue_ = nullptr; QLabel* delayValue_ = nullptr; QLabel* bufferLabel_ = nullptr; QWidget* details_ = nullptr; QWidget* delayControls_ = nullptr; QPushButton* resetDelay_ = nullptr; QPushButton* options_ = nullptr;
};
}
