// input: Application-owned folder sharing service and existing board display names.
// output: Shared content, publisher trust and bounded signed recipient pairing pages.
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
class QCheckBox;
class QPlainTextEdit;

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
    void refreshRelations();
    void refreshSourceItems();
    void publishLinkedRoot();
    void importAndLink();
    void publishUpdate();
    void applyUpdate();
    void applyFolder();
    void browseFolder();
    void publishSnapshot();
    void refreshSnapshots();
    void importSnapshot();
    void cancelWork();
    void refreshIdentity();
    void refreshRecipientIdentity();

    QPointer<FolderShareService> service_;
    QString sourceBoard_;
    QString sourceItem_;
    QString localError_;
    QLineEdit *folder_;
    QPushButton *browse_;
    QPushButton *apply_;
    QLabel *sourceNotice_;
    QComboBox *sourceBoardBox_;
    QComboBox *sourceItemBox_;
    QPushButton *publish_;
    QPushButton *publishLinked_;
    QComboBox *linkedItem_;
    QLabel *relationNotice_;
    QPushButton *publishUpdate_;
    QPushButton *applyUpdate_;
    QPushButton *importLinked_;
    QListWidget *available_;
    QPushButton *refresh_;
    QComboBox *targetBoard_;
    QPushButton *import_;
    QLabel *status_;
    QCheckBox *authenticated_;
    QPushButton *createIdentity_;
    QLabel *identityFingerprint_;
    QPlainTextEdit *publicIdentity_;
    QLineEdit *pairIdentity_;
    QLineEdit *pairFingerprint_;
    QLineEdit *pairLabel_;
    QPushButton *pair_;
    QComboBox *trustedPublishers_;
    QPushButton *revoke_;
    QPushButton *createRecipient_;
    QLabel *recipientFingerprint_;
    QPlainTextEdit *recipientCard_;
    QLineEdit *pairRecipientCard_;
    QLineEdit *pairRecipientFingerprint_;
    QLineEdit *pairRecipientLabel_;
    QPushButton *pairRecipient_;
    QComboBox *recipients_;
    QPushButton *removeRecipient_;
};
