#pragma once
#include "DuoSound/AudioEngine.h"
#include "DuoSound/DeviceManager.h"
#include "DuoSound/ConfigManager.h"
#include "DuoSound/WindowsAudioRouting.h"
#include "DuoSound/SettingsRoutingJournal.h"
#include <QMainWindow>
#include <QSystemTrayIcon>
#include <QTimer>
class QVBoxLayout; class QSlider; class QPushButton; class QLabel; class QTextEdit; class QComboBox;
namespace duosound {
class DeviceCard;
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow();
    ~MainWindow() override;
private slots:
    void refreshDevices(); void startSharing(); void stopSharing(); void updateTelemetry(); void openBluetoothSettings();
private:
    void buildUi(); void setRunningUi(bool running); std::vector<DeviceInfo> selectedDevices() const;
    DeviceManager devices_; ConfigManager config_; AudioEngine engine_;
    WindowsAudioRouting routingBackend_; QSettings routingSettings_{"DuoSound", "DuoSound"}; SettingsRoutingJournal routingJournal_{routingSettings_}; RoutingSession routingSession_{routingBackend_,routingJournal_};
    bool primaryExplicit_ = false; bool routingBusy_ = false; bool ownsRouting_ = false;
    QString primaryId_; float originalPrimaryVolume_=0.0f; float lastPrimaryVolume_=0.0f; bool primaryVolumeChanged_=false;
    void setPrimaryVolume(float volume); void restorePrimaryVolume(); void recoverPrimaryVolume();
    QVBoxLayout* cardsLayout_ = nullptr; QSlider* master_ = nullptr; QPushButton* start_ = nullptr; QPushButton* stop_ = nullptr;
    QLabel* status_ = nullptr; QTextEdit* diagnostics_ = nullptr; QTimer timer_; QSystemTrayIcon tray_;
    std::vector<DeviceCard*> cards_;
    QComboBox* captureSource_ = nullptr;
    QString defaultAtStart_;
};
}
