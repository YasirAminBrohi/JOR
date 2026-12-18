#pragma once
#include <QDialog>
namespace duosound {
class SettingsWindow : public QDialog {
    Q_OBJECT
public:
    explicit SettingsWindow(QWidget* parent = nullptr);
};
}
