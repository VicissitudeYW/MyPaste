// input: Application-owned local writing service and user-selected local file paths.
// output: Modeless enablement and local engine/model configuration shared by both hosts.
// pos: Widget presentation of local writing preferences.
// update: Keep widget/README.md and translations/README.md in sync.
#pragma once

#include <QDialog>
#include <QPointer>

class LocalWritingService;
class QCheckBox;
class QLabel;
class QLineEdit;

class LocalWritingSettingsDialog final : public QDialog {
    Q_OBJECT
public:
    explicit LocalWritingSettingsDialog(LocalWritingService *service, QWidget *parent = nullptr);
    static void showFor(LocalWritingService *service, QWidget *parent = nullptr);

private:
    void refreshConfiguration();
    void applyConfiguration();
    void browsePath(QLineEdit *field, bool model);

    QPointer<LocalWritingService> service_;
    QCheckBox *enabled_;
    QLineEdit *enginePath_;
    QLineEdit *modelPath_;
    QLabel *status_;
};
