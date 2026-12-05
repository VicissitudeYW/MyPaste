// input: Application-owned folder sharing service and existing board display names.
// output: Modeless explicit snapshot publication, refresh and import controls.
// pos: Shared Widgets presentation used by both panel hosts.
// update: Keep widget/README.md and translations/README.md in sync.
#pragma once

#include <QDialog>
#include <QMap>
#include <QPointer>

class FolderShareService;
class QCloseEvent;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

class FolderShareDialog final : public QDialog {
    Q_OBJECT
public:
    explicit FolderShareDialog(FolderShareService *service,
        const QMap<QString, QString> &boardTitles = {}, const QString &sourceBoard = {},
        const QString &sourceItem = {}, QWidget *parent = nullptr);
    static void showFor(FolderShareService *service,
        const QMap<QString, QString> &boardTitles = {}, const QString &sourceBoard = {},
        const QString &sourceItem = {}, QWidget *parent = nullptr);

public slots:
    void reject() override;

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void setContext(const QMap<QString, QString> &boardTitles,
                    const QString &sourceBoard, const QString &sourceItem);
    void refreshConfiguration();
    void refreshAvailable();
    void refreshState();
    void applyFolder();
    void browseFolder();
    void publishSnapshot();
    void refreshSnapshots();
    void importSnapshot();
    void cancelWork();

    QPointer<FolderShareService> service_;
    QString sourceBoard_;
    QString sourceItem_;
    QString localError_;
    QLineEdit *folder_;
    QPushButton *browse_;
    QPushButton *apply_;
    QLabel *sourceNotice_;
    QPushButton *publish_;
    QListWidget *available_;
    QPushButton *refresh_;
    QComboBox *targetBoard_;
    QPushButton *import_;
    QLabel *status_;
};
